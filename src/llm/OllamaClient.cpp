#include "llm/OllamaClient.h"
#include "llm/Base64.h"

#include <httplib.h>
#include <thread>
#include <chrono>

namespace omniforge {

using nlohmann::json;

void OllamaClient::parseUrl(const std::string& url, std::string& scheme,
                            std::string& host, int& port) {
    scheme = "http";
    std::string rest = url;
    auto pos = rest.find("://");
    if (pos != std::string::npos) {
        scheme = rest.substr(0, pos);
        rest = rest.substr(pos + 3);
    }
    // strip any trailing path
    auto slash = rest.find('/');
    if (slash != std::string::npos) rest = rest.substr(0, slash);

    auto colon = rest.find(':');
    if (colon != std::string::npos) {
        host = rest.substr(0, colon);
        port = std::stoi(rest.substr(colon + 1));
    } else {
        host = rest;
        port = (scheme == "https") ? 443 : 80;
    }
}

OllamaClient::OllamaClient(std::string baseUrl, std::string chatPath)
    : chatPath_(std::move(chatPath)) {
    parseUrl(baseUrl, scheme_, host_, port_);
    if (chatPath_.empty()) chatPath_ = "/api/chat";
}

std::string OllamaClient::chat(const std::vector<ChatMessage>& messages, bool* ok) {
    json payload;
    payload["model"] = model_;
    payload["stream"] = false;
    payload["options"] = {{"temperature", temperature_}};

    json msgs = json::array();
    for (const auto& m : messages) {
        json jm;
        jm["role"] = m.role;
        jm["content"] = m.content;
        if (!m.images.empty()) {
            json imgs = json::array();
            for (const auto& p : m.images) {
                // Accept either a file path or an inline data URI produced by
                // the clipboard capture path ("data:image/<type>;base64,<b64>").
                static constexpr std::string_view kDataPrefix = "data:";
                if (p.rfind("data:", 0) == 0) {
                    auto comma = p.find(',');
                    if (comma != std::string::npos)
                        imgs.push_back(p.substr(comma + 1));
                } else {
                    std::string b64 = base64EncodeFile(p);
                    if (!b64.empty()) imgs.push_back(b64);
                }
            }
            if (!imgs.empty()) jm["images"] = imgs;
        }
        msgs.push_back(jm);
    }
    payload["messages"] = msgs;

    const int kMaxRetries = 3;
    for (int attempt = 0; attempt < kMaxRetries; ++attempt) {
        if (attempt > 0) {
            int delayMs = 500 * (1 << (attempt - 1)); // 500ms, 1000ms, 2000ms
            std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
        }

        httplib::Client cli(scheme_ + "://" + host_ + ":" + std::to_string(port_));
        cli.set_connection_timeout(10);
        cli.set_read_timeout(600); // long generations
        cli.set_write_timeout(30);

        auto res = cli.Post(chatPath_.c_str(), payload.dump(), "application/json");
        if (!res) {
            if (attempt == kMaxRetries - 1) {
                if (ok) *ok = false;
                return "[LLM_ERROR] connection failed to " + host_ + " after " +
                       std::to_string(kMaxRetries) + " attempts";
            }
            continue; // retry
        }
        if (res->status == 503 || res->status == 429 || res->status == 502) {
            // Service overloaded or rate limited - retry
            if (attempt == kMaxRetries - 1) {
                if (ok) *ok = false;
                return "[LLM_ERROR] HTTP " + std::to_string(res->status) +
                       " (service busy) after " + std::to_string(kMaxRetries) + " attempts: " + res->body;
            }
            continue;
        }
        if (res->status != 200) {
            if (ok) *ok = false;
            return "[LLM_ERROR] HTTP " + std::to_string(res->status) + ": " + res->body;
        }
        try {
            json r = json::parse(res->body);
            if (ok) *ok = true;
            // Ollama /api/chat returns { "message": { "role", "content" }, ... }
            if (r.contains("message") && r["message"].contains("content"))
                return r["message"]["content"].get<std::string>();
            if (r.contains("response"))
                return r["response"].get<std::string>();
            return res->body;
        } catch (const std::exception& e) {
            if (ok) *ok = false;
            return std::string("[LLM_ERROR] parse: ") + e.what();
        }
    }
    if (ok) *ok = false;
    return "[LLM_ERROR] exhausted all retries";
}

} // namespace omniforge
