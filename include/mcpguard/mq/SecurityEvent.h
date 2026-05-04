#pragma once

#include <string>

#include <nlohmann/json.hpp>

namespace mcpguard::mq {

struct SecurityEvent {
    std::string event_id;
    std::string trace_id;
    std::string event_type;
    std::string severity;
    nlohmann::json payload_json;
    std::string created_at;
};

SecurityEvent makeSecurityEvent(
    std::string trace_id,
    std::string event_type,
    std::string severity,
    nlohmann::json payload_json);

}  // namespace mcpguard::mq
