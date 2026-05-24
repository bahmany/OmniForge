#pragma once
#include "tools/ITool.h"
#include <string>

namespace omniforge {

// W3C WebDriver client over HTTP to an internal Selenium server. Supports a
// small verb set sufficient for driving internal dashboards.
class InternalWebInteractTool : public ITool {
public:
    explicit InternalWebInteractTool(std::string seleniumUrl)
        : url_(std::move(seleniumUrl)) {}
    std::string name() const override { return "InternalWebInteract"; }
    std::string description() const override {
        return "Drive Selenium. params: {\"verb\":\"navigate|click|type|text|screenshot\","
               "\"url\":\"...\",\"selector\":\"css\",\"value\":\"...\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string url_;
    std::string sessionId_;
    bool ensureSession(std::string& err);
};

// Downloads a file from an internal repo (Nexus / local server) into workspace.
class DownloadArtifactTool : public ITool {
public:
    explicit DownloadArtifactTool(std::string ws) : ws_(std::move(ws)) {}
    std::string name() const override { return "DownloadArtifact"; }
    std::string description() const override {
        return "GET a URL to a workspace file. params: {\"url\":\"http://...\",\"dest\":\"name\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_;
};

// Clones from an internal Git server into the workspace (shells out to git).
class GitCloneLocalTool : public ITool {
public:
    GitCloneLocalTool(std::string ws, std::string gitServer)
        : ws_(std::move(ws)), gitServer_(std::move(gitServer)) {}
    std::string name() const override { return "GitCloneLocal"; }
    std::string description() const override {
        return "Clone an internal repo. params: {\"repo\":\"group/proj.git\",\"dir\":\"name\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_, gitServer_;
};

// Terminal action that ends the relentless loop.
class TaskCompleteTool : public ITool {
public:
    std::string name() const override { return "TaskComplete"; }
    std::string description() const override {
        return "Signal the request is fully satisfied. params: {\"summary\":\"...\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
};

// Parses a URL into scheme://host:port and path. Shared helper.
void splitUrl(const std::string& url, std::string& origin, std::string& path);

} // namespace omniforge
