#pragma once

#include <string>
#include <string_view>

namespace mcpguard::policy {

enum class PolicyAction {
    Allow,
    Block,
    RequireApproval,
};

PolicyAction policyActionFromString(std::string_view value);
std::string toString(PolicyAction action);

}  // namespace mcpguard::policy
