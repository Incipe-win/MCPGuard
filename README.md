# MCPGuard

MCPGuard is a runtime security gateway for AI Agent / MCP tool calls. The long-term goal is to intercept, audit, block, and replay MCP `tools/call` requests so agents cannot silently overreach into files, execute dangerous commands, leak secrets, or consume poisoned tool output.

This repository is currently in the project skeleton phase. Complex gateway and policy logic is intentionally out of scope for this stage.

## Current Features

- xmake-based C++20 project.
- Minimal `mcpguard` CLI with:
  - `mcpguard version`
  - `mcpguard help`
- `Logger` wrapper around spdlog.
- `ConfigLoader` for reading `config/mcpguard.json`.
- JSON configuration using nlohmann_json.
- fmt available for formatted errors and future diagnostics.

## Build

```sh
xmake
```

## Run

```sh
xmake run mcpguard version
xmake run mcpguard help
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
  }
}
```

## Roadmap

- Add MCP JSON-RPC request models.
- Add gateway process and listener skeleton.
- Add policy engine interfaces for allow, deny, and audit decisions.
- Add command and filesystem risk classifiers.
- Add secret detection hooks for request and response payloads.
- Add audit log persistence.
- Add replay tooling for captured MCP tool calls.
- Add unit tests for config, CLI, and policy primitives.
