#pragma once
#include <string>
#include <vector>

namespace omniforge {

struct Settings {
    // Core
    std::string ollamaUrl = "http://192.168.1.10:11434";
    std::string ollamaChatPath = "/api/chat";
    std::string model = "qwen2.5-coder:7b";
    std::string seleniumUrl = "http://192.168.1.89:4444";
    std::string gitServer = "http://192.168.1.20";
    std::string defaultWorkspace = "D:/workspaces/omniforge";
    int bridgePort = 8787;
    std::string rolesFile = "config/roles.json";
    int maxIterations = 40;
    double temperature = 0.2;

    // Multi-model orchestration: each domain can use a different model (and
    // optionally a different internal endpoint). All default to ollamaUrl.
    std::string coordinatorModel = "qwen2.5-coder:14b";
    std::string codingModel      = "qwen2.5-coder:7b";
    std::string analysisModel    = "deepseek-r1:7b";
    std::string researchModel    = "llama3.2:3b";
    std::string reverseEngModel  = "qwen2.5-coder:7b";

    // Override endpoints only if running specialist models on separate servers.
    std::string coordinatorUrl = "";   // empty = use ollamaUrl
    std::string codingUrl      = "";
    std::string analysisUrl    = "";
    std::string researchUrl    = "";
    std::string reverseEngUrl  = "";

    static Settings load(const std::string& path);
    bool save(const std::string& path) const;
    std::vector<std::string> validationErrors() const;
};

} // namespace omniforge
