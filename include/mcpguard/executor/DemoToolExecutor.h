#pragma once

#include <mcpguard/mcp/ToolCall.h>

#include <nlohmann/json.hpp>

namespace mcpguard::executor {

class DemoToolExecutor {
public:
    nlohmann::json listTools() const;
    nlohmann::json execute(const mcp::ToolCall& tool_call) const;
};

}  // namespace mcpguard::executor
