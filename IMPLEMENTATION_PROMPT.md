# OmniForge Implementation Prompt

Please read the `WIKI.md` file carefully and understand all its contents. Then, based on the documentation below, implement the OmniForge project:

## Main Tasks:

### 1. Multi-Model Orchestration Architecture
- Implement a coordinator model that delegates complex tasks to specialized sub-models
- Define specialized models for different domains:
  - Coding Model for software development
  - Analysis Model for data analysis and reverse engineering
  - Research Model for documentation and research
  - Reverse Engineering Model for binary analysis
- Design the task delegation system so the coordinator model:
  - Analyzes requests and breaks them into subtasks
  - Delegates each subtask to the appropriate specialized model
  - Collects and synthesizes results from all models
  - Validates quality and consistency of final output
  - Iterates and refines if needed

### 2. Relentless ReAct Loop
- Create a background worker thread for the ReAct loop
- This loop must continuously process JSON in the following format:
  ```json
  {
    "thought": "...",
    "action": "ToolName",
    "parameters": {...}
  }
  ```
- Feed tool output back to the LLM model until TaskComplete is received
- This process should be self-correcting and continuous

### 3. Ollama Client with Multimodal Support
- Build an async HTTP client using cpp-httplib
- Support images with Base64 encoding for:
  - Local image files (.png/.jpg)
  - Windows clipboard data (CF_DIB/CF_BITMAP)
- Place images in the `images` array in the Ollama JSON payload

### 4. Obsidian Integration Bridge
- Set up a lightweight HTTP server on a configurable port (default 8787)
- This server should mimic the Anthropic API specification
- Translate claude-obsidian plugin requests to the internal Ollama server
- Use the multi-model orchestration architecture to optimize knowledge operations:
  - Ingest operations use the research model for entity extraction
  - Query operations use the coordinator model to determine the appropriate model
  - Lint operations use the analysis model to detect issues
  - Save operations use the coordinator to synthesize notes

### 5. Execution Engine
- Standard execution with CreateProcess and stdout capture
- Admin execution with ShellExecuteEx and runas
- Implement both modes

### 6. Advanced Toolkit

#### System and Reverse Engineering Tools:
- `DumpStaticAssets`: PE file parser
- `DumpMemoryProcess`: MinidumpWriteDump (requires admin)
- `ListProcesses`: List processes with RAM/CPU state
- `KillProcess`: Terminate process
- `RecursiveDirectoryTree`: Recursive directory tree
- `SafeRead/Write`: Safe file read/write
- `FilePatching`: File patching

#### Corporate Network Automation Tools:
- `InternalWebInteract`: W3C WebDriver API client for automating internal dashboards
- `DownloadArtifact`: Download from internal repositories
- `GitCloneLocal`: Clone from internal GitLab/Gitea servers

### 7. Dynamic Role Orchestrator
- JSON-based system for managing agent roles
- Hot-swap capability for roles at runtime
- Each role includes:
  - system_prompt
  - model
  - temperature
  - tool_whitelist

### 8. Native GUI with Dear ImGui
- Multi-panel interface with dark theme:
  - Left panel: Chat with multimodal support (file, drag-drop, clipboard)
  - Center panel: Code view with syntax highlighting
  - Right panel: File explorer with directory tree
  - Bottom panel: Terminal with stdout/stderr capture
  - Modal: Role Studio for editing roles
  - Modal: Settings panel
- Full UTF-8 support for RTL languages (Persian, Arabic)

### 9. Settings Manager
- JSON-based configuration system
- Support for:
  - ollamaUrl
  - model
  - seleniumUrl
  - gitServer
  - defaultWorkspace
  - bridgePort

### 10. Test Suite (Google Test)
- gtest module for validating:
  - JsonReActParser
  - RoleOrchestrator
  - ToolDispatcher
  - WebDriver endpoints
  - Base64/clipboard utilities

### 11. Obsidian Knowledge Base Structure
- wiki/index.md: Master catalog
- wiki/log.md: Operation log
- wiki/hot.md: Recent context cache
- wiki/overview.md: Executive summary
- wiki/meta/dashboard.base: Bases dashboard
- wiki/meta/dashboard.md: Dataview dashboard
- _templates/: Templater templates
- .obsidian/snippets/vault-colors.css: File explorer color coding
- CLAUDE.md: Project instructions

## Multi-Model Operation Pipelines:

### Ingestion Pipeline:
1. Coordinator analyzes file type and content complexity
2. Delegates to specialized model (coding model for source files, research model for documentation, analysis model for data)
3. Specialized model extracts entities, concepts, and relationships
4. Coordinator synthesizes extracted data into wiki structure
5. Research model generates cross-references and updates graph

### Query Pipeline:
1. Coordinator parses query intent and complexity
2. Checks hot cache for immediate context
3. If insufficient, scans index using analysis model
4. Delegates deep research to research model
5. Synthesizes answer with proper citations from wiki pages

### Maintenance Pipeline:
1. Coordinator initiates wiki health check
2. Analysis model detects structural issues (orphans, dead links)
3. Research model identifies stale claims and missing references
4. Coordinator generates prioritized fix recommendations
5. Specialized models execute automated fixes where safe

## Build Requirements:

### CMakeLists.txt:
- Use FetchContent for dependencies:
  - nlohmann/json
  - cpp-httplib
  - glfw
  - imgui
  - googletest
- Link DbgHelp.lib
- Set C++20 standard
- MSVC support with /utf-8 /MP /bigobj options
- Define _USE_MATH_DEFINES to fix cmath conflicts

### app.manifest:
- requireAdministrator for system tools

### Directory Structure:
```
OmniForge/
├── CMakeLists.txt
├── app.manifest
├── config/
│   ├── settings.json
│   └── roles.json
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── AgentLoop.cpp
│   │   ├── AgentLoop.h
│   │   ├── JsonReActParser.cpp
│   │   ├── JsonReActParser.h
│   │   ├── RoleOrchestrator.cpp
│   │   ├── RoleOrchestrator.h
│   │   ├── Settings.cpp
│   │   └── Settings.h
│   ├── llm/
│   │   ├── OllamaClient.cpp
│   │   ├── OllamaClient.h
│   │   ├── Base64.cpp
│   │   └── Base64.h
│   ├── bridge/
│   │   ├── ObsidianBridge.cpp
│   │   └── ObsidianBridge.h
│   ├── gui/
│   │   ├── App.cpp
│   │   └── App.h
│   └── tools/
│       ├── ITool.h
│       ├── ToolRegistry.cpp
│       ├── ToolRegistry.h
│       ├── FileTools.cpp
│       ├── FileTools.h
│       ├── SystemTools.cpp
│       ├── SystemTools.h
│       ├── ReverseTools.cpp
│       ├── ReverseTools.h
│       └── NetworkTools.cpp
│       └── NetworkTools.h
└── tests/
    ├── test_json_parser.cpp
    ├── test_role_orchestrator.cpp
    ├── test_tool_dispatcher.cpp
    └── test_webdriver.cpp
```

## Build Instructions:

```bash
# Open Developer Command Prompt for VS 2022
"C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"

# Configure (download dependencies)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --config Release --parallel

# Run tests
ctest --test-dir build --build-config Release --output-on-failure

# Run
build\Release\OmniForge.exe
```

## Important Notes:

1. **Multilingual Support**: All interfaces and documentation must be UTF-8 and support RTL languages (Persian, Arabic)
2. **Internal Network**: All endpoints must support internal IP addresses
3. **Security**: Validate input before executing tools
4. **Performance**: Use async operations and thread pool
5. **Reliability**: Error handling and recovery in the ReAct loop

Please implement the project with complete care and ensure all tests pass.
