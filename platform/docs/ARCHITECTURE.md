# Production Architecture

- Local-first deployment with Ollama primary runtime.
- vLLM as high-throughput secondary runtime.
- LangGraph hierarchical orchestration (Supervisor/Planner/Coding/Validation/Security/DevOps/Docs/DB/MCP-Router/Observability).
- MCP servers: Oracle, PostgreSQL, Filesystem, Docker, Git, Obsidian, Shell, CI/CD, Kubernetes, Browser, Redis, Qdrant.
- SQL firewall blocks destructive operations by default.
- Human approval gates required for risky actions.
