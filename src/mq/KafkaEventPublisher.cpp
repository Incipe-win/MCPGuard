#include <mcpguard/mq/KafkaEventPublisher.h>

#include <mcpguard/util/Logger.h>

#include <stdexcept>

namespace mcpguard::mq {

KafkaEventPublisher::KafkaEventPublisher() {
    throw std::runtime_error("KafkaEventPublisher is not enabled; no Kafka/Redpanda client is configured");
}

void KafkaEventPublisher::publish(const SecurityEvent& event) noexcept {
    util::Logger::get()->warn(
        "event_publisher=kafka status=disabled event_id={} trace_id={} event_type={}",
        event.event_id,
        event.trace_id,
        event.event_type);
}

}  // namespace mcpguard::mq
