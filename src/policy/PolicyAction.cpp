#include <mcpguard/policy/PolicyAction.h>

#include <stdexcept>

namespace mcpguard::policy {

PolicyAction policyActionFromString(std::string_view value) {
    if (value == "allow") {
        return PolicyAction::Allow;
    }
    if (value == "block") {
        return PolicyAction::Block;
    }
    if (value == "require_approval") {
        return PolicyAction::RequireApproval;
    }

    throw std::runtime_error("unknown policy action: " + std::string{value});
}

std::string toString(PolicyAction action) {
    switch (action) {
    case PolicyAction::Allow:
        return "allow";
    case PolicyAction::Block:
        return "block";
    case PolicyAction::RequireApproval:
        return "require_approval";
    }

    return "block";
}

}  // namespace mcpguard::policy
