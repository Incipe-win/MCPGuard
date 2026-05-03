#include <mcpguard/util/Logger.h>

#include <algorithm>
#include <cctype>
#include <utility>

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

namespace mcpguard::util {

std::shared_ptr<spdlog::logger> Logger::logger_;

void Logger::init(const std::string& level) {
    auto logger = spdlog::get("mcpguard");
    if (!logger) {
        logger = spdlog::stdout_color_mt("mcpguard");
    }

    logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    logger->set_level(parseLevel(level));

    spdlog::set_default_logger(logger);
    logger_ = std::move(logger);
}

std::shared_ptr<spdlog::logger> Logger::get() {
    if (!logger_) {
        init();
    }
    return logger_;
}

void Logger::setLevel(const std::string& level) {
    get()->set_level(parseLevel(level));
}

spdlog::level::level_enum Logger::parseLevel(const std::string& level) {
    auto normalized = level;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });

    if (normalized == "trace") {
        return spdlog::level::trace;
    }
    if (normalized == "debug") {
        return spdlog::level::debug;
    }
    if (normalized == "info") {
        return spdlog::level::info;
    }
    if (normalized == "warn" || normalized == "warning") {
        return spdlog::level::warn;
    }
    if (normalized == "error") {
        return spdlog::level::err;
    }
    if (normalized == "critical") {
        return spdlog::level::critical;
    }
    if (normalized == "off") {
        return spdlog::level::off;
    }

    return spdlog::level::info;
}

}  // namespace mcpguard::util
