#include <mcpguard/redis/InMemoryRateLimiter.h>

#include <catch2/catch.hpp>

using mcpguard::redis::InMemoryRateLimiter;

TEST_CASE("InMemoryRateLimiter rejects third call when limit is two", "[rate-limiter]") {
    InMemoryRateLimiter limiter;

    REQUIRE(limiter.allow("local-agent:filesystem.read_file", 2, 60));
    REQUIRE(limiter.allow("local-agent:filesystem.read_file", 2, 60));
    REQUIRE_FALSE(limiter.allow("local-agent:filesystem.read_file", 2, 60));
}

TEST_CASE("InMemoryRateLimiter counts different tool names separately", "[rate-limiter]") {
    InMemoryRateLimiter limiter;

    REQUIRE(limiter.allow("local-agent:filesystem.read_file", 2, 60));
    REQUIRE(limiter.allow("local-agent:filesystem.read_file", 2, 60));
    REQUIRE_FALSE(limiter.allow("local-agent:filesystem.read_file", 2, 60));

    REQUIRE(limiter.allow("local-agent:filesystem.write_file", 2, 60));
    REQUIRE(limiter.allow("local-agent:filesystem.write_file", 2, 60));
}
