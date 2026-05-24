#include "core/AgentLoop.h"
#include "core/JsonReActParser.h"
#include "tools/SystemTools.h"
#include <thread>
#include <chrono>

namespace omniforge {

// Approximate token count for context window management.
// Rough heuristic: ~4 chars per token for English, ~2 for CJK.
static size_t estimateTokens(const std::string& s) {
    return s.empty() ? 0 : std::max(size_t(1), s.size() / 4);
}

static size_t estimateTokens(const std::vector<ChatMessage>& msgs) {
    size_t n = 0;
    for (const auto& m : msgs) {
        n += estimateTokens(m.role) + estimateTokens(m.content) + 4;
        for (const auto& img : m.images) n += img.size() / 8; // base64 ~ 8 chars per 6 bytes
    }
    return n;
}

// Drop oldest non-system messages to stay under token budget.
static void trimContext(std::vector<ChatMessage>& conv, size_t maxTokens) {
    while (estimateTokens(conv) > maxTokens && conv.size() > 2) {
        // Keep system (index 0); remove the oldest user/assistant pair
        auto it = conv.begin() + 1;
        if (it != conv.end()) it = conv.erase(it);
        if (it != conv.end() && it->role == "assistant") conv.erase(it);
    }
}

AgentLoop::AgentLoop(OllamaClient* llm, ToolRegistry* tools,
                     RoleOrchestrator* roles, int maxIterations)
    : llm_(llm), tools_(tools), roles_(roles), maxIterations_(maxIterations) {}

AgentLoop::~AgentLoop() { stop(); }

void AgentLoop::start() {
    if (running_.exchange(true)) return;
    worker_ = std::thread(&AgentLoop::workerMain, this);
}

void AgentLoop::stop() {
    if (!running_.exchange(false)) return;
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();
}

void AgentLoop::submit(const std::string& task, std::vector<std::string> images) {
    {
        std::lock_guard<std::mutex> lk(mtx_);
        jobs_.push_back({task, std::move(images)});
    }
    cv_.notify_one();
}

void AgentLoop::log(EntryKind k, const std::string& text) {
    std::lock_guard<std::mutex> lk(logMtx_);
    transcript_.push_back({k, text});
}

std::vector<LogEntry> AgentLoop::snapshot() const {
    std::lock_guard<std::mutex> lk(logMtx_);
    return transcript_;
}

void AgentLoop::clear() {
    std::lock_guard<std::mutex> lk(logMtx_);
    transcript_.clear();
}

void AgentLoop::workerMain() {
    while (running_) {
        Job job;
        {
            std::unique_lock<std::mutex> lk(mtx_);
            cv_.wait(lk, [&] { return !running_ || !jobs_.empty(); });
            if (!running_) return;
            job = jobs_.front();
            jobs_.pop_front();
        }
        busy_ = true;
        cancel_ = false;
        runTask(job.task, job.images);
        busy_ = false;
    }
}

std::string AgentLoop::buildSystemPrompt(const Role* role) const {
    std::string prompt = role ? role->systemPrompt : "You are OmniForge.";
    prompt += "\n\nYou MUST respond with exactly one JSON object and nothing else:\n";
    prompt += "{\"thought\": \"reasoning\", \"action\": \"ToolName\", \"parameters\": {..}}\n\n";
    prompt += "Available tools:\n" + tools_->catalog();
    prompt += "\nWhen the user's request is fully satisfied, use action \"TaskComplete\".\n";
    prompt += hostStateSummary() + "\n";
    return prompt;
}

void AgentLoop::runTask(const std::string& task,
                        const std::vector<std::string>& images) {
    const Role* role = roles_ ? roles_->active() : nullptr;
    std::vector<std::string> whitelist = role ? role->allowedTools
                                              : std::vector<std::string>{"*"};
    if (role) {
        llm_->setModel(role->model.empty() ? "qwen2.5-coder:7b" : role->model);
        llm_->setTemperature(role->temperature);
    }

    std::vector<ChatMessage> conv;
    conv.push_back({"system", buildSystemPrompt(role), {}});

    ChatMessage userMsg{"user", task, images};
    conv.push_back(userMsg);
    log(EntryKind::User, task);

    int consecutiveErrors = 0;
    const int kMaxConsecutiveErrors = 3;
    const size_t kContextTokenLimit = 6000; // Conservative for 8K models

    for (int iter = 0; iter < maxIterations_ && running_ && !cancel_; ++iter) {
        trimContext(conv, kContextTokenLimit);

        bool ok = false;
        std::string raw = llm_->chat(conv, &ok);
        if (!ok) {
            log(EntryKind::Error, raw);
            consecutiveErrors++;
            if (consecutiveErrors >= kMaxConsecutiveErrors) {
                log(EntryKind::Error, "LLM connection failed " +
                    std::to_string(kMaxConsecutiveErrors) + " times in a row. Aborting.");
                return;
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }
        consecutiveErrors = 0;
        conv.push_back({"assistant", raw, {}});

        ReActAction act = JsonReActParser::parse(raw);
        if (!act.valid) {
            log(EntryKind::Error, "parse failed: " + act.error);
            // feed the error back so the model self-corrects
            conv.push_back({"user",
                            "Your last message was not valid ReAct JSON (" +
                                act.error + "). Reply with one JSON object only.",
                            {}});
            continue;
        }

        if (!act.thought.empty()) log(EntryKind::Thought, act.thought);
        log(EntryKind::Action, act.action + " " + act.parameters.dump());

        if (act.action == "TaskComplete") {
            log(EntryKind::Assistant, act.parameters.value("summary",
                act.parameters.value("result", "done")));
            return;
        }

        ToolResult r = tools_->dispatch(act.action, act.parameters, whitelist);
        std::string obs = (r.ok ? "[OK] " : "[ERR] ") + r.output;
        log(EntryKind::Observation, obs);

        // Feed structured observation back to the model with guidance on failures
        std::string feedback = "Observation:\n" + obs;
        if (!r.ok) {
            feedback += "\n\nThe tool failed. Consider a different approach or tool.";
        }
        feedback += "\nContinue. Reply with one JSON object only.";
        conv.push_back({"user", feedback, {}});
    }

    if (cancel_)
        log(EntryKind::System, "task cancelled by user");
    else
        log(EntryKind::System, "max iterations reached without TaskComplete");
}

} // namespace omniforge
