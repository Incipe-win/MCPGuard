#include <mcpguard/storage/MySqlStorage.h>

#include <mcpguard/util/Logger.h>

#include <fmt/format.h>

#include <stdexcept>
#include <string>
#include <utility>

#ifdef MCPGUARD_WITH_MYSQL
#include <mysql.h>
#endif

namespace mcpguard::storage {

#ifdef MCPGUARD_WITH_MYSQL

class MySqlStorage::Impl {
public:
    explicit Impl(const config::MysqlConfig& config) {
        connection_ = mysql_init(nullptr);
        if (!connection_) {
            throw std::runtime_error("mysql_init failed");
        }

        unsigned int timeout_seconds = 2;
        mysql_options(connection_, MYSQL_OPT_CONNECT_TIMEOUT, &timeout_seconds);

        if (!mysql_real_connect(
                connection_,
                config.host.c_str(),
                config.user.c_str(),
                config.password.c_str(),
                config.database.c_str(),
                static_cast<unsigned int>(config.port),
                nullptr,
                0)) {
            const auto error = std::string{mysql_error(connection_)};
            mysql_close(connection_);
            connection_ = nullptr;
            throw std::runtime_error("failed to connect to MySQL: " + error);
        }

        util::Logger::get()->info(
            "MySQL storage connected host={} port={} database={} user={}",
            config.host,
            config.port,
            config.database,
            config.user);
    }

    ~Impl() {
        if (connection_) {
            mysql_close(connection_);
        }
    }

    void exec(const std::string& sql) noexcept {
        if (!connection_) {
            return;
        }

        if (mysql_query(connection_, sql.c_str()) != 0) {
            util::Logger::get()->warn("MySQL storage write failed: {}", mysql_error(connection_));
        }
    }

    std::string quote(const std::string& value) const {
        auto escaped = std::string(value.size() * 2 + 1, '\0');
        const auto length = mysql_real_escape_string(
            connection_,
            escaped.data(),
            value.data(),
            static_cast<unsigned long>(value.size()));
        escaped.resize(length);
        return "'" + escaped + "'";
    }

private:
    MYSQL* connection_{nullptr};
};

MySqlStorage::MySqlStorage(const config::MysqlConfig& config) : impl_(std::make_unique<Impl>(config)) {}

MySqlStorage::~MySqlStorage() = default;

void MySqlStorage::insertToolCallTrace(const ToolCallTraceRecord& record) noexcept {
    const auto sql = fmt::format(
        "insert into tool_call_traces "
        "(trace_id, agent_name, server_name, tool_name, decision, risk_level, latency_ms) "
        "values ({}, {}, {}, {}, {}, {}, {})",
        impl_->quote(record.trace_id),
        impl_->quote(record.agent_name),
        impl_->quote(record.server_name),
        impl_->quote(record.tool_name),
        impl_->quote(record.decision),
        impl_->quote(record.risk_level),
        record.latency_ms);
    impl_->exec(sql);
}

void MySqlStorage::insertToolCallEvent(const ToolCallEventRecord& record) noexcept {
    const auto sql = fmt::format(
        "insert into tool_call_events (trace_id, event_type, payload_json) values ({}, {}, {})",
        impl_->quote(record.trace_id),
        impl_->quote(record.event_type),
        impl_->quote(record.payload_json.dump()));
    impl_->exec(sql);
}

void MySqlStorage::insertSecurityIncident(const SecurityIncidentRecord& record) noexcept {
    const auto sql = fmt::format(
        "insert into security_incidents "
        "(trace_id, incident_type, severity, description, masked_value) "
        "values ({}, {}, {}, {}, {})",
        impl_->quote(record.trace_id),
        impl_->quote(record.incident_type),
        impl_->quote(record.severity),
        impl_->quote(record.description),
        impl_->quote(record.masked_value));
    impl_->exec(sql);
}

void MySqlStorage::insertApprovalRequest(const ApprovalRequestRecord& record) noexcept {
    const auto sql = fmt::format(
        "insert into approval_requests (trace_id, tool_name, arguments_json, status) values ({}, {}, {}, {})",
        impl_->quote(record.trace_id),
        impl_->quote(record.tool_name),
        impl_->quote(record.arguments_json.dump()),
        impl_->quote(record.status));
    impl_->exec(sql);
}

#else

class MySqlStorage::Impl {};

MySqlStorage::MySqlStorage(const config::MysqlConfig&) {
    throw std::runtime_error("MySqlStorage was compiled without MySQL client support");
}

MySqlStorage::~MySqlStorage() = default;

void MySqlStorage::insertToolCallTrace(const ToolCallTraceRecord&) noexcept {}
void MySqlStorage::insertToolCallEvent(const ToolCallEventRecord&) noexcept {}
void MySqlStorage::insertSecurityIncident(const SecurityIncidentRecord&) noexcept {}
void MySqlStorage::insertApprovalRequest(const ApprovalRequestRecord&) noexcept {}

#endif

}  // namespace mcpguard::storage
