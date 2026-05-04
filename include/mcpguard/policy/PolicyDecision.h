#pragma once

#include <mcpguard/policy/PolicyAction.h>

#include <string>

namespace mcpguard::policy {

struct PolicyDecision {
    PolicyAction action{PolicyAction::Block};
    std::string reason;
    std::string matched_rule;
    std::string risk_level{"high"};
};

}  // namespace mcpguard::policy
