#include <mcpguard/scanner/SecretScanner.h>

#include <algorithm>
#include <regex>
#include <utility>

namespace mcpguard::scanner {
namespace {

void addFinding(
    std::vector<SecretFinding>& findings,
    std::string type,
    std::string severity,
    std::string masked_value,
    std::string raw_value) {
    findings.push_back(SecretFinding{
        std::move(type),
        std::move(severity),
        std::move(masked_value),
        std::move(raw_value),
    });
}

std::string makeMaskedValue(const std::string& type, const std::string& raw_value) {
    if (type == "password") {
        return "password=****";
    }

    if (type == "database_url") {
        const auto scheme_end = raw_value.find("://");
        if (scheme_end != std::string::npos) {
            return raw_value.substr(0, scheme_end + 3) + "****";
        }
        return "database://****";
    }

    if (type == "jwt") {
        const auto first_dot = raw_value.find('.');
        if (first_dot == std::string::npos) {
            return "jwt.****.****";
        }
        return raw_value.substr(0, std::min<std::size_t>(first_dot, 3)) + ".****.****";
    }

    if (raw_value.size() <= 8) {
        return raw_value.substr(0, std::min<std::size_t>(raw_value.size(), 2)) + "****";
    }

    std::size_t prefix_size = 4;
    if (raw_value.rfind("sk-", 0) == 0) {
        prefix_size = 3;
    }

    return raw_value.substr(0, prefix_size) + "****" + raw_value.substr(raw_value.size() - 4);
}

void scanRegex(
    std::vector<SecretFinding>& findings,
    const std::string& input,
    const std::string& type,
    const std::string& severity,
    const std::regex& pattern) {
    for (auto it = std::sregex_iterator(input.begin(), input.end(), pattern); it != std::sregex_iterator{}; ++it) {
        const auto raw_value = it->str();
        addFinding(findings, type, severity, makeMaskedValue(type, raw_value), raw_value);
    }
}

void scanLiteral(
    std::vector<SecretFinding>& findings,
    const std::string& input,
    const std::string& type,
    const std::string& severity,
    const std::string& literal,
    const std::string& masked_value) {
    if (input.find(literal) != std::string::npos) {
        addFinding(findings, type, severity, masked_value, literal);
    }
}

void replaceAll(std::string& value, const std::string& needle, const std::string& replacement) {
    if (needle.empty()) {
        return;
    }

    std::size_t offset = 0;
    while ((offset = value.find(needle, offset)) != std::string::npos) {
        value.replace(offset, needle.size(), replacement);
        offset += replacement.size();
    }
}

}  // namespace

std::vector<SecretFinding> SecretScanner::scan(const std::string& input) const {
    std::vector<SecretFinding> findings;

    scanRegex(
        findings,
        input,
        "openai_api_key",
        "high",
        std::regex{R"(sk-[A-Za-z0-9_-]{6,})"});
    scanRegex(
        findings,
        input,
        "github_token",
        "high",
        std::regex{R"(ghp_[A-Za-z0-9_]{6,})"});
    scanRegex(
        findings,
        input,
        "jwt",
        "high",
        std::regex{R"([A-Za-z0-9_-]{3,}\.[A-Za-z0-9_-]{3,}\.[A-Za-z0-9_-]{3,})"});
    scanRegex(
        findings,
        input,
        "aws_access_key",
        "high",
        std::regex{R"(AKIA[0-9A-Z]{8,20})"});
    scanRegex(
        findings,
        input,
        "password",
        "high",
        std::regex{R"(password=[^\s"'&]+)", std::regex_constants::icase});
    scanRegex(
        findings,
        input,
        "database_url",
        "high",
        std::regex{R"((mysql|postgres|redis)://[^\s"'<>]+)", std::regex_constants::icase});

    scanLiteral(findings, input, "ssh_private_key", "high", "BEGIN OPENSSH PRIVATE KEY", "BEGIN **** PRIVATE KEY");
    scanLiteral(findings, input, "env_file", "high", ".env", ".****env");
    scanLiteral(findings, input, "id_rsa", "high", "id_rsa", "id_****rsa");
    scanLiteral(findings, input, "pem_file", "high", ".pem", "****.pem");

    return findings;
}

std::string SecretScanner::redact(const std::string& input) const {
    auto redacted = input;
    for (const auto& finding : scan(input)) {
        replaceAll(redacted, finding.raw_value, finding.masked_value);
    }
    return redacted;
}

std::string SecretScanner::maskValue(const std::string& type, const std::string& raw_value) {
    return makeMaskedValue(type, raw_value);
}

}  // namespace mcpguard::scanner
