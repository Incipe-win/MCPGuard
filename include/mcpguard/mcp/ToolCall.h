#pragma once

#include <mcpguard/mcp/JsonRpcRequest.h>

#include <string>

#include <nlohmann/json.hpp>

namespace mcpguard::mcp {

class ToolCall {
public:
    ToolCall(std::string tool_name, nlohmann::json arguments);

    static ToolCall fromRequest(const JsonRpcRequest& request);

    const std::string& toolName() const noexcept;
    const nlohmann::json& arguments() const noexcept;

private:
    std::string tool_name_;
    nlohmann::json arguments_;
};

}  // namespace mcpguard::mcp
