#include <mcpguard/config/ConfigLoader.h>

#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>

namespace mcpguard::config {
namespace {

template <typename T>
void assignIfPresent(const nlohmann::json& object, const char* key, T& target) {
    if (object.contains(key)) {
        target = object.at(key).get<T>();
    }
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

        return config;
    } catch (const nlohmann::json::exception& error) {
        throw std::runtime_error(fmt::format("invalid config file {}: {}", path.string(), error.what()));
    }
}

}  // namespace mcpguard::config
