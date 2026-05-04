#pragma once

#include <mcpguard/scanner/SecretFinding.h>

#include <string>
#include <vector>

namespace mcpguard::scanner {

class SecretScanner {
public:
    std::vector<SecretFinding> scan(const std::string& input) const;
    std::string redact(const std::string& input) const;

private:
    static std::string maskValue(const std::string& type, const std::string& raw_value);
};

}  // namespace mcpguard::scanner
