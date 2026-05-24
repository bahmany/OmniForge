#include "tools/ToolRegistry.h"
#include "tools/FileTools.h"
#include "tools/SystemTools.h"
#include "tools/ReverseTools.h"
#include "tools/NetworkTools.h"
#include <algorithm>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace omniforge {

void ToolRegistry::add(std::unique_ptr<ITool> tool) {
    if (tool) tools_[tool->name()] = std::move(tool);
}

bool ToolRegistry::has(const std::string& name) const {
    return tools_.find(name) != tools_.end();
}

static bool whitelisted(const std::string& name,
                        const std::vector<std::string>& wl) {
    if (wl.empty()) return true;
    if (std::find(wl.begin(), wl.end(), "*") != wl.end()) return true;
    return std::find(wl.begin(), wl.end(), name) != wl.end();
}

static void auditLog(const std::string& name, const nlohmann::json& params,
                     const ToolResult& result, const std::string& auditPath) {
    if (auditPath.empty()) return;
    try {
        std::ofstream f(auditPath, std::ios::app);
        if (!f) return;
        auto now = std::chrono::system_clock::now();
        auto t = std::chrono::system_clock::to_time_t(now);
        std::tm tm;
        localtime_s(&tm, &t);
        f << std::put_time(&tm, "%Y-%m-%d %H:%M:%S")
          << " | tool=" << name
          << " | ok=" << (result.ok ? "true" : "false")
          << " | params=" << params.dump()
          << "\n";
    } catch (...) {}
}

ToolResult ToolRegistry::dispatch(const std::string& name,
                                  const nlohmann::json& params,
                                  const std::vector<std::string>& whitelist) const {
    if (!whitelisted(name, whitelist))
        return ToolResult::failure("tool '" + name + "' not permitted for active role");
    auto it = tools_.find(name);
    if (it == tools_.end())
        return ToolResult::failure("unknown tool '" + name + "'");
    try {
        ToolResult r = it->second->execute(params);
        auditLog(name, params, r, auditPath_);
        return r;
    } catch (const std::exception& e) {
        ToolResult r = ToolResult::failure(std::string("tool threw: ") + e.what());
        auditLog(name, params, r, auditPath_);
        return r;
    }
}

std::string ToolRegistry::catalog() const {
    std::string s;
    for (const auto& [n, t] : tools_)
        s += "- " + n + ": " + t->description() + "\n";
    return s;
}

std::vector<std::string> ToolRegistry::names() const {
    std::vector<std::string> v;
    for (const auto& [n, t] : tools_) v.push_back(n);
    return v;
}

std::unique_ptr<ToolRegistry> buildDefaultRegistry(const std::string& workspace,
                                                   const std::string& seleniumUrl,
                                                   const std::string& gitServer) {
    auto reg = std::make_unique<ToolRegistry>();
    // File system
    reg->add(std::make_unique<ReadFileTool>(workspace));
    reg->add(std::make_unique<WriteFileTool>(workspace));
    reg->add(std::make_unique<PatchFileTool>(workspace));
    reg->add(std::make_unique<DirectoryTreeTool>(workspace));
    // System / RE
    reg->add(std::make_unique<ExecuteTool>(false));
    reg->add(std::make_unique<ExecuteTool>(true)); // ExecuteAdmin
    reg->add(std::make_unique<ListProcessesTool>());
    reg->add(std::make_unique<KillProcessTool>());
    reg->add(std::make_unique<DumpStaticAssetsTool>());
    reg->add(std::make_unique<DumpMemoryProcessTool>(workspace));
    // Network
    reg->add(std::make_unique<InternalWebInteractTool>(seleniumUrl));
    reg->add(std::make_unique<DownloadArtifactTool>(workspace));
    reg->add(std::make_unique<GitCloneLocalTool>(workspace, gitServer));
    // Control
    reg->add(std::make_unique<TaskCompleteTool>());
    return reg;
}

} // namespace omniforge
