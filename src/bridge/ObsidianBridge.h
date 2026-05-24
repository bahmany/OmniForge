#pragma once
#include "llm/OllamaClient.h"
#include "llm/MultiModelOrchestrator.h"
#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace httplib { class Server; }

namespace omniforge {

// Obsidian operation type inferred from the request.
enum class ObsidianOp { Query, Ingest, Lint, Save };

// Lightweight local server mimicking the Anthropic Messages API
// (POST /v1/messages). Routes requests to the correct specialized model via
// MultiModelOrchestrator based on detected operation type.
class ObsidianBridge {
public:
    ObsidianBridge(MultiModelOrchestrator* mmo, std::string defaultModel);
    ~ObsidianBridge();

    void start(int port);
    void stop();
    bool running() const { return running_; }

    // Exposed for unit testing.
    static std::string anthropicToOllama(const std::string& body, std::string& modelOut);
    static std::string ollamaTextToAnthropic(const std::string& text, const std::string& model);
    static ObsidianOp detectOperation(const std::string& anthropicBody);

private:
    std::string domainForOp(ObsidianOp op) const;

    MultiModelOrchestrator* mmo_;
    std::string defaultModel_;
    std::unique_ptr<httplib::Server> srv_;
    std::thread thread_;
    std::atomic<bool> running_{false};
};

} // namespace omniforge
