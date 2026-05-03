#include <mcpguard/cli/Application.h>

#include <mcpguard/util/Logger.h>
#include <mcpguard/version.h>

#include <fmt/format.h>

#include <exception>
#include <iostream>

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
        << "  mcpguard help\n\n"
        << "Commands:\n"
        << "  version  Print MCPGuard version\n"
        << "  help     Show this help message\n";
    return 0;
}

int Application::printUnknownCommand(const std::string& command) const {
    std::cerr << fmt::format("Unknown command: {}\n\n", command);
    printHelp();
    return 1;
}

}  // namespace mcpguard::cli
