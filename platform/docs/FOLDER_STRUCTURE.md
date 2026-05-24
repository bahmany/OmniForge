# Folder Structure

- `backend/app/api`: REST APIs (health, planning, SQL safety, MCP health, events)
- `backend/app/security`: SQL firewall and policy checks
- `backend/app/mcp`: MCP JSON-RPC server abstractions and registry
- `backend/app/agents`: orchestration workflow placeholders
- `backend/app/core`: event bus / realtime telemetry primitives
- `backend/app/db`: SQL schema for audit + approvals
- `frontend`: Next.js dashboard scaffold
- `infra/docker`: local compose stack
- `infra/ci`: pipeline definitions
- `obsidian/templates`: ADR templates and knowledge automation
