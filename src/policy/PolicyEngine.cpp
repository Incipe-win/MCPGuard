#include <mcpguard/policy/PolicyEngine.h>

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

namespace mcpguard::policy {
namespace {

constexpr std::array<std::string_view, 4> kSensitiveArgumentPatterns{
    ".env",
    "id_rsa",
    "secrets",
    ".pem",
};

std::string normalizePattern(std::string pattern) {
    pattern.erase(std::remove(pattern.begin(), pattern.end(), '*'), pattern.end());
    return pattern;
}

}  // namespace

PolicyEngine::PolicyEngine(std::vector<PolicyRule> rules) : rules_(std::move(rules)) {}

PolicyDecision PolicyEngine::evaluate(const mcp::ToolCall& tool_call) const {
    const auto* rule = findRule(tool_call.toolName());

    if (rule && rule->action == PolicyAction::Block) {
        return PolicyDecision{
            rule->action,
            rule->reason.empty() ? "Matched policy rule" : rule->reason,
            rule->tool,
            riskLevelForAction(rule->action),
        };
    }

    std::string matched_pattern;
    if (hasDeniedArgument(tool_call, rule, matched_pattern)) {
        return PolicyDecision{
            PolicyAction::Block,
            "Blocked by denied argument pattern: " + matched_pattern,
            rule ? rule->tool : std::string{},
            "high",
        };
    }

    if (!rule) {
        return PolicyDecision{
            PolicyAction::Block,
            "No matching policy rule; fail-close",
            {},
            "high",
        };
    }

    return PolicyDecision{
        rule->action,
        rule->reason.empty() ? "Matched policy rule" : rule->reason,
        rule->tool,
        riskLevelForAction(rule->action),
    };
}

const PolicyRule* PolicyEngine::findRule(const std::string& tool_name) const noexcept {
    for (const auto& rule : rules_) {
        if (rule.tool == tool_name) {
            return &rule;
        }
    }
    return nullptr;
}

bool PolicyEngine::hasDeniedArgument(
    const mcp::ToolCall& tool_call,
    const PolicyRule* rule,
    std::string& matched_pattern) const {
    const auto arguments_text = tool_call.arguments().dump();

    for (const auto pattern : kSensitiveArgumentPatterns) {
        if (containsPattern(arguments_text, std::string{pattern})) {
            matched_pattern = std::string{pattern};
            return true;
        }
    }

    if (!rule) {
        return false;
    }

    for (const auto& pattern : rule->deny_patterns) {
        if (containsPattern(arguments_text, pattern)) {
            matched_pattern = pattern;
            return true;
        }
    }

    return false;
}

bool PolicyEngine::containsPattern(const std::string& value, const std::string& pattern) {
    const auto normalized = normalizePattern(pattern);
    return !normalized.empty() && value.find(normalized) != std::string::npos;
}

std::string PolicyEngine::riskLevelForAction(PolicyAction action) {
    switch (action) {
    case PolicyAction::Allow:
        return "low";
    case PolicyAction::RequireApproval:
        return "medium";
    case PolicyAction::Block:
        return "high";
    }

    return "high";
}

}  // namespace mcpguard::policy
