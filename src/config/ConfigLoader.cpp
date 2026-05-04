#include <mcpguard/config/ConfigLoader.h>

#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <vector>

namespace mcpguard::config {
namespace {

template <typename T>
void assignIfPresent(const nlohmann::json& object, const char* key, T& target) {
    if (object.contains(key)) {
        target = object.at(key).get<T>();
    }
}

std::vector<std::string> readStringList(const nlohmann::json& object, const char* key) {
    if (!object.contains(key)) {
        return {};
    }
    if (!object.at(key).is_array()) {
        throw std::runtime_error(fmt::format("{} must be an array", key));
    }
    return object.at(key).get<std::vector<std::string>>();
}

policy::PolicyRule parsePolicyRule(const nlohmann::json& value) {
    if (!value.is_object()) {
        throw std::runtime_error("policy rule must be an object");
    }
    if (!value.contains("tool") || !value.at("tool").is_string()) {
        throw std::runtime_error("policy rule missing string tool");
    }
    if (!value.contains("action") || !value.at("action").is_string()) {
        throw std::runtime_error("policy rule missing string action");
    }

    policy::PolicyRule rule;
    rule.tool = value.at("tool").get<std::string>();
    rule.action = policy::policyActionFromString(value.at("action").get<std::string>());
    assignIfPresent(value, "reason", rule.reason);
    rule.allow_paths = readStringList(value, "allow_paths");
    rule.deny_patterns = readStringList(value, "deny_patterns");
    return rule;
}

}  // namespace

AppConfig ConfigLoader::load(const std::filesystem::path& path) const {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error(fmt::format("failed to open config file: {}", path.string()));
    }

    try {
        const auto document = nlohmann::json::parse(input);
        AppConfig config;

        if (document.contains("server")) {
            const auto& server = document.at("server");
            if (!server.is_object()) {
                throw std::runtime_error("server must be an object");
            }
            assignIfPresent(server, "listen_host", config.server.listen_host);
            assignIfPresent(server, "listen_port", config.server.listen_port);
        }

        if (document.contains("log")) {
            const auto& log = document.at("log");
            if (!log.is_object()) {
                throw std::runtime_error("log must be an object");
            }
            assignIfPresent(log, "level", config.log.level);
        }

        if (document.contains("mysql")) {
            const auto& mysql = document.at("mysql");
            if (!mysql.is_object()) {
                throw std::runtime_error("mysql must be an object");
            }
            assignIfPresent(mysql, "enabled", config.mysql.enabled);
            assignIfPresent(mysql, "host", config.mysql.host);
            assignIfPresent(mysql, "port", config.mysql.port);
            assignIfPresent(mysql, "database", config.mysql.database);
            assignIfPresent(mysql, "user", config.mysql.user);
            assignIfPresent(mysql, "password", config.mysql.password);
        }

        if (document.contains("redis")) {
            const auto& redis = document.at("redis");
            if (!redis.is_object()) {
                throw std::runtime_error("redis must be an object");
            }
            assignIfPresent(redis, "enabled", config.redis.enabled);
            assignIfPresent(redis, "host", config.redis.host);
            assignIfPresent(redis, "port", config.redis.port);
        }

        if (document.contains("rate_limit")) {
            const auto& rate_limit = document.at("rate_limit");
            if (!rate_limit.is_object()) {
                throw std::runtime_error("rate_limit must be an object");
            }
            assignIfPresent(rate_limit, "tool_calls_per_minute", config.rate_limit.tool_calls_per_minute);
        }

        if (document.contains("rules")) {
            const auto& rules = document.at("rules");
            if (!rules.is_array()) {
                throw std::runtime_error("rules must be an array");
            }
            config.rules.reserve(rules.size());
            for (const auto& rule : rules) {
                config.rules.push_back(parsePolicyRule(rule));
            }
        }

        return config;
    } catch (const nlohmann::json::exception& error) {
        throw std::runtime_error(fmt::format("invalid config file {}: {}", path.string(), error.what()));
    }
}

}  // namespace mcpguard::config
