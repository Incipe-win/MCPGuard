# MCPGuard

MCPGuard is a runtime firewall for AI agents.
It inspects, blocks, approves, audits, and replays MCP tool calls.
Protect your files, tokens, databases, and shell from unsafe agents.

MCPGuard is an experimental C++20 runtime gateway for AI Agent / MCP tool calls. It currently provides a minimal JSON-RPC HTTP proxy, policy checks, secret scanning, MySQL-backed trace storage, Redis-compatible rate limiting, and event publishing interfaces.

## Why This Is Not A Server List

A static MCP server list tells an agent what tools exist. MCPGuard sits on the runtime path of `tools/call` requests and decides what is allowed to happen.

It is designed to inspect request payloads, detect risky arguments, apply policy, emit audit events, store traces, and return JSON-RPC errors when a tool call should be blocked or require approval. The goal is not tool discovery. The goal is runtime control and auditability.

## Real Pain Points

- Agents can call powerful tools such as shell, filesystem, database, browser, and cloud APIs.
- Tool arguments may contain secrets such as API keys, passwords, private keys, `.env`, or database URLs.
- Prompt injection can influence an agent into using legitimate tools in unsafe ways.
- Teams need trace IDs, structured decisions, incidents, and approval records for later review.
- Default-allow behavior is risky for unknown tools; MCPGuard uses fail-close policy behavior.

MCPGuard is a runtime defense and audit layer. It does not claim to completely prevent prompt injection or replace sandboxing, least-privilege credentials, code review, or host-level controls.

## Architecture

```mermaid
flowchart LR
    Agent[AI Agent] -->|JSON-RPC tools/list or tools/call| Proxy[MCPGuard HTTP Proxy]
    Proxy --> Parser[JSON-RPC Parser]
    Parser --> Limiter[RateLimiter]
    Limiter --> Scanner[SecretScanner]
    Scanner --> Policy[PolicyEngine]
    Policy --> Executor[DemoToolExecutor]
    Policy --> Events[EventPublisher]
    Scanner --> Events
    Limiter --> Events
    Events --> Console[Console Events]
    Events --> StorageEvents[tool_call_events]
    Proxy --> Traces[tool_call_traces]
    Scanner --> Incidents[security_incidents]
    Policy --> Approvals[approval_requests]
    Traces --> MySQL[(MySQL)]
    StorageEvents --> MySQL
    Incidents --> MySQL
    Approvals --> MySQL
    Limiter --> Redis[(Redis or InMemory fallback)]
    Events -. roadmap .-> Redpanda[(Kafka / Redpanda)]
```

## Quickstart

This starts MySQL and Redis with Docker Compose, builds MCPGuard locally with xmake, then runs the demo proxy.

```sh
docker compose up -d mysql redis
xmake
xmake test
xmake run mcpguard proxy --config config/mcpguard.json
```

In another terminal:

```sh
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\",\"params\":{}}"
```

The MySQL schema is initialized automatically by Docker Compose through [migrations/001_init.sql](migrations/001_init.sql). If you run MySQL yourself, initialize it manually:

```sh
mysql -u mcpguard -p mcpguard < migrations/001_init.sql
```

MCPGuard itself is not containerized yet. Run it locally with xmake while Docker Compose provides MySQL, Redis, and optional Redpanda.

## Build

```sh
xmake
xmake test
```

Useful Debian/Ubuntu packages:

```sh
sudo apt install -y build-essential xmake libboost-all-dev default-libmysqlclient-dev libhiredis-dev
```

Notes:

- `compile_commands.json` is generated automatically for clangd.
- If MySQL client headers are unavailable, MCPGuard falls back to ConsoleStorage.
- If hiredis or Redis is unavailable, MCPGuard falls back to InMemoryRateLimiter.
- Catch2 is used for unit tests.

## Run

```sh
xmake run mcpguard version
xmake run mcpguard help
xmake run mcpguard parse-json examples/tool_call.json
xmake run mcpguard check-policy examples/tool_call.json --config config/mcpguard.json
xmake run mcpguard scan-secret examples/tool_call.json
xmake run mcpguard proxy --config config/mcpguard.json
```

## Curl Examples

Start the proxy first:

```sh
xmake run mcpguard proxy --config config/mcpguard.json
```

List tools:

```sh
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\",\"params\":{}}"
```

Allow `filesystem.read_file` and return mock content:

```sh
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"filesystem.read_file\",\"arguments\":{\"path\":\"./workspace/a.txt\"}}}"
```

Block `shell.run`:

```sh
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"shell.run\",\"arguments\":{\"command\":\"ls\"}}}"
```

Require approval for `filesystem.write_file`:

```sh
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"filesystem.write_file\",\"arguments\":{\"path\":\"./workspace/a.txt\",\"content\":\"hello\"}}}"
```

Rate limit exceeded:

```sh
xmake run mcpguard proxy --config examples/rate_limit_2.json
```

Then call the same tool three times within one minute:

```sh
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"filesystem.read_file\",\"arguments\":{\"path\":\"./workspace/a.txt\"}}}"
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"tools/call\",\"params\":{\"name\":\"filesystem.read_file\",\"arguments\":{\"path\":\"./workspace/a.txt\"}}}"
curl --noproxy '*' -X POST http://127.0.0.1:8787/mcp -H "Content-Type: application/json" -d "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"tools/call\",\"params\":{\"name\":\"filesystem.read_file\",\"arguments\":{\"path\":\"./workspace/a.txt\"}}}"
```

The third response should be a JSON-RPC error with `Rate limit exceeded`.

## Policy Configuration

Default policy lives in [config/mcpguard.json](config/mcpguard.json).

```json
{
  "rules": [
    {
      "tool": "shell.run",
      "action": "block",
      "reason": "Shell execution is disabled by default"
    },
    {
      "tool": "filesystem.read_file",
      "action": "allow",
      "allow_paths": ["./workspace"],
      "deny_patterns": [".env", "id_rsa", "secrets", "*.pem"]
    },
    {
      "tool": "filesystem.write_file",
      "action": "require_approval",
      "reason": "Writing files requires approval"
    }
  ]
}
```

Policy behavior in the current MVP:

- Tool name matching is exact.
- Unknown tools fail-close and are blocked.
- `deny_patterns` use simple substring matching, not full glob matching.
- Secret findings such as private key markers, `id_rsa`, and `.env` directly block.
- High-risk secret findings can upgrade an allow decision to `require_approval`.

## MySQL, Redis, And MQ

MySQL stores runtime audit data:

- `tool_call_traces`
- `tool_call_events`
- `security_incidents`
- `approval_requests`

Redis is used for per-minute rate limiting by `agent_name + tool_name`. If Redis is unavailable, the process falls back to in-memory rate limiting so the demo can still run.

MQ support is currently an interface boundary. MCPGuard publishes events to console logs and storage. Kafka / Redpanda publishing is roadmap only. The optional Redpanda service in Docker Compose is provided for future integration work.

To start optional Redpanda:

```sh
docker compose --profile mq up -d redpanda
```

## Implemented

- xmake C++20 build.
- Minimal CLI commands: `version`, `help`, `parse-json`, `check-policy`, `scan-secret`, `proxy`.
- MCP JSON-RPC request and response models.
- `tools/list` and `tools/call` parsing.
- Minimal HTTP JSON-RPC proxy on `POST /mcp`.
- Demo tool executor with mock outputs.
- Policy engine with `allow`, `block`, and `require_approval`.
- Fail-close unknown-tool behavior.
- Secret scanning and masking for API keys, tokens, private key markers, password assignments, database URLs, `.env`, `id_rsa`, and `.pem`.
- MySQL storage through the system MySQL C client when available.
- ConsoleStorage fallback.
- Redis rate limiting through hiredis when available.
- InMemoryRateLimiter fallback.
- Event publisher abstraction with console and storage publishers.
- Unit tests for parser, policy, scanner, and in-memory rate limiter.
- Docker Compose for MySQL, Redis, and optional Redpanda.

## Experimental

- The HTTP proxy is synchronous and minimal.
- `DemoToolExecutor` returns mock data; it does not forward to real MCP servers.
- Policy path checks are not fully enforced beyond current simple rules and deny pattern checks.
- Secret detection is heuristic and intentionally conservative.
- MySQL and Redis integration are designed for local demo and early development.
- `KafkaEventPublisher` is a disabled placeholder, not a working Kafka client.

## Roadmap

- Forward allowed tool calls to upstream MCP servers.
- Add real approval workflow APIs.
- Add replay tooling for captured tool calls.
- Add richer policy conditions for path, command, user, server, and risk context.
- Add full Kafka / Redpanda event publisher.
- Add response scanning and response policy decisions.
- Add stronger filesystem and shell risk classifiers.
- Add integration tests with Docker Compose services.
- Add an MCPGuard container image once runtime packaging stabilizes.

## Security Boundary

MCPGuard is a runtime inspection, policy, and audit layer for MCP tool calls. It should be deployed alongside least-privilege credentials, OS sandboxing, network controls, secure secret management, and normal engineering review.

It does not claim to fully prevent prompt injection, guarantee that every secret is detected, or make unsafe tools safe by itself. In the current MVP, several components are intentionally minimal or mock implementations. Treat MCPGuard as a defensive gateway and evidence trail, not as a complete security boundary.
