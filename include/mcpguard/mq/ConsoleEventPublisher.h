#pragma once

#include <mcpguard/mq/EventPublisher.h>

namespace mcpguard::mq {

class ConsoleEventPublisher final : public EventPublisher {
public:
    void publish(const SecurityEvent& event) noexcept override;
};

}  // namespace mcpguard::mq
