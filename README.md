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
- `Logger` wrapper around spdlog.
- `ConfigLoader` for reading `config/mcpguard.json`.
- MCP JSON-RPC request and response models.
- `tools/list` and `tools/call` request parsing.
- `ToolCall` model extraction from `tools/call` requests.
- Policy engine decisions: `allow`, `block`, and `require_approval`.
- Fail-close policy behavior for unknown tools.
- Secret scanner for API keys, tokens, private key markers, password assignments, database URLs, and sensitive filenames.
- Policy integration that blocks private key, `id_rsa`, and `.env` findings and upgrades high-risk findings to `require_approval`.
- JSON configuration using nlohmann_json.
- fmt available for formatted errors and future diagnostics.

## Build

```sh
xmake
```

Running `xmake` also keeps `compile_commands.json` updated for clangd-based editors such as VSCode.

## Run

```sh
xmake run mcpguard version
xmake run mcpguard help
xmake run mcpguard parse-json examples/tool_call.json
xmake run mcpguard check-policy examples/tool_call.json --config config/mcpguard.json
xmake run mcpguard scan-secret examples/tool_call.json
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

- Expand MCP JSON-RPC models with more protocol message types.
- Add gateway process and listener skeleton.
- Add richer policy conditions and audit decisions.
- Add command and filesystem risk classifiers.
- Expand secret scanning to request and response payloads.
- Add audit log persistence.
- Add replay tooling for captured MCP tool calls.
- Add unit tests for config, CLI, and policy primitives.
