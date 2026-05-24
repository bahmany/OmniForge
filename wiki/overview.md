---
title: Executive Summary
created: 2026-05-24
type: overview
---

# OmniForge — Executive Summary

OmniForge is a native Windows AI software engineer built in C++20. It operates
fully on internal corporate networks without public internet dependencies.

## Core Design

| Concern | Decision |
|---------|----------|
| GUI thread | Main thread (GLFW + Dear ImGui) |
| Agent loop | Dedicated background `std::thread` |
| LLM backend | Internal Ollama server (arbitrary IP/DNS) |
| Tool dispatch | ReAct JSON loop → `ToolRegistry::dispatch` |
| Multi-model | `MultiModelOrchestrator` (coordinator + 4 specialists) |
| Obsidian API | Local HTTP server mimicking Anthropic `/v1/messages` |
| Elevation | `ShellExecuteEx(runas)` for privileged tools |

## Specialist Domains

| Domain | Default model | Primary use |
|--------|--------------|-------------|
| coordinator | qwen2.5-coder:14b | Plans, delegates, synthesizes |
| coding | qwen2.5-coder:7b | Source code generation and review |
| analysis | deepseek-r1:7b | Data analysis, RE, code inspection |
| research | llama3.2:3b | Documentation, entity extraction |
| reverse_engineering | qwen2.5-coder:7b | PE parsing, memory analysis |

## Pipelines (Obsidian Bridge)

- **Ingest** → research model extracts entities and relationships
- **Query** → full coordinator pipeline (plan → delegate → synthesize)
- **Lint** → analysis model detects orphans, dead links, stale claims
- **Save** → coordinator synthesizes and formats the note
