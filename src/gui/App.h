#pragma once
#include "core/Settings.h"
#include "core/AgentLoop.h"
#include "core/RoleOrchestrator.h"
#include "llm/OllamaClient.h"
#include "tools/ToolRegistry.h"

#include <memory>
#include <string>
#include <vector>

struct GLFWwindow;
struct ImFont;

namespace omniforge {

class App {
public:
    App(Settings settings, OllamaClient* llm, ToolRegistry* tools,
        RoleOrchestrator* roles, AgentLoop* loop);
    ~App();

    int run();
    void onFileDrop(int count, const char** paths);

private:
    void renderFrame();
    void drawMenuBar();
    void drawChatPanel(float x, float y, float w, float h);
    void drawCodePanel(float x, float y, float w, float h);
    void drawFilePanel(float x, float y, float w, float h);
    void drawTerminalPanel(float x, float y, float w, float h);
    void drawRoleStudio();
    void drawSettings();
    void loadFileIntoEditor(const std::string& path);
    void scanWorkspace();
    void pasteClipboardImage();

    // Loads the full font atlas:
    //   uiFont_   — Segoe UI Variable / Segoe UI / fallback, merged with
    //               Microsoft YaHei for CJK + Arabic glyph ranges.
    //   codeFont_ — Cascadia Code / Cascadia Mono / Consolas, used in Code
    //               View and Terminal panels.
    void loadFonts();

    // Applies a Windows 11 Fluent-inspired dark color scheme (#0078d4 accent).
    static void applyWindowsTheme();

    Settings settings_;
    OllamaClient* llm_;
    ToolRegistry* tools_;
    RoleOrchestrator* roles_;
    AgentLoop* loop_;

    GLFWwindow* window_  = nullptr;
    ImFont*     uiFont_  = nullptr;  // Segoe UI Variable + CJK merge
    ImFont*     codeFont_= nullptr;  // Cascadia Code / Consolas

    char        chatInput_[4096] = {0};
    char        imagePath_[1024] = {0};
    std::string pendingClipboardB64_;
    std::string codeBuffer_;
    std::string codePath_;
    std::vector<std::string> fileList_;
    bool        showRoleStudio_ = false;
    bool        showSettings_   = false;

    char  rsName_[128]    = {0};
    char  rsModel_[128]   = {0};
    char  rsPrompt_[4096] = {0};
    float rsTemp_         = 0.2f;
};

} // namespace omniforge
