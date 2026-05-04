#pragma once

#include <mcpguard/storage/Storage.h>

namespace mcpguard::storage {

class ConsoleStorage final : public Storage {
public:
    void insertToolCallTrace(const ToolCallTraceRecord& record) noexcept override;
    void insertToolCallEvent(const ToolCallEventRecord& record) noexcept override;
    void insertSecurityIncident(const SecurityIncidentRecord& record) noexcept override;
    void insertApprovalRequest(const ApprovalRequestRecord& record) noexcept override;
};

}  // namespace mcpguard::storage
