#pragma once

#include <string>

#include <nlohmann/json.hpp>

namespace mcpguard::storage {

struct ToolCallTraceRecord {
    std::string trace_id;
    std::string agent_name;
    std::string server_name;
    std::string tool_name;
    std::string decision;
    std::string risk_level;
    int latency_ms{0};
};

struct ToolCallEventRecord {
    std::string trace_id;
    std::string event_type;
    nlohmann::json payload_json;
};

struct SecurityIncidentRecord {
    std::string trace_id;
    std::string incident_type;
    std::string severity;
    std::string description;
    std::string masked_value;
};

struct ApprovalRequestRecord {
    std::string trace_id;
    std::string tool_name;
    nlohmann::json arguments_json;
    std::string status;
};

class Storage {
public:
    virtual ~Storage() = default;

    virtual void insertToolCallTrace(const ToolCallTraceRecord& record) noexcept = 0;
    virtual void insertToolCallEvent(const ToolCallEventRecord& record) noexcept = 0;
    virtual void insertSecurityIncident(const SecurityIncidentRecord& record) noexcept = 0;
    virtual void insertApprovalRequest(const ApprovalRequestRecord& record) noexcept = 0;
};

}  // namespace mcpguard::storage
