#include "tools/FileTools.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace omniforge {

std::string resolveInWorkspace(const std::string& workspace,
                               const std::string& rel, bool* ok) {
    std::error_code ec;
    fs::path base = fs::weakly_canonical(fs::path(workspace), ec);
    if (ec) base = fs::path(workspace);
    fs::path target = fs::path(rel);
    if (target.is_relative()) target = base / target;
    fs::path canon = fs::weakly_canonical(target, ec);
    if (ec) canon = target;

    // containment check
    auto b = base.lexically_normal().string();
    auto c = canon.lexically_normal().string();
    if (ok) *ok = (c.rfind(b, 0) == 0);
    return canon.string();
}

ToolResult ReadFileTool::execute(const nlohmann::json& p) {
    if (!p.contains("path")) return ToolResult::failure("missing 'path'");
    bool ok = false;
    std::string path = resolveInWorkspace(ws_, p["path"].get<std::string>(), &ok);
    if (!ok) return ToolResult::failure("path escapes workspace");
    std::ifstream f(path, std::ios::binary);
    if (!f) return ToolResult::failure("cannot open: " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ToolResult::success(ss.str());
}

ToolResult WriteFileTool::execute(const nlohmann::json& p) {
    if (!p.contains("path") || !p.contains("content"))
        return ToolResult::failure("missing 'path' or 'content'");
    bool ok = false;
    std::string path = resolveInWorkspace(ws_, p["path"].get<std::string>(), &ok);
    if (!ok) return ToolResult::failure("path escapes workspace");
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return ToolResult::failure("cannot write: " + path);
    f << p["content"].get<std::string>();
    return ToolResult::success("wrote " + path);
}

ToolResult PatchFileTool::execute(const nlohmann::json& p) {
    if (!p.contains("path") || !p.contains("find") || !p.contains("replace"))
        return ToolResult::failure("missing 'path'/'find'/'replace'");
    bool ok = false;
    std::string path = resolveInWorkspace(ws_, p["path"].get<std::string>(), &ok);
    if (!ok) return ToolResult::failure("path escapes workspace");
    std::ifstream in(path, std::ios::binary);
    if (!in) return ToolResult::failure("cannot open: " + path);
    std::stringstream ss; ss << in.rdbuf();
    std::string content = ss.str();
    in.close();

    std::string find = p["find"].get<std::string>();
    auto pos = content.find(find);
    if (pos == std::string::npos)
        return ToolResult::failure("'find' substring not present");
    content.replace(pos, find.size(), p["replace"].get<std::string>());

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
    return ToolResult::success("patched " + path);
}

ToolResult DirectoryTreeTool::execute(const nlohmann::json& p) {
    std::string rel = p.value("path", std::string("."));
    int maxDepth = p.value("maxDepth", 4);
    bool ok = false;
    std::string root = resolveInWorkspace(ws_, rel, &ok);
    if (!ok) return ToolResult::failure("path escapes workspace");

    std::string out;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(
             root, fs::directory_options::skip_permission_denied, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        if (it.depth() > maxDepth) { it.disable_recursion_pending(); continue; }
        out.append(it.depth() * 2, ' ');
        out += it->path().filename().string();
        if (it->is_directory(ec)) out += "/";
        out += "\n";
        if (out.size() > 64 * 1024) { out += "...truncated...\n"; break; }
    }
    if (out.empty()) out = "(empty or missing): " + root;
    return ToolResult::success(out);
}

} // namespace omniforge
