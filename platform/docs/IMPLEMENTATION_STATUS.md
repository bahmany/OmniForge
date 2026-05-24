# Implementation Status (Completed vs Next)

## Completed in current codebase
- Local-first FastAPI backend scaffold with planning, SQL validation, MCP invoke, approvals, audit, events, websocket.
- Shared runtime state for event bus, audit store, approvals, residency manager, MCP registry.
- SQL firewall with risk scoring/classification.
- MCP registry with required 12 server names and health handlers.
- Agent workflow + graph cycle stubs for Supervisor/Planner/Coding/Validation.
- Unit tests for firewall, approvals, MCP registry, event bus, audit store, and graph cycle.

## Next implementation targets
- Persist audit/approvals to Postgres (replace in-memory stores).
- Real SSE/stdio MCP transports per server process.
- LangGraph StateGraph integration with checkpoints/retries.
- Frontend realtime wiring to websocket and approvals actions.
