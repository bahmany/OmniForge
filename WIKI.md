# OmniForge Wiki — Design Reference

<style>
  /* Windows DPI-aware font styling */
  body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", "Segoe UI Variable", "Microsoft YaHei", "PingFang SC", sans-serif;
    font-size: 16px;
    line-height: 1.6;
    -webkit-font-smoothing: antialiased;
    -moz-osx-font-smoothing: grayscale;
  }
  
  h1, h2, h3, h4, h5, h6 {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", "Segoe UI Variable", "Microsoft YaHei", "PingFang SC", sans-serif;
    font-weight: 600;
    letter-spacing: -0.02em;
  }
  
  h1 { font-size: 2.25rem; margin-top: 1.5em; margin-bottom: 0.75em; }
  h2 { font-size: 1.75rem; margin-top: 1.25em; margin-bottom: 0.6em; }
  h3 { font-size: 1.5rem; margin-top: 1em; margin-bottom: 0.5em; }
  h4 { font-size: 1.25rem; margin-top: 0.8em; margin-bottom: 0.4em; }
  
  code {
    font-family: "Cascadia Code", "Fira Code", "Consolas", "Monaco", monospace;
    font-size: 0.9em;
    background: #f5f5f5;
    padding: 0.2em 0.4em;
    border-radius: 3px;
  }
  
  pre {
    font-family: "Cascadia Code", "Fira Code", "Consolas", "Monaco", monospace;
    font-size: 0.9em;
    background: #1e1e1e;
    color: #d4d4d4;
    padding: 1em;
    border-radius: 6px;
    overflow-x: auto;
  }
  
  table {
    font-size: 0.95em;
    border-collapse: collapse;
    width: 100%;
  }
  
  th, td {
    padding: 0.75em;
    text-align: left;
    border-bottom: 1px solid #e0e0e0;
  }
  
  blockquote {
    font-size: 1em;
    border-left: 4px solid #0078d4;
    padding-left: 1em;
    margin: 1em 0;
    color: #606060;
  }
</style>

This document describes the Obsidian knowledge base architecture and the
multi-model operation pipelines used by the Obsidian Bridge.

---

## Knowledge Base Structure

```
wiki/
├── index.md          Master catalog (auto-updated by Ingest pipeline)
├── overview.md       Executive summary and architecture decisions
├── log.md            Append-only operation log
├── hot.md            Recent context cache (last 10 ops, overwritten)
└── meta/
    ├── dashboard.md  Dataview dashboard
    └── dashboard.base Bases plugin configuration
_templates/
├── note.md                  Generic note template (Templater)
└── operation-log-entry.md   Log entry template
.obsidian/
└── snippets/
    └── vault-colors.css     File explorer color coding
```

---

## Obsidian Bridge — Operation Pipelines

The bridge accepts standard Anthropic `/v1/messages` requests and routes them
to the internal Ollama server via `MultiModelOrchestrator`. The operation type
is detected from the `omniforge_op` field (if present) or keyword heuristics.

### Ingest Pipeline
**Trigger:** `omniforge_op: ingest` or keywords: "ingest", "import", "index this"
**Routed to:** `Domain::Research`

1. Research model receives the raw document.
2. Extracts entities, concepts, and relationships.
3. Returns structured markdown for insertion into `wiki/`.
4. Log entry appended to `wiki/log.md`.
5. `wiki/hot.md` updated with summary.

### Query Pipeline
**Trigger:** Default (no matching keyword)
**Routed to:** Full coordinator pipeline

1. Coordinator parses query intent and complexity.
2. Checks `wiki/hot.md` for immediate context.
3. If insufficient: delegates to `Domain::Research` for deep lookup.
4. May delegate code sub-questions to `Domain::Coding`.
5. Coordinator synthesizes answer with citations.

### Lint Pipeline
**Trigger:** `omniforge_op: lint` or keywords: "lint", "check links", "orphan"
**Routed to:** `Domain::Analysis`

1. Analysis model reads `wiki/index.md` and all linked pages.
2. Detects orphaned notes and dead internal links.
3. Reports stale pages (no `updated` field and `created` > 90 days).
4. Returns prioritized fix list.

### Save Pipeline
**Trigger:** `omniforge_op: save` or keywords: "save note", "write note", "create note"
**Routed to:** `Domain::Coordinator`

1. Coordinator synthesizes input into a well-structured note.
2. Applies `_templates/note.md` Templater format.
3. Fills frontmatter (`title`, `created`, `type`, `tags`).
4. Returns formatted note content for Obsidian to save.

---

## Multi-Model Orchestration

### Domain Map

| Domain | Default model | Responsibility |
|--------|--------------|----------------|
| `coordinator` | qwen2.5-coder:14b | Planning, synthesis, meta-reasoning |
| `coding` | qwen2.5-coder:7b | Code generation and review |
| `analysis` | deepseek-r1:7b | Data analysis, RE, structural review |
| `research` | llama3.2:3b | Documentation and entity extraction |
| `reverse_engineering` | qwen2.5-coder:7b | PE parsing, memory analysis |

### Coordination Protocol

```
User task
    │
    ▼  POST /api/chat  (coordinator)
Coordinator: Plan → JSON subtask list
    │
    ├─► Domain A model → result_A
    ├─► Domain B model → result_B
    │
    ▼  POST /api/chat  (coordinator)
Coordinator: Synthesize → final answer
```

Single-domain requests skip the planning step and dispatch directly.

---

## ReAct Schema

```json
{
  "thought": "reasoning about the current state",
  "action":  "ToolName",
  "parameters": { "key": "value" }
}
```

Observation format fed back each iteration:
```
Observation:
[OK] <tool output>
Continue. Reply with one JSON object only.
```

Loop terminates on `"action": "TaskComplete"` or after `maxIterations`.

---

## Adding a New Wiki Section

1. Create `wiki/<section>.md` with standard frontmatter.
2. Link it in `wiki/index.md`.
3. Run the Lint pipeline to verify no orphans.
