#include <mcpguard/storage/ConsoleStorage.h>

#include <mcpguard/util/Logger.h>

namespace mcpguard::storage {

void ConsoleStorage::insertToolCallTrace(const ToolCallTraceRecord& record) noexcept {
    util::Logger::get()->info(
        "storage=console table=tool_call_traces trace_id={} agent_name={} server_name={} tool_name={} decision={} risk_level={} latency_ms={}",
        record.trace_id,
        record.agent_name,
        record.server_name,
        record.tool_name,
        record.decision,
        record.risk_level,
        record.latency_ms);
}

void ConsoleStorage::insertToolCallEvent(const ToolCallEventRecord& record) noexcept {
    util::Logger::get()->info(
        "storage=console table=tool_call_events trace_id={} event_type={} payload_json={}",
        record.trace_id,
        record.event_type,
        record.payload_json.dump());
}

void ConsoleStorage::insertSecurityIncident(const SecurityIncidentRecord& record) noexcept {
    util::Logger::get()->info(
        "storage=console table=security_incidents trace_id={} incident_type={} severity={} description=\"{}\" masked_value={}",
        record.trace_id,
        record.incident_type,
        record.severity,
        record.description,
        record.masked_value);
}

void ConsoleStorage::insertApprovalRequest(const ApprovalRequestRecord& record) noexcept {
    util::Logger::get()->info(
        "storage=console table=approval_requests trace_id={} tool_name={} status={} arguments_json={}",
        record.trace_id,
        record.tool_name,
        record.status,
        record.arguments_json.dump());
}

}  // namespace mcpguard::storage
