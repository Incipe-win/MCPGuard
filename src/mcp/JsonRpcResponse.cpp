#include <mcpguard/mcp/JsonRpcResponse.h>

#include <fmt/format.h>

#include <stdexcept>
#include <utility>

namespace mcpguard::mcp {

JsonRpcResponse JsonRpcResponse::parse(const nlohmann::json& document) {
    if (!document.is_object()) {
        throw std::runtime_error("JSON-RPC response must be an object");
    }
    if (!document.contains("id")) {
        throw std::runtime_error("JSON-RPC response missing id");
    }

    const auto has_result = document.contains("result");
    const auto has_error = document.contains("error");
    if (has_result == has_error) {
        throw std::runtime_error("JSON-RPC response must contain exactly one of result or error");
    }

    if (has_error) {
        const auto& error = document.at("error");
        if (!error.is_object()) {
            throw std::runtime_error("JSON-RPC error response error must be an object");
        }
        if (!error.contains("code") || !error.at("code").is_number_integer()) {
            throw std::runtime_error("JSON-RPC error response missing integer error.code");
        }
        if (!error.contains("message") || !error.at("message").is_string()) {
            throw std::runtime_error("JSON-RPC error response missing string error.message");
        }
    }

    return JsonRpcResponse{document};
}

JsonRpcResponse JsonRpcResponse::parseText(const std::string& text) {
    try {
        return parse(nlohmann::json::parse(text));
    } catch (const nlohmann::json::parse_error& error) {
        throw std::runtime_error(fmt::format("illegal JSON: {}", error.what()));
    }
}

JsonRpcResponse JsonRpcResponse::success(nlohmann::json id, nlohmann::json result) {
    return JsonRpcResponse{
        {
            {"jsonrpc", "2.0"},
            {"id", std::move(id)},
            {"result", std::move(result)},
        },
    };
}

JsonRpcResponse JsonRpcResponse::error(nlohmann::json id, int code, std::string message, nlohmann::json data) {
    auto error_object = nlohmann::json{
        {"code", code},
        {"message", std::move(message)},
    };

    if (!data.is_null()) {
        error_object["data"] = std::move(data);
    }

    return JsonRpcResponse{
        {
            {"jsonrpc", "2.0"},
            {"id", std::move(id)},
            {"error", std::move(error_object)},
        },
    };
}

const nlohmann::json& JsonRpcResponse::toJson() const noexcept {
    return document_;
}

const nlohmann::json& JsonRpcResponse::id() const {
    return document_.at("id");
}

const nlohmann::json& JsonRpcResponse::result() const {
    return document_.at("result");
}

const nlohmann::json& JsonRpcResponse::errorObject() const {
    return document_.at("error");
}

bool JsonRpcResponse::isSuccess() const noexcept {
    return document_.contains("result");
}

bool JsonRpcResponse::isError() const noexcept {
    return document_.contains("error");
}

JsonRpcResponse::JsonRpcResponse(nlohmann::json document) : document_(std::move(document)) {}

}  // namespace mcpguard::mcp
