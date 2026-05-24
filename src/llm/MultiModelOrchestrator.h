#pragma once
#include "llm/OllamaClient.h"
#include <map>
#include <string>
#include <vector>

namespace omniforge {

// Logical domain names used for delegation.
namespace Domain {
    inline constexpr const char* Coordinator      = "coordinator";
    inline constexpr const char* Coding           = "coding";
    inline constexpr const char* Analysis         = "analysis";
    inline constexpr const char* Research         = "research";
    inline constexpr const char* ReverseEng       = "reverse_engineering";
}

struct ModelSpec {
    std::string ollamaUrl;   // may differ per model if using different servers
    std::string model;
    double temperature = 0.2;
};

// Coordinator + specialized sub-models. Each domain maps to a distinct ModelSpec.
// The coordinator:
//   1. Plans the task into labeled subtasks.
//   2. Dispatches each subtask to the correct specialized model.
//   3. Synthesizes all results into a final answer.
class MultiModelOrchestrator {
public:
    void addModel(const std::string& domain, ModelSpec spec);
    bool hasModel(const std::string& domain) const;

    // Single-model dispatch: route messages to the given domain's model.
    std::string delegate(const std::string& domain,
                         const std::vector<ChatMessage>& messages,
                         bool* ok = nullptr);

    // Full coordination pipeline:
    //   coordinator plans -> delegates per domain -> coordinator synthesizes.
    std::string coordinate(const std::string& userTask,
                           const std::vector<ChatMessage>& history,
                           bool* ok = nullptr);

private:
    std::map<std::string, ModelSpec> models_;

    OllamaClient clientFor(const std::string& domain) const;

    struct SubTask { std::string domain; std::string task; };
    std::vector<SubTask> plan(const std::string& userTask,
                              const std::vector<ChatMessage>& history);
    std::string synthesize(const std::string& userTask,
                           const std::vector<std::pair<std::string,std::string>>& results);
};

} // namespace omniforge
