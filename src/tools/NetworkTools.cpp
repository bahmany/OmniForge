#include "tools/NetworkTools.h"
#include "tools/FileTools.h"
#include "tools/SystemTools.h"

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <fstream>

namespace omniforge {

using nlohmann::json;

void splitUrl(const std::string& url, std::string& origin, std::string& path) {
    std::string scheme = "http", rest = url;
    auto p = rest.find("://");
    if (p != std::string::npos) { scheme = rest.substr(0, p); rest = rest.substr(p + 3); }
    auto slash = rest.find('/');
    if (slash == std::string::npos) { origin = scheme + "://" + rest; path = "/"; }
    else { origin = scheme + "://" + rest.substr(0, slash); path = rest.substr(slash); }
}

// ----------------------------- WebDriver ----------------------------------
bool InternalWebInteractTool::ensureSession(std::string& err) {
    if (!sessionId_.empty()) return true;
    httplib::Client cli(url_);
    cli.set_connection_timeout(10);
    json caps = {{"capabilities",
                  {{"alwaysMatch", {{"browserName", "chrome"}}}}}};
    auto res = cli.Post("/session", caps.dump(), "application/json");
    if (!res) { err = "selenium connection failed"; return false; }
    try {
        json r = json::parse(res->body);
        if (r.contains("value") && r["value"].contains("sessionId"))
            sessionId_ = r["value"]["sessionId"].get<std::string>();
        else if (r.contains("sessionId"))
            sessionId_ = r["sessionId"].get<std::string>();
    } catch (...) {}
    if (sessionId_.empty()) { err = "no sessionId: " + res->body; return false; }
    return true;
}

ToolResult InternalWebInteractTool::execute(const nlohmann::json& p) {
    std::string verb = p.value("verb", "");
    if (verb.empty()) return ToolResult::failure("missing 'verb'");
    std::string err;
    if (!ensureSession(err)) return ToolResult::failure(err);

    httplib::Client cli(url_);
    cli.set_read_timeout(60);
    const std::string base = "/session/" + sessionId_;

    auto findElement = [&](const std::string& css, std::string& id) -> bool {
        json q = {{"using", "css selector"}, {"value", css}};
        auto r = cli.Post((base + "/element").c_str(), q.dump(), "application/json");
        if (!r) return false;
        try {
            json j = json::parse(r->body);
            auto& v = j["value"];
            for (auto& [k, val] : v.items()) { id = val.get<std::string>(); return true; }
        } catch (...) {}
        return false;
    };

    if (verb == "navigate") {
        json body = {{"url", p.value("url", "")}};
        auto r = cli.Post((base + "/url").c_str(), body.dump(), "application/json");
        return r ? ToolResult::success("navigated") : ToolResult::failure("navigate failed");
    }
    if (verb == "click" || verb == "type" || verb == "text") {
        std::string elemId;
        if (!findElement(p.value("selector", ""), elemId))
            return ToolResult::failure("element not found");
        if (verb == "click") {
            auto r = cli.Post((base + "/element/" + elemId + "/click").c_str(),
                              "{}", "application/json");
            return r ? ToolResult::success("clicked") : ToolResult::failure("click failed");
        }
        if (verb == "type") {
            json body = {{"text", p.value("value", "")}};
            auto r = cli.Post((base + "/element/" + elemId + "/value").c_str(),
                              body.dump(), "application/json");
            return r ? ToolResult::success("typed") : ToolResult::failure("type failed");
        }
        auto r = cli.Get((base + "/element/" + elemId + "/text").c_str());
        if (!r) return ToolResult::failure("text failed");
        try { return ToolResult::success(json::parse(r->body).value("value", "")); }
        catch (...) { return ToolResult::success(r->body); }
    }
    if (verb == "screenshot") {
        auto r = cli.Get((base + "/screenshot").c_str());
        if (!r) return ToolResult::failure("screenshot failed");
        try {
            std::string b64 = json::parse(r->body).value("value", "");
            return ToolResult::success("[base64 png " + std::to_string(b64.size()) + " bytes]");
        } catch (...) { return ToolResult::failure("bad screenshot response"); }
    }
    return ToolResult::failure("unknown verb: " + verb);
}

// --------------------------- DownloadArtifact ------------------------------
ToolResult DownloadArtifactTool::execute(const nlohmann::json& p) {
    if (!p.contains("url")) return ToolResult::failure("missing 'url'");
    std::string origin, path;
    splitUrl(p["url"].get<std::string>(), origin, path);

    httplib::Client cli(origin);
    cli.set_connection_timeout(10);
    cli.set_read_timeout(300);
    cli.set_follow_location(true);
    auto res = cli.Get(path.c_str());
    if (!res) return ToolResult::failure("download connection failed");
    if (res->status != 200)
        return ToolResult::failure("HTTP " + std::to_string(res->status));

    std::string dest = p.value("dest", std::string("artifact.bin"));
    bool ok = false;
    std::string out = resolveInWorkspace(ws_, dest, &ok);
    if (!ok) return ToolResult::failure("dest escapes workspace");
    std::ofstream f(out, std::ios::binary);
    if (!f) return ToolResult::failure("cannot write dest");
    f << res->body;
    return ToolResult::success("downloaded " + std::to_string(res->body.size()) +
                               " bytes -> " + out);
}

// ---------------------------- GitCloneLocal --------------------------------
ToolResult GitCloneLocalTool::execute(const nlohmann::json& p) {
    if (!p.contains("repo")) return ToolResult::failure("missing 'repo'");
    std::string repo = p["repo"].get<std::string>();
    std::string dir = p.value("dir", std::string());

    // Allow either a full URL or a path relative to the configured server.
    std::string fullUrl = (repo.find("://") != std::string::npos)
                              ? repo
                              : gitServer_ + "/" + repo;

    bool ok = true;
    std::string destDir;
    if (!dir.empty()) {
        destDir = resolveInWorkspace(ws_, dir, &ok);
        if (!ok) return ToolResult::failure("dir escapes workspace");
    }

    std::string cmd = "git -C \"" + ws_ + "\" clone " + fullUrl;
    if (!destDir.empty()) cmd += " \"" + destDir + "\"";

    ExecuteTool exec(false);
    json ep = {{"command", cmd}};
    return exec.execute(ep);
}

// ----------------------------- TaskComplete --------------------------------
ToolResult TaskCompleteTool::execute(const nlohmann::json& p) {
    return ToolResult::success("TASK_COMPLETE: " + p.value("summary", "done"));
}

} // namespace omniforge
