#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace omniforge {

struct ChatMessage {
    std::string role;              // "system" | "user" | "assistant"
    std::string content;
    std::vector<std::string> images; // local file paths -> base64 on send
};

// Async-capable client for an internal Ollama server. Designed for air-gapped
// corporate networks: accepts arbitrary internal IPs / DNS names.
class OllamaClient {
public:
    OllamaClient(std::string baseUrl, std::string chatPath);

    void setModel(const std::string& m) { model_ = m; }
    void setTemperature(double t) { temperature_ = t; }

    // Blocking chat completion. Returns assistant text. On error returns a
    // string prefixed with "[LLM_ERROR]" and sets ok=false.
    std::string chat(const std::vector<ChatMessage>& messages, bool* ok = nullptr);

private:
    std::string scheme_, host_;
    int port_ = 11434;
    std::string chatPath_;
    std::string model_ = "qwen2.5-coder:7b";
    double temperature_ = 0.2;

    static void parseUrl(const std::string& url, std::string& scheme,
                         std::string& host, int& port);
};

} // namespace omniforge
