#pragma once

#include <mcpguard/policy/PolicyAction.h>

#include <string>
#include <vector>

namespace mcpguard::policy {

struct PolicyRule {
    std::string tool;
    PolicyAction action{PolicyAction::Block};
    std::string reason;
    std::vector<std::string> allow_paths;
    std::vector<std::string> deny_patterns;
};

}  // namespace mcpguard::policy
