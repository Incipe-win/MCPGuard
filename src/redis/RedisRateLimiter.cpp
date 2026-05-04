#include <mcpguard/redis/RedisRateLimiter.h>

#include <mcpguard/util/Logger.h>

#include <stdexcept>
#include <string>
#include <utility>

#ifdef MCPGUARD_WITH_HIREDIS
#include <hiredis/hiredis.h>
#endif

namespace mcpguard::redis {

#ifdef MCPGUARD_WITH_HIREDIS

class RedisRateLimiter::Impl {
public:
    explicit Impl(const config::RedisConfig& config) {
        const timeval timeout{2, 0};
        context_ = redisConnectWithTimeout(config.host.c_str(), config.port, timeout);
        if (!context_ || context_->err) {
            const auto error = context_ ? std::string{context_->errstr} : std::string{"redisConnectWithTimeout failed"};
            if (context_) {
                redisFree(context_);
                context_ = nullptr;
            }
            throw std::runtime_error("failed to connect to Redis: " + error);
        }

        util::Logger::get()->info("Redis rate limiter connected host={} port={}", config.host, config.port);
    }

    ~Impl() {
        if (context_) {
            redisFree(context_);
        }
    }

    bool allow(const std::string& key, int limit, int window_seconds) noexcept {
        if (!context_ || limit <= 0 || window_seconds <= 0) {
            return false;
        }

        auto* incr_reply = static_cast<redisReply*>(redisCommand(context_, "INCR %s", key.c_str()));
        if (!incr_reply) {
            util::Logger::get()->warn("Redis INCR failed; fail-open to keep proxy available");
            return true;
        }

        const auto count = incr_reply->integer;
        freeReplyObject(incr_reply);

        if (count == 1) {
            auto* expire_reply = static_cast<redisReply*>(redisCommand(context_, "EXPIRE %s %d", key.c_str(), window_seconds));
            if (!expire_reply) {
                util::Logger::get()->warn("Redis EXPIRE failed for rate limit key={}", key);
            } else {
                freeReplyObject(expire_reply);
            }
        }

        return count <= limit;
    }

private:
    redisContext* context_{nullptr};
};

RedisRateLimiter::RedisRateLimiter(const config::RedisConfig& config) : impl_(std::make_unique<Impl>(config)) {}

RedisRateLimiter::~RedisRateLimiter() = default;

bool RedisRateLimiter::allow(const std::string& key, int limit, int window_seconds) noexcept {
    return impl_->allow(key, limit, window_seconds);
}

#else

class RedisRateLimiter::Impl {};

RedisRateLimiter::RedisRateLimiter(const config::RedisConfig&) {
    throw std::runtime_error("RedisRateLimiter was compiled without hiredis support");
}

RedisRateLimiter::~RedisRateLimiter() = default;

bool RedisRateLimiter::allow(const std::string&, int, int) noexcept {
    return true;
}

#endif

}  // namespace mcpguard::redis
