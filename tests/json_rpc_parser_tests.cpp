#include <mcpguard/mcp/JsonRpcRequest.h>
#include <mcpguard/mcp/ToolCall.h>

#include <catch2/catch.hpp>

using mcpguard::mcp::JsonRpcRequest;
using mcpguard::mcp::ToolCall;

TEST_CASE("JsonRpcRequest parses normal tools/call request", "[jsonrpc]") {
    const auto request = JsonRpcRequest::parseText(R"({
        "jsonrpc": "2.0",
        "id": 1,
        "method": "tools/call",
        "params": {
            "name": "filesystem.read_file",
            "arguments": {
                "path": "./workspace/a.txt"
            }
        }
    })");

    REQUIRE(request.jsonrpc() == "2.0");
    REQUIRE(request.id() == 1);
    REQUIRE(request.method() == "tools/call");
    REQUIRE(request.isToolsCall());

    const auto tool_call = ToolCall::fromRequest(request);
    REQUIRE(tool_call.toolName() == "filesystem.read_file");
    REQUIRE(tool_call.arguments().at("path") == "./workspace/a.txt");
}

TEST_CASE("JsonRpcRequest rejects illegal JSON", "[jsonrpc]") {
    REQUIRE_THROWS_AS(JsonRpcRequest::parseText(R"({"jsonrpc": "2.0",)"), std::runtime_error);
}

TEST_CASE("JsonRpcRequest rejects missing method", "[jsonrpc]") {
    REQUIRE_THROWS_AS(JsonRpcRequest::parseText(R"({"jsonrpc": "2.0", "id": 1})"), std::runtime_error);
}

TEST_CASE("ToolCall rejects missing tool name", "[jsonrpc]") {
    const auto request = JsonRpcRequest::parseText(R"({
        "jsonrpc": "2.0",
        "id": 1,
        "method": "tools/call",
        "params": {
            "arguments": {}
        }
    })");

    REQUIRE_THROWS_AS(ToolCall::fromRequest(request), std::runtime_error);
}
