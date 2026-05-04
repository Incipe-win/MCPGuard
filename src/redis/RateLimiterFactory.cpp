#include <mcpguard/redis/RateLimiterFactory.h>

#include <mcpguard/redis/InMemoryRateLimiter.h>
#include <mcpguard/redis/RedisRateLimiter.h>
#include <mcpguard/util/Logger.h>

#include <exception>
#include <memory>

namespace mcpguard::redis {

std::shared_ptr<RateLimiter> createRateLimiter(const config::AppConfig& config) {
    if (!config.redis.enabled) {
        util::Logger::get()->info("Redis rate limiter disabled; using InMemoryRateLimiter");
        return std::make_shared<InMemoryRateLimiter>();
    }

#ifdef MCPGUARD_WITH_HIREDIS
    try {
        return std::make_shared<RedisRateLimiter>(config.redis);
    } catch (const std::exception& error) {
        util::Logger::get()->warn("Redis unavailable; using InMemoryRateLimiter: {}", error.what());
        return std::make_shared<InMemoryRateLimiter>();
    }
#else
    util::Logger::get()->warn("hiredis dependency is unavailable; using InMemoryRateLimiter");
    return std::make_shared<InMemoryRateLimiter>();
#endif
}

}  // namespace mcpguard::redis
