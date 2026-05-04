#include <mcpguard/proxy/HttpServer.h>

#include <mcpguard/executor/DemoToolExecutor.h>
#include <mcpguard/mcp/JsonRpcResponse.h>
#include <mcpguard/mcp/ToolCall.h>
#include <mcpguard/mq/ConsoleEventPublisher.h>
#include <mcpguard/mq/SecurityEvent.h>
#include <mcpguard/mq/StorageEventPublisher.h>
#include <mcpguard/policy/PolicyAction.h>
#include <mcpguard/policy/PolicyEngine.h>
#include <mcpguard/redis/RateLimiterFactory.h>
#include <mcpguard/scanner/SecretScanner.h>
#include <mcpguard/storage/StorageFactory.h>
#include <mcpguard/util/Logger.h>

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <fmt/format.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <memory>
#include <string>
#include <utility>

namespace mcpguard::proxy {
namespace {

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

constexpr const char* kDefaultAgentName = "local-agent";
constexpr const char* kServerName = "mcpguard";

http::response<http::string_body> makeHttpResponse(
    http::status status,
    unsigned version,
    std::string body) {
    http::response<http::string_body> response{status, version};
    response.set(http::field::server, "MCPGuard");
    response.set(http::field::content_type, "application/json");
    response.keep_alive(false);
    response.body() = std::move(body);
    response.prepare_payload();
    return response;
}

std::string jsonRpcError(nlohmann::json id, int code, const std::string& message, nlohmann::json data = nullptr) {
    return mcp::JsonRpcResponse::error(std::move(id), code, message, std::move(data)).toJson().dump();
}

std::int64_t elapsedMillis(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
}

void logToolCall(
    const std::string& trace_id,
    const std::string& method,
    const std::string& tool_name,
    policy::PolicyAction decision,
    const std::string& reason,
    std::int64_t latency_ms) {
    util::Logger::get()->info(
        "trace_id={} method={} tool_name={} decision={} reason=\"{}\" latency_ms={}",
        trace_id,
        method,
        tool_name,
        policy::toString(decision),
        reason,
        latency_ms);
}

nlohmann::json redactedArgumentsJson(const scanner::SecretScanner& secret_scanner, const nlohmann::json& arguments) {
    const auto redacted_text = secret_scanner.redact(arguments.dump());
    auto redacted_json = nlohmann::json::parse(redacted_text, nullptr, false);
    if (redacted_json.is_discarded()) {
        return {{"redacted", redacted_text}};
    }
    return redacted_json;
}

}  // namespace

HttpServer::HttpServer(config::AppConfig config)
    : config_(std::move(config)),
      storage_(storage::createStorage(config_)),
      rate_limiter_(redis::createRateLimiter(config_)) {
    event_publishers_.push_back(std::make_shared<mq::ConsoleEventPublisher>());
    event_publishers_.push_back(std::make_shared<mq::StorageEventPublisher>(storage_));
}

void HttpServer::run() {
    net::io_context io_context{1};
    const auto address = net::ip::make_address(config_.server.listen_host);
    const tcp::endpoint endpoint{address, static_cast<unsigned short>(config_.server.listen_port)};

    tcp::acceptor acceptor{io_context};
    acceptor.open(endpoint.protocol());
    acceptor.set_option(net::socket_base::reuse_address(true));
    acceptor.bind(endpoint);
    acceptor.listen(net::socket_base::max_listen_connections);

    util::Logger::get()->info("MCPGuard proxy listening on {}:{}", config_.server.listen_host, config_.server.listen_port);

    for (;;) {
        tcp::socket socket{io_context};
        acceptor.accept(socket);

        beast::flat_buffer buffer;
        http::request<http::string_body> request;
        boost::system::error_code error;
        http::read(socket, buffer, request, error);

        if (!error) {
            auto status = http::status::ok;
            auto body = std::string{};

            if (request.method() != http::verb::post) {
                status = http::status::method_not_allowed;
                body = jsonRpcError(nullptr, -32600, "Only POST is supported");
            } else if (request.target() != "/mcp") {
                status = http::status::not_found;
                body = jsonRpcError(nullptr, -32600, "Unknown endpoint");
            } else {
                body = handleJsonRpc(request.body());
            }

            auto response = makeHttpResponse(status, request.version(), std::move(body));
            http::write(socket, response, error);
        }

        socket.shutdown(tcp::socket::shutdown_send, error);
    }
}

std::string HttpServer::handleJsonRpc(const std::string& body) const {
    try {
        const auto request = mcp::JsonRpcRequest::parseText(body);

        if (request.isToolsList()) {
            return mcp::JsonRpcResponse::success(request.id(), executor::DemoToolExecutor{}.listTools()).toJson().dump();
        }

        if (request.isToolsCall()) {
            return handleToolsCall(request);
        }

        return jsonRpcError(request.id(), -32601, "Method not found");
    } catch (const std::exception& error) {
        const auto message = std::string{error.what()};
        if (message.find("illegal JSON") != std::string::npos) {
            return jsonRpcError(nullptr, -32700, "Parse error");
        }
        return jsonRpcError(nullptr, -32600, "Invalid request");
    }
}

std::string HttpServer::handleToolsCall(const mcp::JsonRpcRequest& request) const {
    const auto start = std::chrono::steady_clock::now();
    const auto trace_id = makeTraceId();
    auto tool_name = std::string{"(invalid)"};
    auto decision = policy::PolicyDecision{
        policy::PolicyAction::Block,
        "Invalid tools/call request",
        {},
        "high",
    };
    auto response_body = std::string{};

    try {
        const auto tool_call = mcp::ToolCall::fromRequest(request);
        tool_name = tool_call.toolName();
        const auto rate_limit_key = fmt::format("agent:{}:tool:{}", kDefaultAgentName, tool_name);

        publishEvent(
            trace_id,
            "mcp.tool.call.started",
            "info",
            {
                {"agent_name", kDefaultAgentName},
                {"server_name", kServerName},
                {"method", request.method()},
                {"tool_name", tool_name},
            });

        if (!rate_limiter_->allow(rate_limit_key, config_.rate_limit.tool_calls_per_minute, 60)) {
            decision = policy::PolicyDecision{
                policy::PolicyAction::Block,
                "rate limit exceeded",
                {},
                "high",
            };
            response_body = jsonRpcError(
                request.id(),
                -32002,
                "Rate limit exceeded",
                {
                    {"trace_id", trace_id},
                    {"reason", decision.reason},
                    {"risk_level", decision.risk_level},
                });
            publishEvent(
                trace_id,
                "mcp.rate_limit.blocked",
                "high",
                {
                    {"agent_name", kDefaultAgentName},
                    {"tool_name", tool_name},
                    {"limit", config_.rate_limit.tool_calls_per_minute},
                    {"window_seconds", 60},
                    {"reason", decision.reason},
                });
            publishEvent(
                trace_id,
                "mcp.tool.call.blocked",
                "high",
                {
                    {"agent_name", kDefaultAgentName},
                    {"tool_name", tool_name},
                    {"decision", policy::toString(decision.action)},
                    {"reason", decision.reason},
                    {"risk_level", decision.risk_level},
                });
        } else {
            const auto secret_scanner = scanner::SecretScanner{};
            const auto secret_findings = secret_scanner.scan(tool_call.arguments().dump());
            for (const auto& finding : secret_findings) {
                storage_->insertSecurityIncident({
                    trace_id,
                    finding.type,
                    finding.severity,
                    "Secret detected in tool call arguments",
                    finding.masked_value,
                });
                publishEvent(
                    trace_id,
                    "mcp.secret.detected",
                    finding.severity,
                    {
                        {"type", finding.type},
                        {"severity", finding.severity},
                        {"masked_value", finding.masked_value},
                        {"tool_name", tool_name},
                    });
            }

            decision = policy::PolicyEngine{config_.rules}.evaluate(tool_call);

            if (decision.action == policy::PolicyAction::Allow) {
                response_body =
                    mcp::JsonRpcResponse::success(request.id(), executor::DemoToolExecutor{}.execute(tool_call)).toJson().dump();
                publishEvent(
                    trace_id,
                    "mcp.tool.call.allowed",
                    "low",
                    {
                        {"agent_name", kDefaultAgentName},
                        {"tool_name", tool_name},
                        {"decision", policy::toString(decision.action)},
                        {"reason", decision.reason},
                        {"risk_level", decision.risk_level},
                    });
            } else if (decision.action == policy::PolicyAction::RequireApproval) {
                response_body = jsonRpcError(
                    request.id(),
                    -32001,
                    "Approval required",
                    {
                        {"trace_id", trace_id},
                        {"reason", decision.reason},
                        {"risk_level", decision.risk_level},
                    });
                publishEvent(
                    trace_id,
                    "mcp.approval.required",
                    "medium",
                    {
                        {"agent_name", kDefaultAgentName},
                        {"decision", policy::toString(decision.action)},
                        {"reason", decision.reason},
                        {"risk_level", decision.risk_level},
                        {"tool_name", tool_name},
                    });
                storage_->insertApprovalRequest({
                    trace_id,
                    tool_name,
                    redactedArgumentsJson(secret_scanner, tool_call.arguments()),
                    "pending",
                });
            } else {
                response_body = jsonRpcError(
                    request.id(),
                    -32000,
                    "Blocked by policy",
                    {
                        {"trace_id", trace_id},
                        {"reason", decision.reason},
                        {"risk_level", decision.risk_level},
                    });
                publishEvent(
                    trace_id,
                    "mcp.tool.call.blocked",
                    "high",
                    {
                        {"agent_name", kDefaultAgentName},
                        {"decision", policy::toString(decision.action)},
                        {"reason", decision.reason},
                        {"risk_level", decision.risk_level},
                        {"tool_name", tool_name},
                    });
            }
        }
    } catch (const std::exception&) {
        response_body = jsonRpcError(
            request.id(),
            -32600,
            "Invalid tools/call request",
            {
                {"trace_id", trace_id},
                {"reason", decision.reason},
                {"risk_level", decision.risk_level},
            });
        publishEvent(
            trace_id,
            "mcp.tool.call.blocked",
            "high",
            {
                {"agent_name", kDefaultAgentName},
                {"tool_name", tool_name},
                {"decision", policy::toString(decision.action)},
                {"reason", decision.reason},
                {"risk_level", decision.risk_level},
            });
    }

    const auto latency_ms = elapsedMillis(start);
    logToolCall(
        trace_id,
        request.method(),
        tool_name,
        decision.action,
        decision.reason,
        latency_ms);

    storage_->insertToolCallTrace({
        trace_id,
        kDefaultAgentName,
        kServerName,
        tool_name,
        policy::toString(decision.action),
        decision.risk_level,
        static_cast<int>(latency_ms),
    });

    return response_body;
}

void HttpServer::publishEvent(
    const std::string& trace_id,
    const std::string& event_type,
    const std::string& severity,
    nlohmann::json payload_json) const {
    const auto event = mq::makeSecurityEvent(trace_id, event_type, severity, std::move(payload_json));
    for (const auto& publisher : event_publishers_) {
        if (publisher) {
            publisher->publish(event);
        }
    }
}

std::string HttpServer::makeTraceId() {
    static std::atomic<std::uint64_t> counter{0};
    const auto now = std::chrono::duration_cast<std::chrono::microseconds>(
                         std::chrono::system_clock::now().time_since_epoch())
                         .count();
    return fmt::format("trace-{:x}-{:x}", static_cast<std::uint64_t>(now), ++counter);
}

}  // namespace mcpguard::proxy
