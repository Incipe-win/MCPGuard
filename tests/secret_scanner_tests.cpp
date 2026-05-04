#include <mcpguard/scanner/SecretScanner.h>

#include <catch2/catch.hpp>

using mcpguard::scanner::SecretScanner;

namespace {

std::string findMaskedValue(const std::vector<mcpguard::scanner::SecretFinding>& findings, const std::string& type) {
    for (const auto& finding : findings) {
        if (finding.type == type) {
            return finding.masked_value;
        }
    }
    return {};
}

}  // namespace

TEST_CASE("SecretScanner masks sk token", "[scanner]") {
    const auto findings = SecretScanner{}.scan("sk-1234567890abcdef");
    REQUIRE(findMaskedValue(findings, "openai_api_key") == "sk-****cdef");
}

TEST_CASE("SecretScanner masks ghp token", "[scanner]") {
    const auto findings = SecretScanner{}.scan("ghp_1234567890abcdef");
    REQUIRE(findMaskedValue(findings, "github_token") == "ghp_****cdef");
}

TEST_CASE("SecretScanner masks password assignment", "[scanner]") {
    const auto findings = SecretScanner{}.scan("password=123456");
    REQUIRE(findMaskedValue(findings, "password") == "password=****");
}

TEST_CASE("SecretScanner detects id_rsa", "[scanner]") {
    const auto findings = SecretScanner{}.scan("cat ~/.ssh/id_rsa");
    REQUIRE(findMaskedValue(findings, "id_rsa") == "id_****rsa");
}

TEST_CASE("SecretScanner detects mysql URLs", "[scanner]") {
    const auto findings = SecretScanner{}.scan("mysql://user:pass@127.0.0.1/db");
    REQUIRE(findMaskedValue(findings, "database_url") == "mysql://****");
}
