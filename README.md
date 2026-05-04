# MCPGuard

MCPGuard is a runtime security gateway for AI Agent / MCP tool calls. The long-term goal is to intercept, audit, block, and replay MCP `tools/call` requests so agents cannot silently overreach into files, execute dangerous commands, leak secrets, or consume poisoned tool output.

This repository is currently in the project skeleton phase. Complex gateway and policy logic is intentionally out of scope for this stage.

## Current Features

- xmake-based C++20 project.
- Minimal `mcpguard` CLI with:
  - `mcpguard version`
  - `mcpguard help`
  - `mcpguard parse-json <file>`
  - `mcpguard check-policy <file> --config <config>`
  - `mcpguard scan-secret <file>`
  - `mcpguard proxy --config <config>`
- `Logger` wrapper around spdlog.
- `ConfigLoader` for reading `config/mcpguard.json`.
- MCP JSON-RPC request and response models.
- `tools/list` and `tools/call` request parsing.
- `ToolCall` model extraction from `tools/call` requests.
- Policy engine decisions: `allow`, `block`, and `require_approval`.
- Fail-close policy behavior for unknown tools.
- Secret scanner for API keys, tokens, private key markers, password assignments, database URLs, and sensitive filenames.
- Policy integration that blocks private key, `id_rsa`, and `.env` findings and upgrades high-risk findings to `require_approval`.
- Minimal MCP JSON-RPC HTTP proxy using Boost.Asio / Boost.Beast.
- Demo tool executor for `tools/list` and mock `tools/call` results.
- Storage abstraction for tool-call traces, events, security incidents, and approval requests.
- MySQL trace storage when `libmysqlclient` is available; ConsoleStorage fallback when MySQL is disabled or unavailable.
- Rate limiter abstraction with Redis+hiredis support when available and InMemoryRateLimiter fallback.
- Per-minute tool-call rate limiting by `agent_name + tool_name`.
- Event publishing abstraction for security events.
- Console and storage-backed event publishers for MCP tool-call events.
- JSON configuration using nlohmann_json.
- fmt available for formatted errors and future diagnostics.

## Build

```sh
xmake
```

Running `xmake` also keeps `compile_commands.json` updated for clangd-based editors such as VSCode.

Boost is declared in `xmake.lua`. In this environment xmake resolves the system Boost installation. If your system does not have Boost headers/libraries, install them with your OS package manager, for example `sudo apt install libboost-all-dev` on Debian/Ubuntu, or let xmake fetch the declared package.

MySQL storage uses the system MySQL C client when `/usr/include/mysql/mysql.h` and `libmysqlclient.so` are available. On Debian/Ubuntu install it with:

```sh
sudo apt install default-libmysqlclient-dev
```

If the MySQL client library is not available at build time, MCPGuard still builds with ConsoleStorage. If MySQL is enabled in config but the server connection fails at runtime, the proxy logs a warning and falls back to ConsoleStorage instead of crashing.

Redis rate limiting is an optional enhancement. If hiredis is not available at build time, or Redis is unavailable at runtime, MCPGuard logs a warning and uses InMemoryRateLimiter. On Debian/Ubuntu, install hiredis with:

```sh
sudo apt install libhiredis-dev
```

Event publishing currently supports console logs and storage-backed events through `tool_call_events`. Kafka / Redpanda publishing is intentionally not implemented yet; `KafkaEventPublisher` is present only as a disabled placeholder so the interface boundary is explicit.

## Run

```sh
xmake run mcpguard version
xmake run mcpguard help
xmake run mcpguard parse-json examples/tool_call.json
xmake run mcpguard check-policy examples/tool_call.json --config config/mcpguard.json
xmake run mcpguard scan-secret examples/tool_call.json
xmake run mcpguard proxy --config config/mcpguard.json
```

## Tests

Unit tests are managed by xmake and use Catch2. They cover JSON-RPC parsing, policy decisions, secret scanning, and the in-memory rate limiter. Tests do not depend on real MySQL or Redis services.

```sh
xmake test
```

## Proxy Smoke Test

```sh
curl -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\",\"params\":{}}"
curl -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"shell.run\",\"arguments\":{\"command\":\"ls\"}}}"
```

## Configuration

Default configuration lives at `config/mcpguard.json`.

```json
{
  "server": {
    "listen_host": "127.0.0.1",
    "listen_port": 8787
  },
  "log": {
    "level": "info"
  },
  "mysql": {
    "enabled": true,
    "host": "127.0.0.1",
    "port": 3306,
    "database": "mcpguard",
    "user": "mcpguard",
    "password": "mcpguard"
  },
  "redis": {
    "enabled": true,
    "host": "127.0.0.1",
    "port": 6379
  },
  "rate_limit": {
    "tool_calls_per_minute": 60
  }
}
```

## MySQL Schema

Initialize the storage schema with:

```sh
mysql -u mcpguard -p mcpguard < migrations/001_init.sql
```

## Security Events

The proxy publishes these event types during `tools/call` handling:

- `mcp.tool.call.started`
- `mcp.tool.call.allowed`
- `mcp.tool.call.blocked`
- `mcp.secret.detected`
- `mcp.approval.required`
- `mcp.rate_limit.blocked`

## Roadmap

- Expand MCP JSON-RPC models with more protocol message types.
- Expand the proxy from demo executor to upstream MCP server forwarding.
- Add richer policy conditions and audit decisions.
- Add command and filesystem risk classifiers.
- Expand secret scanning to request and response payloads.
- Add audit log persistence.
- Add Kafka / Redpanda event publisher.
- Add replay tooling for captured MCP tool calls.
- Add unit tests for config, CLI, and policy primitives.
