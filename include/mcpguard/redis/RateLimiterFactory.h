#pragma once

#include <mcpguard/config/ConfigLoader.h>
#include <mcpguard/redis/RateLimiter.h>

#include <memory>

namespace mcpguard::redis {

std::shared_ptr<RateLimiter> createRateLimiter(const config::AppConfig& config);

}  // namespace mcpguard::redis
