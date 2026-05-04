#pragma once

#include <string>

namespace mcpguard::scanner {

struct SecretFinding {
    std::string type;
    std::string severity;
    std::string masked_value;

    // Keep this in memory only. Do not write raw_value to logs, stdout, or audit output.
    std::string raw_value;
};

}  // namespace mcpguard::scanner
