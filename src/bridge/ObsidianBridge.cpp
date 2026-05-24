#include "bridge/ObsidianBridge.h"
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cctype>

namespace omniforge {

using nlohmann::json;

ObsidianBridge::ObsidianBridge(MultiModelOrchestrator* mmo, std::string defaultModel)
    : mmo_(mmo), defaultModel_(std::move(defaultModel)) {}

ObsidianBridge::~ObsidianBridge() { stop(); }

// -------------------------------------------------------------------------
// Static conversion helpers (shared with unit tests).
// -------------------------------------------------------------------------
std::string ObsidianBridge::anthropicToOllama(const std::string& body,
                                              std::string& modelOut) {
    json out = json::array();
    try {
        json a = json::parse(body);
        modelOut = a.value("model", "");
        if (a.contains("system")) {
            if (a["system"].is_string())
                out.push_back({{"role","system"},{"content",a["system"].get<std::string>()}});
            else if (a["system"].is_array()) {
                std::string sys;
                for (auto& b : a["system"])
                    if (b.contains("text")) sys += b["text"].get<std::string>();
                out.push_back({{"role","system"},{"content",sys}});
            }
        }
        for (auto& m : a.value("messages", json::array())) {
            std::string role = m.value("role","user");
            std::string text;
            if (m.contains("content")) {
                if (m["content"].is_string()) text = m["content"].get<std::string>();
                else if (m["content"].is_array())
                    for (auto& blk : m["content"])
                        if (blk.value("type","") == "text") text += blk.value("text","");
            }
            out.push_back({{"role",role},{"content",text}});
        }
    } catch (...) {}
    return out.dump();
}

std::string ObsidianBridge::ollamaTextToAnthropic(const std::string& text,
                                                  const std::string& model) {
    json r;
    r["id"]          = "msg_bridge_local";
    r["type"]        = "message";
    r["role"]        = "assistant";
    r["model"]       = model;
    r["stop_reason"] = "end_turn";
    r["content"]     = json::array({{{"type","text"},{"text",text}}});
    r["usage"]       = {{"input_tokens",0},{"output_tokens",0}};
    return r.dump();
}

// Helper: check if keyword appears as a whole word (not inside another word)
static bool hasWord(const std::string& text, const std::string& word) {
    size_t pos = 0;
    while ((pos = text.find(word, pos)) != std::string::npos) {
        bool before = (pos == 0) || !std::isalnum(text[pos - 1]);
        bool after = (pos + word.size() >= text.size()) ||
                     !std::isalnum(text[pos + word.size()]);
        if (before && after) return true;
        ++pos;
    }
    return false;
}

ObsidianOp ObsidianBridge::detectOperation(const std::string& body) {
    // 1. Explicit field from extended clients: "omniforge_op" (highest priority)
    try {
        json j = json::parse(body);
        if (j.contains("omniforge_op")) {
            std::string op = j["omniforge_op"].get<std::string>();
            if (op == "ingest") return ObsidianOp::Ingest;
            if (op == "lint")   return ObsidianOp::Lint;
            if (op == "save")   return ObsidianOp::Save;
            if (op == "query")  return ObsidianOp::Query;
        }
    } catch (...) {}

    // 2. Heuristic: scan last user message text for keyword phrases.
    // Extract the last user message from the body for more precise detection.
    std::string lastUserMsg = body;
    try {
        json j = json::parse(body);
        auto msgs = j.value("messages", json::array());
        for (auto it = msgs.rbegin(); it != msgs.rend(); ++it) {
            if (it->value("role", "") == "user") {
                auto& c = (*it)["content"];
                if (c.is_string()) {
                    lastUserMsg = c.get<std::string>();
                } else if (c.is_array()) {
                    lastUserMsg.clear();
                    for (auto& blk : c)
                        if (blk.value("type", "") == "text")
                            lastUserMsg += blk.value("text", "");
                }
                break;
            }
        }
    } catch (...) {}

    std::string lower = lastUserMsg;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // Ingest: must be an explicit verb, not inside another word
    if (hasWord(lower, "ingest") || hasWord(lower, "import") ||
        lower.find("index this") != std::string::npos)
        return ObsidianOp::Ingest;

    // Lint: explicit commands only
    if (hasWord(lower, "lint") || lower.find("check links") != std::string::npos ||
        hasWord(lower, "orphan"))
        return ObsidianOp::Lint;

    // Save: explicit creation commands
    if (lower.find("save note") != std::string::npos ||
        lower.find("write note") != std::string::npos ||
        lower.find("create note") != std::string::npos)
        return ObsidianOp::Save;

    return ObsidianOp::Query;
}

std::string ObsidianBridge::domainForOp(ObsidianOp op) const {
    switch (op) {
        case ObsidianOp::Ingest: return Domain::Research;
        case ObsidianOp::Lint:   return Domain::Analysis;
        case ObsidianOp::Save:   return Domain::Coordinator;
        default:                 return Domain::Coordinator;
    }
}

// -------------------------------------------------------------------------
// Server lifecycle.
// -------------------------------------------------------------------------
void ObsidianBridge::start(int port) {
    if (running_.exchange(true)) return;
    srv_ = std::make_unique<httplib::Server>();

    srv_->Post("/v1/messages", [this](const httplib::Request& req,
                                      httplib::Response& res) {
        std::string requestedModel;
        std::string msgsJson = anthropicToOllama(req.body, requestedModel);
        ObsidianOp op = detectOperation(req.body);
        std::string domain = domainForOp(op);

        // Build ChatMessage vector from converted JSON.
        std::vector<ChatMessage> msgs;
        try {
            for (auto& m : json::parse(msgsJson))
                msgs.push_back({m.value("role","user"), m.value("content",""), {}});
        } catch (...) {}

        // Extract user task for coordinator pipeline.
        std::string userTask;
        for (auto& m : msgs) if (m.role == "user") userTask = m.content;

        bool ok = false;
        std::string text;

        if (op == ObsidianOp::Query && mmo_->hasModel(Domain::Coordinator)) {
            // Full coordination pipeline: coordinator plans and delegates.
            text = mmo_->coordinate(userTask, msgs, &ok);
        } else {
            // Single-domain dispatch for ingest / lint / save.
            text = mmo_->delegate(domain, msgs, &ok);
        }

        std::string model = requestedModel.empty() ? defaultModel_ : requestedModel;
        res.set_content(ollamaTextToAnthropic(text, model), "application/json");
        res.status = ok ? 200 : 502;
    });

    srv_->Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("{\"status\":\"ok\"}", "application/json");
    });

    thread_ = std::thread([this, port] { srv_->listen("0.0.0.0", port); });
}

void ObsidianBridge::stop() {
    if (!running_.exchange(false)) return;
    if (srv_) srv_->stop();
    if (thread_.joinable()) thread_.join();
    srv_.reset();
}

} // namespace omniforge
