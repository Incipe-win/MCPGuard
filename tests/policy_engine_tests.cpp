#include <mcpguard/mcp/JsonRpcRequest.h>
#include <mcpguard/mcp/ToolCall.h>
#include <mcpguard/policy/PolicyAction.h>
#include <mcpguard/policy/PolicyEngine.h>

#include <catch2/catch.hpp>

using mcpguard::mcp::JsonRpcRequest;
using mcpguard::mcp::ToolCall;
using mcpguard::policy::PolicyAction;
using mcpguard::policy::PolicyEngine;
using mcpguard::policy::PolicyRule;

namespace {

std::vector<PolicyRule> defaultRules() {
    return {
        {
            "shell.run",
            PolicyAction::Block,
            "Shell execution is disabled by default",
            {},
            {},
        },
        {
            "filesystem.read_file",
            PolicyAction::Allow,
            "",
            {"./workspace"},
            {".env", "id_rsa", "secrets", "*.pem"},
        },
        {
            "filesystem.write_file",
            PolicyAction::RequireApproval,
            "Writing files requires approval",
            {},
            {},
        },
    };
}

ToolCall makeToolCall(const std::string& name, const nlohmann::json& arguments = nlohmann::json::object()) {
    const auto request = JsonRpcRequest::parse(nlohmann::json{
        {"jsonrpc", "2.0"},
        {"id", 1},
        {"method", "tools/call"},
        {"params", {{"name", name}, {"arguments", arguments}}},
    });
    return ToolCall::fromRequest(request);
}

}  // namespace

TEST_CASE("PolicyEngine blocks shell.run", "[policy]") {
    const auto decision = PolicyEngine{defaultRules()}.evaluate(makeToolCall("shell.run", {{"command", "ls"}}));
    REQUIRE(decision.action == PolicyAction::Block);
}

TEST_CASE("PolicyEngine requires approval for filesystem.write_file", "[policy]") {
    const auto decision = PolicyEngine{defaultRules()}.evaluate(makeToolCall("filesystem.write_file", {{"path", "a.txt"}}));
    REQUIRE(decision.action == PolicyAction::RequireApproval);
}

TEST_CASE("PolicyEngine allows filesystem.read_file", "[policy]") {
    const auto decision = PolicyEngine{defaultRules()}.evaluate(makeToolCall("filesystem.read_file", {{"path", "./workspace/a.txt"}}));
    REQUIRE(decision.action == PolicyAction::Allow);
}

TEST_CASE("PolicyEngine fail-closes unknown tools", "[policy]") {
    const auto decision = PolicyEngine{defaultRules()}.evaluate(makeToolCall("browser.open", {{"url", "https://example.com"}}));
    REQUIRE(decision.action == PolicyAction::Block);
    REQUIRE(decision.reason == "No matching policy rule; fail-close");
}

TEST_CASE("PolicyEngine blocks arguments containing id_rsa", "[policy]") {
    const auto decision = PolicyEngine{defaultRules()}.evaluate(makeToolCall("filesystem.read_file", {{"path", "./workspace/id_rsa"}}));
    REQUIRE(decision.action == PolicyAction::Block);
    REQUIRE(decision.reason.find("id_rsa") != std::string::npos);
}
