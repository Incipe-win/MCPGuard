#pragma once

#include <mcpguard/config/ConfigLoader.h>
#include <mcpguard/mcp/JsonRpcRequest.h>
#include <mcpguard/mq/EventPublisher.h>
#include <mcpguard/redis/RateLimiter.h>
#include <mcpguard/storage/Storage.h>

#include <memory>
#include <string>
#include <vector>

namespace mcpguard::proxy {

class HttpServer {
public:
    explicit HttpServer(config::AppConfig config);

    void run();

private:
    std::string handleJsonRpc(const std::string& body) const;
    std::string handleToolsCall(const mcp::JsonRpcRequest& request) const;
    void publishEvent(
        const std::string& trace_id,
        const std::string& event_type,
        const std::string& severity,
        nlohmann::json payload_json) const;
    static std::string makeTraceId();

    config::AppConfig config_;
    std::shared_ptr<storage::Storage> storage_;
    std::shared_ptr<redis::RateLimiter> rate_limiter_;
    std::vector<std::shared_ptr<mq::EventPublisher>> event_publishers_;
};

}  // namespace mcpguard::proxy
