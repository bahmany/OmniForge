# Building OmniForge.exe

## Prerequisites

| Tool | Minimum Version | Notes |
|------|----------------|-------|
| Visual Studio 2022 | 17.x | Desktop C++ workload required |
| CMake | 3.20+ | Add to PATH during install |
| Git | 2.x | Required by FetchContent and GitCloneLocal tool |
| OpenGL drivers | Any | Comes with any modern GPU driver |

> **Air-gapped / corporate network?** See the [Offline Build](#offline-build) section before running CMake.

---

## 1. Open a Developer Command Prompt

Launch **"Developer Command Prompt for VS 2022"** from the Start menu, or run:

```bat
"C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"
```

All commands below are run from the repo root (`D:\projects\OmniForge`).

---

## 2. Configure (Download Dependencies + Generate Build Files)

```bat
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

CMake will fetch via `FetchContent`:
- `nlohmann/json` v3.11.3
- `cpp-httplib` v0.15.3
- `GLFW` 3.4
- `Dear ImGui` v1.90.9
- `Google Test` v1.14.0

This step requires internet access the **first time only**. Subsequent builds are fully offline.

---

## 3. Compile

```bat
cmake --build build --config Release --parallel
```

The build produces two binaries inside `build\Release\`:

| Binary | Purpose |
|--------|---------|
| `OmniForge.exe` | Main GUI application (requires Admin via manifest) |
| `omniforge_tests.exe` | Google Test unit test runner |

---

## 4. Run the Tests

```bat
ctest --test-dir build --build-config Release --output-on-failure
```

Or run the test binary directly for verbose output:

```bat
build\Release\omniforge_tests.exe --gtest_color=yes
```

---

## 5. Launch the Application

```bat
build\Release\OmniForge.exe
```

Because `app.manifest` requests `requireAdministrator`, Windows will show a UAC
prompt on first launch. Accept it to enable `DumpMemoryProcess`, `KillProcess`,
and `ExecuteAdmin`.

On first run the app reads `config\settings.json` from the **current working
directory**, so launch from the repo root or copy the `config\` folder next to
the exe.

---

## Configuration Before First Run

Edit `config\settings.json` to point at your internal servers:

```json
{
  "ollamaUrl":        "http://192.168.x.x:11434",
  "model":            "qwen2.5-coder:7b",
  "seleniumUrl":      "http://192.168.x.x:4444",
  "gitServer":        "http://192.168.x.x",
  "defaultWorkspace": "D:/workspaces/omniforge",
  "bridgePort":       8787
}
```

Edit `config\roles.json` to define or hot-swap Agent Roles (system prompts,
model overrides, tool whitelists).

---

## Offline Build

For air-gapped networks, pre-mirror the five FetchContent sources on an internal
server, then set these variables **before** running cmake:

```bat
set FETCHCONTENT_SOURCE_DIR_JSON=D:\mirrors\json
set FETCHCONTENT_SOURCE_DIR_HTTPLIB=D:\mirrors\cpp-httplib
set FETCHCONTENT_SOURCE_DIR_GLFW=D:\mirrors\glfw
set FETCHCONTENT_SOURCE_DIR_IMGUI=D:\mirrors\imgui
set FETCHCONTENT_SOURCE_DIR_GOOGLETEST=D:\mirrors\googletest
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

Each path must be the root of the corresponding cloned repository.

---

## Obsidian Bridge (claude-obsidian plugin)

Once OmniForge is running it serves a local Anthropic-compatible API on port
`8787` (configurable via `bridgePort`). Point the **claude-obsidian** plugin at:

```
http://127.0.0.1:8787
```

All Claude API requests from Obsidian are transparently forwarded to your
internal Ollama server.

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| `cmake` not found | Add `C:\Program Files\CMake\bin` to PATH |
| FetchContent download fails | Use offline mirrors (see above) |
| Blank window / OpenGL error | Update GPU drivers; ensure OpenGL 3.2 core is supported |
| UAC prompt loops | Run the exe as Administrator explicitly |
| `LLM_ERROR: connection failed` | Verify `ollamaUrl` in `config\settings.json` and firewall rules |
| Selenium tool errors | Start ChromeDriver or a Selenium Grid node at `seleniumUrl` |
