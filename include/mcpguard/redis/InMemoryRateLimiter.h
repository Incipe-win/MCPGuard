#pragma once

#include <mcpguard/redis/RateLimiter.h>

#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

namespace mcpguard::redis {

class InMemoryRateLimiter final : public RateLimiter {
public:
    bool allow(const std::string& key, int limit, int window_seconds) noexcept override;

private:
    struct WindowState {
        std::chrono::steady_clock::time_point window_start;
        int count{0};
    };

    std::mutex mutex_;
    std::unordered_map<std::string, WindowState> windows_;
};

}  // namespace mcpguard::redis
