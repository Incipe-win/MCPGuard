#pragma once

#include <mcpguard/mq/SecurityEvent.h>

namespace mcpguard::mq {

class EventPublisher {
public:
    virtual ~EventPublisher() = default;

    virtual void publish(const SecurityEvent& event) noexcept = 0;
};

}  // namespace mcpguard::mq
