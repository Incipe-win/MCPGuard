#pragma once

#include <memory>
#include <string>

#include <spdlog/logger.h>

namespace mcpguard::util {

class Logger {
public:
    static void init(const std::string& level = "info");
    static std::shared_ptr<spdlog::logger> get();
    static void setLevel(const std::string& level);

private:
    static spdlog::level::level_enum parseLevel(const std::string& level);
    static std::shared_ptr<spdlog::logger> logger_;
};

}  // namespace mcpguard::util
