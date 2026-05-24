# OmniForge — Project Instructions for Claude Code

## Project Overview
OmniForge is a native Windows AI software engineer (C++20 / Dear ImGui). It runs
entirely on an internal corporate network (air-gapped ready).

## Directory Layout
```
src/core/        Settings, JsonReActParser, RoleOrchestrator, AgentLoop
src/llm/         OllamaClient, Base64, ClipboardCapture, MultiModelOrchestrator
src/bridge/      ObsidianBridge  (Anthropic-API-compatible local server)
src/tools/       ITool, ToolRegistry, FileTools, SystemTools, ReverseTools, NetworkTools
src/gui/         App  (GLFW + Dear ImGui multi-panel)
tests/           Google Test suites
config/          settings.json, roles.json
wiki/            Obsidian knowledge base
_templates/      Templater templates
.obsidian/       Obsidian vault settings
```

## Build
```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
```
See `BUILD.md` for full instructions including offline/air-gapped builds.

## Design Palette (from WIKI.md)

| Element | Value | Usage |
|---------|-------|-------|
| Accent blue | `#0078d4` | Buttons, active tabs, ImGui accent colors |
| Code bg | `#1e1e1e` | Code View + Terminal panel child background |
| Code text | `#d4d4d4` | Code View + Terminal text |
| UI font | Segoe UI Variable → Segoe UI → Tahoma | `uiFont_` in App |
| CJK merge | Microsoft YaHei → Meiryo | Merged into `uiFont_` atlas |
| Code font | Cascadia Code → Cascadia Mono → Consolas | `codeFont_` in App |

The Obsidian vault CSS (`.obsidian/snippets/vault-colors.css`) mirrors this
palette for file explorer color coding and the Dataview dashboard.

## Key Conventions

### C++ Style
- C++20, MSVC `/utf-8 /MP /bigobj`
- Defined: `NOMINMAX _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES`
- `WIN32_LEAN_AND_MEAN` is intentionally **not** defined — it was removed to
  fix GDI+ / Gdiplus.h header conflicts. Do not re-add it.
- When including `<gdiplus.h>`, undef NOMINMAX first (see `ClipboardCapture.cpp`).
- No raw `new`/`delete` — use `std::unique_ptr`, `std::make_unique`
- Tools implement `ITool`; register via `ToolRegistry::add()`
- `omniforge_core` must have zero GUI dependencies (testable in isolation)

### ReAct Schema (strict)
```json
{"thought": "...", "action": "ToolName", "parameters": {...}}
```
All agent responses must be exactly this. `TaskComplete` ends the loop.

### Adding a New Tool
1. Subclass `ITool` in `src/tools/`
2. Register in `buildDefaultRegistry()` in `ToolRegistry.cpp`
3. Add a gtest case to `tests/test_tool_dispatcher.cpp`
4. Document in `wiki/index.md`

### Adding a New Specialist Model Domain
1. Add a `Domain::` constant in `MultiModelOrchestrator.h`
2. Add model fields to `Settings.h/.cpp`
3. Wire in `buildOrchestrator()` in `main.cpp`
4. Update `config/settings.json` and `config/roles.json`

### Obsidian Bridge Operations
| `omniforge_op` value | Domain routed to | Purpose |
|----------------------|-----------------|---------|
| `ingest`             | research        | Entity/concept extraction |
| `query`             | coordinator     | Full plan→delegate→synthesize |
| `lint`              | analysis        | Structural health check |
| `save`              | coordinator     | Note synthesis and formatting |

If `omniforge_op` is absent, keyword heuristics apply (see `ObsidianBridge::detectOperation`).

### Internal Network Configuration
All endpoints in `config/settings.json`. Never hardcode IPs in source.

### Thread Safety
- `AgentLoop::transcript_` is guarded by `logMtx_`; always use `snapshot()` from the GUI thread.
- `RoleOrchestrator::setActive()` is not mutex-protected — only call from the GUI thread.

## Testing
```bat
build\Release\omniforge_tests.exe --gtest_color=yes --gtest_filter=*
```
Mock tools via anonymous namespaces in test files; never touch real filesystem in unit tests.

## Security Notes
- `resolveInWorkspace()` rejects path-traversal (`..`) attempts — do not bypass.
- `Execute` / `ExecuteAdmin` accept arbitrary shell commands; only the agent loop
  (not the HTTP bridge) may call them, and only within `allowedTools` whitelist.
- The Obsidian bridge listens on `127.0.0.1` only; do not change to `0.0.0.0`
  without reviewing authentication requirements.
