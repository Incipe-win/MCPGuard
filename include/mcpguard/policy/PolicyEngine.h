#pragma once

#include <mcpguard/mcp/ToolCall.h>
#include <mcpguard/policy/PolicyDecision.h>
#include <mcpguard/policy/PolicyRule.h>

#include <string>
#include <vector>

namespace mcpguard::policy {

class PolicyEngine {
public:
    explicit PolicyEngine(std::vector<PolicyRule> rules);

    PolicyDecision evaluate(const mcp::ToolCall& tool_call) const;

private:
    const PolicyRule* findRule(const std::string& tool_name) const noexcept;
    bool hasDeniedArgument(const mcp::ToolCall& tool_call, const PolicyRule* rule, std::string& matched_pattern) const;
    static bool containsPattern(const std::string& value, const std::string& pattern);
    static std::string riskLevelForAction(PolicyAction action);

    std::vector<PolicyRule> rules_;
};

}  // namespace mcpguard::policy
