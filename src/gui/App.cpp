#include "gui/App.h"
#include "tools/FileTools.h"
#include "llm/ClipboardCapture.h"

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstring>

namespace fs = std::filesystem;

namespace omniforge {

// ---------------------------------------------------------------------------
// GLFW callbacks
// ---------------------------------------------------------------------------
static void glfwErrorCb(int e, const char* desc) {
    fprintf(stderr, "GLFW error %d: %s\n", e, desc);
}

static void dropCallback(GLFWwindow* win, int count, const char** paths) {
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(win));
    if (app) app->onFileDrop(count, paths);
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
// Returns the first path that exists from a null-terminated list.
static const char* firstExisting(const char* const* paths) {
    for (; *paths; ++paths)
        if (fs::exists(*paths)) return *paths;
    return nullptr;
}

// ---------------------------------------------------------------------------
// Windows 11 Fluent dark theme  (#0078d4 accent, VS Code dark background)
// ---------------------------------------------------------------------------
void App::applyWindowsTheme() {
    ImGui::StyleColorsDark();
    ImVec4* c = ImGui::GetStyle().Colors;

    // Accent: Windows blue #0078d4
    const ImVec4 accent       = {0.00f, 0.47f, 0.83f, 1.00f};
    const ImVec4 accentHover  = {0.09f, 0.56f, 1.00f, 1.00f};
    const ImVec4 accentActive = {0.06f, 0.43f, 0.74f, 1.00f};

    // Backgrounds — #1c1c1c hierarchy
    c[ImGuiCol_WindowBg]          = {0.11f, 0.11f, 0.12f, 1.00f};
    c[ImGuiCol_ChildBg]           = {0.08f, 0.08f, 0.09f, 1.00f};
    c[ImGuiCol_PopupBg]           = {0.14f, 0.14f, 0.15f, 1.00f};
    c[ImGuiCol_FrameBg]           = {0.17f, 0.17f, 0.18f, 1.00f};
    c[ImGuiCol_FrameBgHovered]    = {0.22f, 0.22f, 0.23f, 1.00f};
    c[ImGuiCol_FrameBgActive]     = {0.26f, 0.26f, 0.27f, 1.00f};

    // Title bars
    c[ImGuiCol_TitleBg]           = {0.14f, 0.14f, 0.15f, 1.00f};
    c[ImGuiCol_TitleBgActive]     = {0.17f, 0.17f, 0.18f, 1.00f};
    c[ImGuiCol_TitleBgCollapsed]  = {0.11f, 0.11f, 0.12f, 0.75f};

    // Menu bar
    c[ImGuiCol_MenuBarBg]         = {0.14f, 0.14f, 0.15f, 1.00f};

    // Scrollbars
    c[ImGuiCol_ScrollbarBg]       = {0.10f, 0.10f, 0.11f, 1.00f};
    c[ImGuiCol_ScrollbarGrab]     = {0.30f, 0.30f, 0.32f, 1.00f};
    c[ImGuiCol_ScrollbarGrabHovered] = {0.40f, 0.40f, 0.42f, 1.00f};
    c[ImGuiCol_ScrollbarGrabActive]  = accent;

    // Accent buttons and interactive elements
    c[ImGuiCol_Button]            = accent;
    c[ImGuiCol_ButtonHovered]     = accentHover;
    c[ImGuiCol_ButtonActive]      = accentActive;
    c[ImGuiCol_CheckMark]         = accentHover;
    c[ImGuiCol_SliderGrab]        = accent;
    c[ImGuiCol_SliderGrabActive]  = accentHover;

    // Headers (selected items in lists/trees)
    c[ImGuiCol_Header]            = {0.00f, 0.47f, 0.83f, 0.45f};
    c[ImGuiCol_HeaderHovered]     = {0.00f, 0.47f, 0.83f, 0.65f};
    c[ImGuiCol_HeaderActive]      = accent;

    // Separators and borders
    c[ImGuiCol_Separator]         = {0.28f, 0.28f, 0.30f, 1.00f};
    c[ImGuiCol_SeparatorHovered]  = accentHover;
    c[ImGuiCol_SeparatorActive]   = accent;
    c[ImGuiCol_Border]            = {0.22f, 0.22f, 0.24f, 1.00f};

    // Tabs
    c[ImGuiCol_Tab]               = {0.17f, 0.17f, 0.18f, 1.00f};
    c[ImGuiCol_TabHovered]        = {0.00f, 0.47f, 0.83f, 0.60f};
    c[ImGuiCol_TabActive]         = accent;
    c[ImGuiCol_TabUnfocused]      = {0.14f, 0.14f, 0.15f, 1.00f};
    c[ImGuiCol_TabUnfocusedActive]= {0.22f, 0.22f, 0.24f, 1.00f};

    // Text
    c[ImGuiCol_Text]              = {0.91f, 0.91f, 0.91f, 1.00f};
    c[ImGuiCol_TextDisabled]      = {0.50f, 0.50f, 0.52f, 1.00f};
    c[ImGuiCol_TextSelectedBg]    = {0.00f, 0.47f, 0.83f, 0.35f};

    // Style tweaks: tighter rounding like Fluent
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = 6.0f;
    s.ChildRounding     = 4.0f;
    s.FrameRounding     = 4.0f;
    s.PopupRounding     = 4.0f;
    s.ScrollbarRounding = 4.0f;
    s.GrabRounding      = 4.0f;
    s.TabRounding       = 4.0f;
    s.WindowPadding     = {10.0f, 8.0f};
    s.FramePadding      = {6.0f, 4.0f};
    s.ItemSpacing       = {8.0f, 5.0f};
    s.ScrollbarSize     = 12.0f;
}

// ---------------------------------------------------------------------------
// Font loading
// ---------------------------------------------------------------------------
void App::loadFonts() {
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();

    // --- UI font: Segoe UI Variable (Win11) → Segoe UI (Win10) → fallback ---
    const char* uiCandidates[] = {
        "C:/Windows/Fonts/SegUIVar.ttf",   // Segoe UI Variable (Windows 11)
        "C:/Windows/Fonts/segoeui.ttf",    // Segoe UI (Windows 10)
        "C:/Windows/Fonts/tahoma.ttf",     // Tahoma (legacy fallback)
        nullptr
    };

    // Glyph ranges: Latin Extended + Arabic + Hebrew + RTL presentation forms
    static const ImWchar kUIRanges[] = {
        0x0020, 0x024F,  // Latin + Latin Extended
        0x0400, 0x04FF,  // Cyrillic
        0x0590, 0x05FF,  // Hebrew
        0x0600, 0x06FF,  // Arabic / Persian / Urdu
        0xFB50, 0xFDFF,  // Arabic Presentation Forms-A
        0xFE70, 0xFEFF,  // Arabic Presentation Forms-B
        0,
    };

    const char* uiPath = firstExisting(uiCandidates);
    if (uiPath) {
        ImFontConfig cfg;
        cfg.OversampleH = 2; cfg.OversampleV = 2;
        uiFont_ = io.Fonts->AddFontFromFileTTF(uiPath, 16.0f, &cfg, kUIRanges);
    } else {
        uiFont_ = io.Fonts->AddFontDefault();
    }

    // Merge Microsoft YaHei for CJK glyphs (if present).
    const char* cjkCandidates[] = {
        "C:/Windows/Fonts/msyh.ttc",   // Microsoft YaHei (Simplified Chinese)
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/meiryo.ttc", // Meiryo (Japanese fallback)
        nullptr
    };
    static const ImWchar kCJKRanges[] = {
        0x2000, 0x206F,  // General Punctuation
        0x3000, 0x30FF,  // CJK Symbols, Hiragana, Katakana
        0x31F0, 0x31FF,  // Katakana Phonetic
        0xFF00, 0xFFEF,  // Halfwidth/Fullwidth
        0x4E00, 0x9FAF,  // CJK Unified Ideographs
        0,
    };
    const char* cjkPath = firstExisting(cjkCandidates);
    if (cjkPath && uiFont_) {
        ImFontConfig mergeCfg;
        mergeCfg.MergeMode  = true;
        mergeCfg.OversampleH = 1; mergeCfg.OversampleV = 1;
        io.Fonts->AddFontFromFileTTF(cjkPath, 16.0f, &mergeCfg, kCJKRanges);
    }

    // --- Code font: Cascadia Code → Cascadia Mono → Consolas → Courier New ---
    const char* codeCandidates[] = {
        "C:/Windows/Fonts/CascadiaCode.ttf",
        "C:/Windows/Fonts/CascadiaMono.ttf",
        "C:/Windows/Fonts/CascadiaCodePL.ttf",
        "C:/Windows/Fonts/consola.ttf",    // Consolas
        "C:/Windows/Fonts/cour.ttf",       // Courier New
        nullptr
    };
    static const ImWchar kMonoRanges[] = { 0x0020, 0x00FF, 0 };
    const char* codePath = firstExisting(codeCandidates);
    if (codePath) {
        ImFontConfig cfg;
        cfg.OversampleH = 2; cfg.OversampleV = 2;
        codeFont_ = io.Fonts->AddFontFromFileTTF(codePath, 14.0f, &cfg, kMonoRanges);
    } else {
        codeFont_ = uiFont_; // last resort: same font
    }

    io.Fonts->Build();
}

// ---------------------------------------------------------------------------
// App lifecycle
// ---------------------------------------------------------------------------
App::App(Settings settings, OllamaClient* llm, ToolRegistry* tools,
         RoleOrchestrator* roles, AgentLoop* loop)
    : settings_(std::move(settings)), llm_(llm), tools_(tools),
      roles_(roles), loop_(loop) {}

App::~App() {
    if (window_) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window_);
        glfwTerminate();
    }
}

void App::onFileDrop(int count, const char** paths) {
    if (count < 1) return;
    std::string p = paths[0];
    auto ext = fs::path(p).extension().string();
    for (auto& ch : ext) ch = (char)tolower((unsigned char)ch);
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp")
        strncpy(imagePath_, p.c_str(), sizeof(imagePath_) - 1);
    else
        loadFileIntoEditor(p);
}

void App::pasteClipboardImage() {
    std::string b64 = captureClipboardImageBase64();
    if (b64.empty()) return;
    pendingClipboardB64_ = std::move(b64);
    strncpy(imagePath_, "[clipboard]", sizeof(imagePath_) - 1);
}

void App::scanWorkspace() {
    fileList_.clear();
    std::error_code ec;
    if (!fs::exists(settings_.defaultWorkspace, ec)) return;
    for (auto it = fs::recursive_directory_iterator(
             settings_.defaultWorkspace,
             fs::directory_options::skip_permission_denied, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        if (it->is_regular_file(ec)) {
            fileList_.push_back(it->path().string());
            if (fileList_.size() > 2000) break;
        }
    }
}

void App::loadFileIntoEditor(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return;
    std::stringstream ss; ss << f.rdbuf();
    codeBuffer_ = ss.str();
    codePath_ = path;
}

int App::run() {
    glfwSetErrorCallback(glfwErrorCb);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window_ = glfwCreateWindow(1600, 900, "OmniForge", nullptr, nullptr);
    if (!window_) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(window_, this);
    glfwSetDropCallback(window_, dropCallback);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Load fonts first, then apply theme (theme reads font metrics).
    loadFonts();
    applyWindowsTheme();

    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 150");
    ImGui_ImplOpenGL3_CreateFontsTexture();

    scanWorkspace();

    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        renderFrame();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window_, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.07f, 0.07f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window_);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Frame layout
// ---------------------------------------------------------------------------
void App::renderFrame() {
    drawMenuBar();
    ImGuiViewport* vp = ImGui::GetMainViewport();
    float top = ImGui::GetFrameHeight();
    float W   = vp->WorkSize.x, H = vp->WorkSize.y - top;
    float x0  = vp->WorkPos.x,  y0 = vp->WorkPos.y + top;

    const float chatW   = W * 0.27f;
    const float fileW   = W * 0.19f;
    const float centerW = W - chatW - fileW;
    const float termH   = H * 0.27f;
    const float upperH  = H - termH;

    drawChatPanel    (x0,                   y0,          chatW,   H);
    drawCodePanel    (x0 + chatW,           y0,          centerW, upperH);
    drawTerminalPanel(x0 + chatW,           y0 + upperH, centerW, termH);
    drawFilePanel    (x0 + chatW + centerW, y0,          fileW,   H);

    if (showRoleStudio_) drawRoleStudio();
    if (showSettings_)   drawSettings();
}

void App::drawMenuBar() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("OmniForge")) {
            if (ImGui::MenuItem("Role Studio"))      showRoleStudio_ = true;
            if (ImGui::MenuItem("Settings"))         showSettings_   = true;
            if (ImGui::MenuItem("Rescan Workspace")) scanWorkspace();
            if (ImGui::MenuItem("Clear Transcript")) loop_->clear();
            ImGui::EndMenu();
        }
        ImGui::Separator();
        ImGui::TextDisabled("Role:");
        ImGui::SameLine(0, 4);
        ImGui::Text("%s", roles_->activeName().c_str());
        ImGui::Separator();
        // Windows accent blue when working
        ImGui::TextColored(loop_->busy()
                               ? ImVec4(0.00f, 0.47f, 0.83f, 1.00f)
                               : ImVec4(0.25f, 0.80f, 0.35f, 1.00f),
                           loop_->busy() ? "\xE2\x8F\xB3 WORKING" : "\xE2\x97\x8F IDLE");
        ImGui::EndMainMenuBar();
    }
}

// ---------------------------------------------------------------------------
// Entry-kind display helpers
// ---------------------------------------------------------------------------
static ImVec4 colorFor(EntryKind k) {
    switch (k) {
        case EntryKind::User:        return {0.45f, 0.75f, 1.00f, 1};   // sky blue
        case EntryKind::Assistant:   return {0.55f, 0.90f, 0.60f, 1};   // soft green
        case EntryKind::Thought:     return {0.75f, 0.75f, 0.78f, 1};   // silver
        case EntryKind::Action:      return {0.00f, 0.47f, 0.83f, 1};   // #0078d4
        case EntryKind::Observation: return {0.65f, 0.65f, 0.90f, 1};   // periwinkle
        case EntryKind::Error:       return {0.95f, 0.35f, 0.35f, 1};   // red
        default:                     return {0.55f, 0.55f, 0.58f, 1};
    }
}

static const char* labelFor(EntryKind k) {
    switch (k) {
        case EntryKind::User:        return "USER";
        case EntryKind::Assistant:   return "AGENT";
        case EntryKind::Thought:     return "THINK";
        case EntryKind::Action:      return "ACTION";
        case EntryKind::Observation: return "OBS";
        case EntryKind::Error:       return "ERROR";
        default:                     return "SYS";
    }
}

// ---------------------------------------------------------------------------
// Panels
// ---------------------------------------------------------------------------
void App::drawChatPanel(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos({x, y});
    ImGui::SetNextWindowSize({w, h});
    ImGui::Begin("Chat", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse);

    const float inputH = 148.0f;
    ImGui::BeginChild("transcript", {0, h - inputH - 72}, true);
    for (const auto& e : loop_->snapshot()) {
        ImGui::PushStyleColor(ImGuiCol_Text, colorFor(e.kind));
        ImGui::TextWrapped("[%s] %s", labelFor(e.kind), e.text.c_str());
        ImGui::PopStyleColor();
        ImGui::Separator();
    }
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 40)
        ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();

    // Image attachment row
    ImGui::SetNextItemWidth(-124.0f);
    ImGui::InputText("##imgpath", imagePath_, sizeof(imagePath_));
    ImGui::SameLine();
    if (ImGui::Button("Paste Img")) pasteClipboardImage();
    if (!pendingClipboardB64_.empty())
        ImGui::TextColored({0.25f, 0.80f, 0.35f, 1.f}, "[clipboard image ready]");

    ImGui::InputTextMultiline("##task", chatInput_, sizeof(chatInput_),
                              {-1, inputH - 42});

    bool send = ImGui::Button("Send", {80, 0});
    ImGui::SameLine();
    if (ImGui::Button("Cancel", {80, 0})) loop_->requestCancel();
    ImGui::SameLine();
    ImGui::TextDisabled("(drop file onto window)");

    if (send && chatInput_[0]) {
        std::vector<std::string> imgs;
        if (!pendingClipboardB64_.empty()) {
            imgs.push_back("data:image/png;base64," + pendingClipboardB64_);
            pendingClipboardB64_.clear();
        } else if (imagePath_[0]) {
            imgs.emplace_back(imagePath_);
        }
        loop_->submit(chatInput_, imgs);
        chatInput_[0] = '\0';
        imagePath_[0] = '\0';
    }
    ImGui::End();
}

void App::drawCodePanel(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos({x, y});
    ImGui::SetNextWindowSize({w, h});
    ImGui::Begin("Code View", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse);

    ImGui::TextDisabled("%s", codePath_.empty() ? "(no file selected)" : codePath_.c_str());
    ImGui::Separator();

    // VS Code dark background: #1e1e1e bg, #d4d4d4 text
    ImGui::PushStyleColor(ImGuiCol_ChildBg,  ImVec4(0.118f, 0.118f, 0.118f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text,     ImVec4(0.831f, 0.831f, 0.831f, 1.0f));
    ImGui::BeginChild("codescroll", {0, 0}, false,
                      ImGuiWindowFlags_HorizontalScrollbar);
    if (codeFont_) ImGui::PushFont(codeFont_);
    ImGui::TextUnformatted(codeBuffer_.c_str());
    if (codeFont_) ImGui::PopFont();
    ImGui::EndChild();
    ImGui::PopStyleColor(2);

    ImGui::End();
}

void App::drawFilePanel(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos({x, y});
    ImGui::SetNextWindowSize({w, h});
    ImGui::Begin("File Explorer", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse);
    ImGui::TextDisabled("%s", settings_.defaultWorkspace.c_str());
    ImGui::Separator();
    for (const auto& f : fileList_) {
        auto path = fs::path(f);
        std::string leaf = path.filename().string();
        auto ext = path.extension().string();
        for (auto& ch : ext) ch = (char)tolower((unsigned char)ch);

        // File-type color hints — mirror vault-colors.css palette
        ImVec4 col = {0.75f, 0.75f, 0.75f, 1.f};
        if (ext == ".cpp" || ext == ".h" || ext == ".c")
            col = {0.49f, 0.81f, 1.00f, 1.f};   // #7ecfff
        else if (ext == ".json")
            col = {1.00f, 0.70f, 0.28f, 1.f};   // #ffb347
        else if (ext == ".md")
            col = {0.53f, 0.91f, 0.53f, 1.f};   // #88e888

        ImGui::PushStyleColor(ImGuiCol_Text, col);
        if (ImGui::Selectable(leaf.c_str(), codePath_ == f))
            loadFileIntoEditor(f);
        ImGui::PopStyleColor();
    }
    ImGui::End();
}

void App::drawTerminalPanel(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos({x, y});
    ImGui::SetNextWindowSize({w, h});
    ImGui::Begin("Terminal / Trace", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse);

    // VS Code dark background for terminal too
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
    ImGui::BeginChild("term", {0, 0}, false);
    if (codeFont_) ImGui::PushFont(codeFont_);
    for (const auto& e : loop_->snapshot()) {
        if (e.kind == EntryKind::Action || e.kind == EntryKind::Observation ||
            e.kind == EntryKind::Error  || e.kind == EntryKind::System) {
            ImGui::PushStyleColor(ImGuiCol_Text, colorFor(e.kind));
            ImGui::TextWrapped("%s | %s", labelFor(e.kind), e.text.c_str());
            ImGui::PopStyleColor();
        }
    }
    if (codeFont_) ImGui::PopFont();
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 40)
        ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::End();
}

void App::drawRoleStudio() {
    ImGui::SetNextWindowSize({660, 500}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Role Studio", &showRoleStudio_);
    ImGui::TextUnformatted("Hot-swap active role:");
    ImGui::Spacing();
    for (const auto& r : roles_->roles()) {
        bool active = (r.name == roles_->activeName());
        if (active)
            ImGui::PushStyleColor(ImGuiCol_Text,
                                  ImVec4(0.00f, 0.47f, 0.83f, 1.00f));
        if (ImGui::RadioButton(r.name.c_str(), active))
            roles_->setActive(r.name);
        if (active) ImGui::PopStyleColor();
    }
    ImGui::Separator();
    if (const Role* r = roles_->active()) {
        ImGui::Text("Model: %s", r->model.c_str());
        ImGui::Text("Temperature: %.2f", r->temperature);
        ImGui::Spacing();
        ImGui::TextWrapped("System Prompt:\n%s", r->systemPrompt.c_str());
        ImGui::Separator();
        ImGui::TextUnformatted("Allowed tools:");
        for (const auto& t : r->allowedTools) ImGui::BulletText("%s", t.c_str());
    }
    ImGui::End();
}

void App::drawSettings() {
    ImGui::SetNextWindowSize({640, 540}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Settings", &showSettings_);

    static char ollama[256], selenium[256], git[256], ws[512], model[128];
    static char coordModel[128], codingModel[128], analysisModel[128],
                researchModel[128], reModel[128];
    static bool init = false;
    if (!init) {
        strncpy(ollama,        settings_.ollamaUrl.c_str(),       sizeof(ollama)-1);
        strncpy(selenium,      settings_.seleniumUrl.c_str(),     sizeof(selenium)-1);
        strncpy(git,           settings_.gitServer.c_str(),        sizeof(git)-1);
        strncpy(ws,            settings_.defaultWorkspace.c_str(), sizeof(ws)-1);
        strncpy(model,         settings_.model.c_str(),            sizeof(model)-1);
        strncpy(coordModel,    settings_.coordinatorModel.c_str(), sizeof(coordModel)-1);
        strncpy(codingModel,   settings_.codingModel.c_str(),      sizeof(codingModel)-1);
        strncpy(analysisModel, settings_.analysisModel.c_str(),    sizeof(analysisModel)-1);
        strncpy(researchModel, settings_.researchModel.c_str(),    sizeof(researchModel)-1);
        strncpy(reModel,       settings_.reverseEngModel.c_str(),  sizeof(reModel)-1);
        init = true;
    }

    if (ImGui::CollapsingHeader("Core", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::InputText("Ollama URL",    ollama,   sizeof(ollama));
        ImGui::InputText("Default Model", model,    sizeof(model));
        ImGui::InputText("Selenium URL",  selenium, sizeof(selenium));
        ImGui::InputText("Git Server",    git,       sizeof(git));
        ImGui::InputText("Workspace",     ws,        sizeof(ws));
    }
    if (ImGui::CollapsingHeader("Multi-Model Orchestration")) {
        ImGui::TextDisabled("Leave blank to share the Ollama URL above.");
        ImGui::InputText("Coordinator",  coordModel,    sizeof(coordModel));
        ImGui::InputText("Coding",       codingModel,   sizeof(codingModel));
        ImGui::InputText("Analysis",     analysisModel, sizeof(analysisModel));
        ImGui::InputText("Research",     researchModel, sizeof(researchModel));
        ImGui::InputText("Reverse Eng.", reModel,       sizeof(reModel));
    }

    ImGui::Spacing();
    if (ImGui::Button("Apply & Save", {140, 0})) {
        settings_.ollamaUrl        = ollama;
        settings_.seleniumUrl      = selenium;
        settings_.gitServer        = git;
        settings_.defaultWorkspace = ws;
        settings_.model            = model;
        settings_.coordinatorModel = coordModel;
        settings_.codingModel      = codingModel;
        settings_.analysisModel    = analysisModel;
        settings_.researchModel    = researchModel;
        settings_.reverseEngModel  = reModel;
        settings_.save("config/settings.json");
        scanWorkspace();
        init = false;
    }
    ImGui::End();
}

} // namespace omniforge
