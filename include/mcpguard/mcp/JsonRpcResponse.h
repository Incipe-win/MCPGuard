#pragma once

#include <string>

#include <nlohmann/json.hpp>

namespace mcpguard::mcp {

class JsonRpcResponse {
public:
    static JsonRpcResponse parse(const nlohmann::json& document);
    static JsonRpcResponse parseText(const std::string& text);

    static JsonRpcResponse success(nlohmann::json id, nlohmann::json result);
    static JsonRpcResponse error(nlohmann::json id, int code, std::string message, nlohmann::json data = nullptr);

    const nlohmann::json& toJson() const noexcept;
    const nlohmann::json& id() const;
    const nlohmann::json& result() const;
    const nlohmann::json& errorObject() const;

    bool isSuccess() const noexcept;
    bool isError() const noexcept;

private:
    explicit JsonRpcResponse(nlohmann::json document);

    nlohmann::json document_;
};

}  // namespace mcpguard::mcp
