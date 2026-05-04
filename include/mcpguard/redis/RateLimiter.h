#pragma once

#include <string>

namespace mcpguard::redis {

class RateLimiter {
public:
    virtual ~RateLimiter() = default;

    virtual bool allow(const std::string& key, int limit, int window_seconds) noexcept = 0;
};

}  // namespace mcpguard::redis
