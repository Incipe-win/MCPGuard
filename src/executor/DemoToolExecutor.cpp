#include <mcpguard/executor/DemoToolExecutor.h>

#include <stdexcept>

namespace mcpguard::executor {

nlohmann::json DemoToolExecutor::listTools() const {
    return {
        {
            "tools",
            nlohmann::json::array({
                {{"name", "filesystem.read_file"}},
                {{"name", "filesystem.write_file"}},
                {{"name", "shell.run"}},
            }),
        },
    };
}

nlohmann::json DemoToolExecutor::execute(const mcp::ToolCall& tool_call) const {
    if (tool_call.toolName() == "filesystem.read_file") {
        return {
            {"content", nlohmann::json::array({{{"type", "text"}, {"text", "mock file content"}}})},
            {"isError", false},
        };
    }

    if (tool_call.toolName() == "filesystem.write_file") {
        return {
            {"content", nlohmann::json::array({{{"type", "text"}, {"text", "mock write ok"}}})},
            {"isError", false},
        };
    }

    if (tool_call.toolName() == "shell.run") {
        return {
            {"content", nlohmann::json::array({{{"type", "text"}, {"text", "mock command output"}}})},
            {"isError", false},
        };
    }

    throw std::runtime_error("unsupported demo tool: " + tool_call.toolName());
}

}  // namespace mcpguard::executor
