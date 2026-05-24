#include "llm/MultiModelOrchestrator.h"
#include "core/JsonReActParser.h"
#include <nlohmann/json.hpp>
#include <algorithm>

namespace omniforge {

using nlohmann::json;

void MultiModelOrchestrator::addModel(const std::string& domain, ModelSpec spec) {
    models_[domain] = std::move(spec);
}

bool MultiModelOrchestrator::hasModel(const std::string& domain) const {
    return models_.find(domain) != models_.end();
}

OllamaClient MultiModelOrchestrator::clientFor(const std::string& domain) const {
    auto it = models_.find(domain);
    if (it == models_.end()) {
        // Fallback to coordinator if domain unknown.
        auto cit = models_.find(Domain::Coordinator);
        if (cit != models_.end()) {
            OllamaClient c(cit->second.ollamaUrl, "/api/chat");
            c.setModel(cit->second.model);
            c.setTemperature(cit->second.temperature);
            return c;
        }
        return OllamaClient("http://localhost:11434", "/api/chat");
    }
    OllamaClient c(it->second.ollamaUrl, "/api/chat");
    c.setModel(it->second.model);
    c.setTemperature(it->second.temperature);
    return c;
}

std::string MultiModelOrchestrator::delegate(const std::string& domain,
                                             const std::vector<ChatMessage>& messages,
                                             bool* ok) {
    auto client = clientFor(domain);
    return client.chat(messages, ok);
}

// Planning prompt: coordinator returns JSON with subtask list.
static const char* kPlanSystemPrompt = R"(
You are the OmniForge coordinator. Analyze the user request and produce a
delegation plan as JSON (no prose, no fences):
{
  "subtasks": [
    {"domain": "<coding|analysis|research|reverse_engineering|coordinator>",
     "task": "<focused task description>"}
  ]
}
Use as few subtasks as needed. Single-domain requests need only one subtask.
)";

std::vector<MultiModelOrchestrator::SubTask>
MultiModelOrchestrator::plan(const std::string& userTask,
                             const std::vector<ChatMessage>& history) {
    std::vector<ChatMessage> planMsgs;
    planMsgs.push_back({"system", kPlanSystemPrompt, {}});
    for (const auto& h : history) planMsgs.push_back(h);
    planMsgs.push_back({"user", "Plan this: " + userTask, {}});

    bool ok = false;
    auto client = clientFor(Domain::Coordinator);
    std::string raw = client.chat(planMsgs, &ok);
    if (!ok) return {{Domain::Coordinator, userTask}}; // fallback: handle everything

    // Find first JSON object in response.
    size_t start = raw.find('{');
    if (start == std::string::npos) return {{Domain::Coordinator, userTask}};
    try {
        json j = json::parse(raw.substr(start));
        std::vector<SubTask> tasks;
        for (auto& st : j.value("subtasks", json::array()))
            tasks.push_back({st.value("domain", Domain::Coordinator),
                             st.value("task", "")});
        if (tasks.empty()) return {{Domain::Coordinator, userTask}};
        return tasks;
    } catch (...) {
        return {{Domain::Coordinator, userTask}};
    }
}

std::string MultiModelOrchestrator::synthesize(
    const std::string& userTask,
    const std::vector<std::pair<std::string,std::string>>& results) {

    if (results.size() == 1) return results.front().second;

    std::string context = "Original request: " + userTask + "\n\nSubtask results:\n";
    for (const auto& [domain, result] : results)
        context += "--- [" + domain + "] ---\n" + result + "\n\n";

    std::vector<ChatMessage> synthMsgs;
    synthMsgs.push_back({"system",
        "You are the OmniForge coordinator. Synthesize the subtask results "
        "into one coherent, complete response. Be concise.", {}});
    synthMsgs.push_back({"user", context, {}});

    bool ok = false;
    auto client = clientFor(Domain::Coordinator);
    return client.chat(synthMsgs, &ok);
}

std::string MultiModelOrchestrator::coordinate(
    const std::string& userTask,
    const std::vector<ChatMessage>& history,
    bool* ok) {

    auto subtasks = plan(userTask, history);
    std::vector<std::pair<std::string,std::string>> results;

    for (const auto& st : subtasks) {
        std::vector<ChatMessage> msgs;
        msgs.push_back({"system",
            "You are a specialized AI model. Handle the following task precisely.", {}});
        for (const auto& h : history) msgs.push_back(h);
        msgs.push_back({"user", st.task, {}});
        bool subOk = false;
        std::string res = delegate(st.domain, msgs, &subOk);
        results.push_back({st.domain, res});
    }

    if (ok) *ok = !results.empty();
    return synthesize(userTask, results);
}

} // namespace omniforge
