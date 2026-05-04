#pragma once

#include <filesystem>
#include <string>

#include <nlohmann/json.hpp>

namespace mcpguard::mcp {

class JsonRpcRequest {
public:
    JsonRpcRequest(std::string jsonrpc, nlohmann::json id, std::string method, nlohmann::json params);

    static JsonRpcRequest parse(const nlohmann::json& document);
    static JsonRpcRequest parseText(const std::string& text);
    static JsonRpcRequest parseFile(const std::filesystem::path& path);

    const std::string& jsonrpc() const noexcept;
    const nlohmann::json& id() const noexcept;
    const std::string& method() const noexcept;
    const nlohmann::json& params() const noexcept;

    bool isToolsList() const noexcept;
    bool isToolsCall() const noexcept;

private:
    std::string jsonrpc_;
    nlohmann::json id_;
    std::string method_;
    nlohmann::json params_;
};

}  // namespace mcpguard::mcp
