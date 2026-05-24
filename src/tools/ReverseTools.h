#pragma once
#include "tools/ITool.h"
#include <string>

namespace omniforge {

// Parses the PE header of a .exe/.dll and reports machine type, sections,
// imports, and entry point.
class DumpStaticAssetsTool : public ITool {
public:
    std::string name() const override { return "DumpStaticAssets"; }
    std::string description() const override {
        return "Parse a PE binary (sections/imports/entry). params: {\"path\":\"abs.exe\"}";
    }
    ToolResult execute(const nlohmann::json& p) override;
};

// Writes a full minidump of a live process (MiniDumpWriteDump). Requires Admin
// for protected targets.
class DumpMemoryProcessTool : public ITool {
public:
    explicit DumpMemoryProcessTool(std::string ws) : ws_(std::move(ws)) {}
    std::string name() const override { return "DumpMemoryProcess"; }
    std::string description() const override {
        return "Minidump a live process to the workspace. params: {\"pid\":1234}";
    }
    ToolResult execute(const nlohmann::json& p) override;
private:
    std::string ws_;
};

} // namespace omniforge
