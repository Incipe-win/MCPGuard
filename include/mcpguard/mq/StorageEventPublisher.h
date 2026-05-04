#pragma once

#include <mcpguard/mq/EventPublisher.h>
#include <mcpguard/storage/Storage.h>

#include <memory>

namespace mcpguard::mq {

class StorageEventPublisher final : public EventPublisher {
public:
    explicit StorageEventPublisher(std::shared_ptr<storage::Storage> storage);

    void publish(const SecurityEvent& event) noexcept override;

private:
    std::shared_ptr<storage::Storage> storage_;
};

}  // namespace mcpguard::mq
