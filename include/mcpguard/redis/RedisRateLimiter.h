#pragma once

#include <mcpguard/config/ConfigLoader.h>
#include <mcpguard/redis/RateLimiter.h>

#include <memory>

namespace mcpguard::redis {

class RedisRateLimiter final : public RateLimiter {
public:
    explicit RedisRateLimiter(const config::RedisConfig& config);
    ~RedisRateLimiter() override;

    bool allow(const std::string& key, int limit, int window_seconds) noexcept override;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace mcpguard::redis
