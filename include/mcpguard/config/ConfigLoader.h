#pragma once

#include <filesystem>
#include <mcpguard/policy/PolicyRule.h>
#include <string>
#include <vector>

namespace mcpguard::config {

struct ServerConfig {
    std::string listen_host{"127.0.0.1"};
    int listen_port{8787};
};

struct LogConfig {
    std::string level{"info"};
};

struct MysqlConfig {
    bool enabled{false};
    std::string host{"127.0.0.1"};
    int port{3306};
    std::string database{"mcpguard"};
    std::string user{"mcpguard"};
    std::string password{"mcpguard"};
};

struct RedisConfig {
    bool enabled{false};
    std::string host{"127.0.0.1"};
    int port{6379};
};

struct RateLimitConfig {
    int tool_calls_per_minute{60};
};

struct AppConfig {
    ServerConfig server;
    LogConfig log;
    MysqlConfig mysql;
    RedisConfig redis;
    RateLimitConfig rate_limit;
    std::vector<policy::PolicyRule> rules;
};

class ConfigLoader {
public:
    AppConfig load(const std::filesystem::path& path) const;
};

}  // namespace mcpguard::config
