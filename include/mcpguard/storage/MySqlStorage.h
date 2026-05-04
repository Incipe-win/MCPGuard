#pragma once

#include <mcpguard/config/ConfigLoader.h>
#include <mcpguard/storage/Storage.h>

#include <memory>

namespace mcpguard::storage {

class MySqlStorage final : public Storage {
public:
    explicit MySqlStorage(const config::MysqlConfig& config);
    ~MySqlStorage() override;

    void insertToolCallTrace(const ToolCallTraceRecord& record) noexcept override;
    void insertToolCallEvent(const ToolCallEventRecord& record) noexcept override;
    void insertSecurityIncident(const SecurityIncidentRecord& record) noexcept override;
    void insertApprovalRequest(const ApprovalRequestRecord& record) noexcept override;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace mcpguard::storage
