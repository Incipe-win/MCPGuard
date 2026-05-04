#include <mcpguard/mq/StorageEventPublisher.h>

#include <utility>

namespace mcpguard::mq {

StorageEventPublisher::StorageEventPublisher(std::shared_ptr<storage::Storage> storage) : storage_(std::move(storage)) {}

void StorageEventPublisher::publish(const SecurityEvent& event) noexcept {
    if (!storage_) {
        return;
    }

    storage_->insertToolCallEvent({
        event.trace_id,
        event.event_type,
        {
            {"event_id", event.event_id},
            {"severity", event.severity},
            {"created_at", event.created_at},
            {"payload", event.payload_json},
        },
    });
}

}  // namespace mcpguard::mq
