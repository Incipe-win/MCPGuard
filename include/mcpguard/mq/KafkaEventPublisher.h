#pragma once

#include <mcpguard/mq/EventPublisher.h>

namespace mcpguard::mq {

class KafkaEventPublisher final : public EventPublisher {
public:
    KafkaEventPublisher();

    void publish(const SecurityEvent& event) noexcept override;
};

}  // namespace mcpguard::mq
