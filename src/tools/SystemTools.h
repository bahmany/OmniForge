#pragma once
#include "tools/ITool.h"

namespace omniforge {

// Standard (CreateProcess + stdout capture) or elevated (ShellExecuteEx runas).
class ExecuteTool : public ITool {
public:
    explicit ExecuteTool(bool admin) : admin_(admin) {}
    std::string name() const override { return admin_ ? "ExecuteAdmin" : "Execute"; }
    std::string description() const override {
        return admin_
            ? "Run a command elevated via ShellExecuteEx(runas). params: {\"command\":\"...\"}"
            : "Run a command, capture stdout/stderr. params: {\"command\":\"...\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    bool admin_;
};

class ListProcessesTool : public ITool {
public:
    std::string name() const override { return "ListProcesses"; }
    std::string description() const override {
        return "List running processes (pid, name). params: {}";
    }
    ToolResult execute(const nlohmann::json& p) override;
};

class KillProcessTool : public ITool {
public:
    std::string name() const override { return "KillProcess"; }
    std::string description() const override {
        return "Terminate a process. params: {\"pid\": 1234}";
    }
    ToolResult execute(const nlohmann::json& p) override;
};

// Host RAM/CPU snapshot, auto-injected into the loop context.
std::string hostStateSummary();

} // namespace omniforge
