#pragma once
#include "tools/ITool.h"
#include <string>

namespace omniforge {

// All file tools are sandboxed to a workspace root. Paths that escape the root
// via .. are rejected.
std::string resolveInWorkspace(const std::string& workspace,
                               const std::string& rel, bool* ok);

class ReadFileTool : public ITool {
public:
    explicit ReadFileTool(std::string ws) : ws_(std::move(ws)) {}
    std::string name() const override { return "ReadFile"; }
    std::string description() const override {
        return "Read a UTF-8 text file. params: {\"path\": \"relative/or/abs\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_;
};

class WriteFileTool : public ITool {
public:
    explicit WriteFileTool(std::string ws) : ws_(std::move(ws)) {}
    std::string name() const override { return "WriteFile"; }
    std::string description() const override {
        return "Create/overwrite a text file. params: {\"path\":\"...\",\"content\":\"...\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_;
};

class PatchFileTool : public ITool {
public:
    explicit PatchFileTool(std::string ws) : ws_(std::move(ws)) {}
    std::string name() const override { return "PatchFile"; }
    std::string description() const override {
        return "Replace first occurrence of a substring. params: {\"path\",\"find\",\"replace\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_;
};

class DirectoryTreeTool : public ITool {
public:
    explicit DirectoryTreeTool(std::string ws) : ws_(std::move(ws)) {}
    std::string name() const override { return "DirectoryTree"; }
    std::string description() const override {
        return "Recursive directory listing. params: {\"path\":\".\",\"maxDepth\":4}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_;
};

} // namespace omniforge
