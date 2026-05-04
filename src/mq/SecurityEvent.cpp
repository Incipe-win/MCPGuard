#include <mcpguard/mq/SecurityEvent.h>

#include <fmt/format.h>

#include <atomic>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <utility>

namespace mcpguard::mq {
namespace {

std::string makeEventId() {
    static std::atomic<unsigned long long> counter{0};
    const auto now = std::chrono::duration_cast<std::chrono::microseconds>(
                         std::chrono::system_clock::now().time_since_epoch())
                         .count();
    return fmt::format("evt-{:x}-{:x}", static_cast<unsigned long long>(now), ++counter);
}

std::string utcTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    auto utc = std::tm{};
    gmtime_r(&time, &utc);

    auto output = std::ostringstream{};
    output << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return output.str();
}

}  // namespace

SecurityEvent makeSecurityEvent(
    std::string trace_id,
    std::string event_type,
    std::string severity,
    nlohmann::json payload_json) {
    return SecurityEvent{
        makeEventId(),
        std::move(trace_id),
        std::move(event_type),
        std::move(severity),
        std::move(payload_json),
        utcTimestamp(),
    };
}

}  // namespace mcpguard::mq
