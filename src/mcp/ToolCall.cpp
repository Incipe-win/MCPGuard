#include <mcpguard/mcp/ToolCall.h>

#include <stdexcept>
#include <utility>

namespace mcpguard::mcp {

ToolCall::ToolCall(std::string tool_name, nlohmann::json arguments)
    : tool_name_(std::move(tool_name)), arguments_(std::move(arguments)) {}

ToolCall ToolCall::fromRequest(const JsonRpcRequest& request) {
    if (!request.isToolsCall()) {
        throw std::runtime_error("request method is not tools/call");
    }

    const auto& params = request.params();
    if (!params.is_object() || !params.contains("name")) {
        throw std::runtime_error("tools/call missing params.name");
    }
    if (!params.at("name").is_string()) {
        throw std::runtime_error("tools/call params.name must be a string");
    }

    if (!params.contains("arguments")) {
        throw std::runtime_error("tools/call missing params.arguments");
    }
    if (!params.at("arguments").is_object()) {
        throw std::runtime_error("tools/call params.arguments must be an object");
    }

    return ToolCall{
        params.at("name").get<std::string>(),
        params.at("arguments"),
    };
}

const std::string& ToolCall::toolName() const noexcept {
    return tool_name_;
}

const nlohmann::json& ToolCall::arguments() const noexcept {
    return arguments_;
}

}  // namespace mcpguard::mcp
