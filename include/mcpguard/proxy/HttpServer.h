#pragma once

#include <mcpguard/config/ConfigLoader.h>
#include <mcpguard/mcp/JsonRpcRequest.h>
#include <mcpguard/storage/Storage.h>

#include <memory>
#include <string>

namespace mcpguard::proxy {

class HttpServer {
public:
    explicit HttpServer(config::AppConfig config);

    void run();

private:
    std::string handleJsonRpc(const std::string& body) const;
    std::string handleToolsCall(const mcp::JsonRpcRequest& request) const;
    static std::string makeTraceId();

    config::AppConfig config_;
    std::shared_ptr<storage::Storage> storage_;
};

}  // namespace mcpguard::proxy
