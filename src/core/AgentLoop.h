#pragma once
#include "llm/OllamaClient.h"
#include "core/RoleOrchestrator.h"
#include "tools/ToolRegistry.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace omniforge {

enum class EntryKind { User, Assistant, Thought, Action, Observation, System, Error };

struct LogEntry {
    EntryKind kind;
    std::string text;
};

// The relentless ReAct loop. Runs on a background worker thread; the GUI
// submits tasks and reads the shared transcript under a mutex.
class AgentLoop {
public:
    AgentLoop(OllamaClient* llm, ToolRegistry* tools, RoleOrchestrator* roles,
              int maxIterations);
    ~AgentLoop();

    void start();
    void stop();

    void submit(const std::string& userTask, std::vector<std::string> images = {});
    void requestCancel() { cancel_ = true; }

    bool busy() const { return busy_; }

    // Snapshot of the transcript for rendering.
    std::vector<LogEntry> snapshot() const;
    void clear();

private:
    void workerMain();
    void runTask(const std::string& task, const std::vector<std::string>& images);
    void log(EntryKind k, const std::string& text);
    std::string buildSystemPrompt(const Role* role) const;

    OllamaClient* llm_;
    ToolRegistry* tools_;
    RoleOrchestrator* roles_;
    int maxIterations_;

    std::thread worker_;
    std::atomic<bool> running_{false};
    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_{false};

    mutable std::mutex mtx_;
    std::condition_variable cv_;
    struct Job { std::string task; std::vector<std::string> images; };
    std::deque<Job> jobs_;

    mutable std::mutex logMtx_;
    std::vector<LogEntry> transcript_;
};

} // namespace omniforge
