#include <mcpguard/redis/InMemoryRateLimiter.h>

#include <algorithm>

namespace mcpguard::redis {

bool InMemoryRateLimiter::allow(const std::string& key, int limit, int window_seconds) noexcept {
    if (limit <= 0 || window_seconds <= 0) {
        return false;
    }

    const auto now = std::chrono::steady_clock::now();
    const auto window = std::chrono::seconds{window_seconds};

    std::lock_guard lock{mutex_};
    auto& state = windows_[key];
    if (state.count == 0 || now - state.window_start >= window) {
        state.window_start = now;
        state.count = 0;
    }

    ++state.count;
    return state.count <= limit;
}

}  // namespace mcpguard::redis
