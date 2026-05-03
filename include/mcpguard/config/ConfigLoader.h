#pragma once

#include <filesystem>
#include <string>

namespace mcpguard::config {

struct ServerConfig {
    std::string listen_host{"127.0.0.1"};
    int listen_port{8787};
};

struct LogConfig {
    std::string level{"info"};
};

struct AppConfig {
    ServerConfig server;
    LogConfig log;
};

class ConfigLoader {
public:
    AppConfig load(const std::filesystem::path& path) const;
};

}  // namespace mcpguard::config
