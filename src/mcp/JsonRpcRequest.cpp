#include <mcpguard/mcp/JsonRpcRequest.h>

#include <fmt/format.h>

#include <fstream>
#include <stdexcept>
#include <utility>

namespace mcpguard::mcp {

JsonRpcRequest::JsonRpcRequest(std::string jsonrpc, nlohmann::json id, std::string method, nlohmann::json params)
    : jsonrpc_(std::move(jsonrpc)),
      id_(std::move(id)),
      method_(std::move(method)),
      params_(std::move(params)) {}

JsonRpcRequest JsonRpcRequest::parse(const nlohmann::json& document) {
    if (!document.is_object()) {
        throw std::runtime_error("JSON-RPC request must be an object");
    }

    if (!document.contains("method")) {
        throw std::runtime_error("missing method");
    }
    if (!document.at("method").is_string()) {
        throw std::runtime_error("method must be a string");
    }

    auto jsonrpc = std::string{"2.0"};
    if (document.contains("jsonrpc")) {
        if (!document.at("jsonrpc").is_string()) {
            throw std::runtime_error("jsonrpc must be a string");
        }
        jsonrpc = document.at("jsonrpc").get<std::string>();
    }

    auto id = nlohmann::json{nullptr};
    if (document.contains("id")) {
        id = document.at("id");
    }

    auto params = nlohmann::json::object();
    if (document.contains("params")) {
        params = document.at("params");
    }

    return JsonRpcRequest{
        std::move(jsonrpc),
        std::move(id),
        document.at("method").get<std::string>(),
        std::move(params),
    };
}

JsonRpcRequest JsonRpcRequest::parseText(const std::string& text) {
    try {
        return parse(nlohmann::json::parse(text));
    } catch (const nlohmann::json::parse_error& error) {
        throw std::runtime_error(fmt::format("illegal JSON: {}", error.what()));
    }
}

JsonRpcRequest JsonRpcRequest::parseFile(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error(fmt::format("failed to open JSON file: {}", path.string()));
    }

    try {
        return parse(nlohmann::json::parse(input));
    } catch (const nlohmann::json::parse_error& error) {
        throw std::runtime_error(fmt::format("illegal JSON in {}: {}", path.string(), error.what()));
    }
}

const std::string& JsonRpcRequest::jsonrpc() const noexcept {
    return jsonrpc_;
}

const nlohmann::json& JsonRpcRequest::id() const noexcept {
    return id_;
}

const std::string& JsonRpcRequest::method() const noexcept {
    return method_;
}

const nlohmann::json& JsonRpcRequest::params() const noexcept {
    return params_;
}

bool JsonRpcRequest::isToolsList() const noexcept {
    return method_ == "tools/list";
}

bool JsonRpcRequest::isToolsCall() const noexcept {
    return method_ == "tools/call";
}

}  // namespace mcpguard::mcp
