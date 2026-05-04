#include <mcpguard/cli/Application.h>

#include <mcpguard/mcp/JsonRpcRequest.h>
#include <mcpguard/mcp/ToolCall.h>
#include <mcpguard/policy/PolicyAction.h>
#include <mcpguard/policy/PolicyEngine.h>
#include <mcpguard/proxy/HttpServer.h>
#include <mcpguard/scanner/SecretScanner.h>
#include <mcpguard/util/Logger.h>
#include <mcpguard/version.h>

#include <fmt/format.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

namespace mcpguard::cli {

Application::Application(int argc, char** argv) {
    arguments_.reserve(static_cast<std::size_t>(argc));
    for (int index = 0; index < argc; ++index) {
        arguments_.emplace_back(argv[index]);
    }
}

int Application::run() {
    initialize();

    if (arguments_.size() < 2) {
        return printHelp();
    }

    const auto& command = arguments_[1];
    if (command == "version" || command == "--version") {
        return printVersion();
    }

    if (command == "help" || command == "--help" || command == "-h") {
        return printHelp();
    }

    if (command == "parse-json") {
        return parseJsonFile();
    }

    if (command == "check-policy") {
        return checkPolicyFile();
    }

    if (command == "scan-secret") {
        return scanSecretFile();
    }

    if (command == "proxy") {
        return runProxy();
    }

    return printUnknownCommand(command);
}

void Application::initialize() {
    try {
        config_ = config::ConfigLoader{}.load("config/mcpguard.json");
        util::Logger::init(config_.log.level);
    } catch (const std::exception& error) {
        util::Logger::init("info");
        util::Logger::get()->debug("failed to load config/mcpguard.json: {}", error.what());
    }
}

int Application::printVersion() const {
    std::cout << fmt::format("MCPGuard {}\n", mcpguard::version());
    return 0;
}

int Application::printHelp() const {
    std::cout
        << "MCPGuard - runtime security gateway for AI Agent / MCP\n\n"
        << "Usage:\n"
        << "  mcpguard version\n"
        << "  mcpguard help\n"
        << "  mcpguard parse-json <file>\n"
        << "  mcpguard check-policy <file> --config <config>\n"
        << "  mcpguard scan-secret <file>\n"
        << "  mcpguard proxy --config <config>\n\n"
        << "Commands:\n"
        << "  version       Print MCPGuard version\n"
        << "  help          Show this help message\n"
        << "  parse-json    Parse an MCP JSON-RPC request file\n"
        << "  check-policy  Evaluate a tools/call request against policy rules\n"
        << "  scan-secret   Scan a file and print masked secret findings\n"
        << "  proxy         Run the MCP JSON-RPC HTTP proxy\n";
    return 0;
}

int Application::parseJsonFile() const {
    if (arguments_.size() < 3) {
        std::cerr << "Missing JSON file path\n\n";
        printHelp();
        return 1;
    }

    try {
        const auto request = mcp::JsonRpcRequest::parseFile(arguments_[2]);

        if (!request.isToolsList() && !request.isToolsCall()) {
            std::cerr << fmt::format("Unsupported MCP method: {}\n", request.method());
            return 1;
        }

        std::cout << fmt::format("method: {}\n", request.method());

        if (request.isToolsCall()) {
            const auto tool_call = mcp::ToolCall::fromRequest(request);
            const auto arguments = scanner::SecretScanner{}.redact(tool_call.arguments().dump());
            std::cout << fmt::format("tool name: {}\n", tool_call.toolName());
            std::cout << fmt::format("arguments: {}\n", arguments);
        }

        return 0;
    } catch (const std::exception& error) {
        std::cerr << fmt::format("parse-json failed: {}\n", error.what());
        return 1;
    }
}

int Application::checkPolicyFile() const {
    if (arguments_.size() < 3) {
        std::cerr << "Missing JSON file path\n\n";
        printHelp();
        return 1;
    }

    auto config_path = std::filesystem::path{"config/mcpguard.json"};
    for (std::size_t index = 3; index < arguments_.size(); ++index) {
        if (arguments_[index] != "--config") {
            std::cerr << fmt::format("Unknown check-policy option: {}\n", arguments_[index]);
            return 1;
        }
        if (index + 1 >= arguments_.size()) {
            std::cerr << "Missing value for --config\n";
            return 1;
        }
        config_path = arguments_[index + 1];
        ++index;
    }

    try {
        const auto app_config = config::ConfigLoader{}.load(config_path);
        const auto request = mcp::JsonRpcRequest::parseFile(arguments_[2]);
        const auto tool_call = mcp::ToolCall::fromRequest(request);
        const auto decision = policy::PolicyEngine{app_config.rules}.evaluate(tool_call);

        std::cout << fmt::format("tool name: {}\n", tool_call.toolName());
        std::cout << fmt::format("action: {}\n", policy::toString(decision.action));
        std::cout << fmt::format("reason: {}\n", decision.reason);
        std::cout << fmt::format("matched rule: {}\n", decision.matched_rule.empty() ? "(none)" : decision.matched_rule);
        std::cout << fmt::format("risk level: {}\n", decision.risk_level);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << fmt::format("check-policy failed: {}\n", error.what());
        return 1;
    }
}

int Application::scanSecretFile() const {
    if (arguments_.size() < 3) {
        std::cerr << "Missing file path\n\n";
        printHelp();
        return 1;
    }

    try {
        std::ifstream input(arguments_[2]);
        if (!input.is_open()) {
            std::cerr << fmt::format("scan-secret failed: failed to open file: {}\n", arguments_[2]);
            return 1;
        }

        const auto content = std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        const auto findings = scanner::SecretScanner{}.scan(content);

        std::cout << fmt::format("findings: {}\n", findings.size());
        for (const auto& finding : findings) {
            std::cout << fmt::format("type: {}\n", finding.type);
            std::cout << fmt::format("severity: {}\n", finding.severity);
            std::cout << fmt::format("masked value: {}\n", finding.masked_value);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << fmt::format("scan-secret failed: {}\n", error.what());
        return 1;
    }
}

int Application::runProxy() const {
    auto config_path = std::filesystem::path{"config/mcpguard.json"};
    for (std::size_t index = 2; index < arguments_.size(); ++index) {
        if (arguments_[index] != "--config") {
            std::cerr << fmt::format("Unknown proxy option: {}\n", arguments_[index]);
            return 1;
        }
        if (index + 1 >= arguments_.size()) {
            std::cerr << "Missing value for --config\n";
            return 1;
        }
        config_path = arguments_[index + 1];
        ++index;
    }

    try {
        auto app_config = config::ConfigLoader{}.load(config_path);
        util::Logger::init(app_config.log.level);
        proxy::HttpServer{std::move(app_config)}.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << fmt::format("proxy failed: {}\n", error.what());
        return 1;
    }
}

int Application::printUnknownCommand(const std::string& command) const {
    std::cerr << fmt::format("Unknown command: {}\n\n", command);
    printHelp();
    return 1;
}

}  // namespace mcpguard::cli
