#pragma once
#include "tools/ITool.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace omniforge {

class ToolRegistry {
public:
    void add(std::unique_ptr<ITool> tool);
    bool has(const std::string& name) const;

    // Dispatches to the named tool. If a non-empty whitelist is supplied and
    // does not contain the name (and is not ["*"]), the call is rejected.
    ToolResult dispatch(const std::string& name, const nlohmann::json& params,
                        const std::vector<std::string>& whitelist = {}) const;

    // Human-readable catalog injected into the system prompt.
    std::string catalog() const;
    std::vector<std::string> names() const;

    // Path for append-only audit log of tool calls.
    void setAuditPath(const std::string& path) { auditPath_ = path; }

private:
    std::map<std::string, std::unique_ptr<ITool>> tools_;
    std::string auditPath_;
};

// Builds the full default toolset. workspace/seleniumUrl/gitServer wire the
// network + file tools to the configured internal endpoints.
class Settings;
std::unique_ptr<ToolRegistry> buildDefaultRegistry(const std::string& workspace,
                                                   const std::string& seleniumUrl,
                                                   const std::string& gitServer);

} // namespace omniforge
