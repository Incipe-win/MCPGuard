#include <mcpguard/mq/ConsoleEventPublisher.h>

#include <mcpguard/util/Logger.h>

namespace mcpguard::mq {

void ConsoleEventPublisher::publish(const SecurityEvent& event) noexcept {
    util::Logger::get()->info(
        "event_publisher=console event_id={} trace_id={} event_type={} severity={} created_at={} payload_json={}",
        event.event_id,
        event.trace_id,
        event.event_type,
        event.severity,
        event.created_at,
        event.payload_json.dump());
}

}  // namespace mcpguard::mq
