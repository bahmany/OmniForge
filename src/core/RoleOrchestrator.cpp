#include "core/RoleOrchestrator.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace omniforge {

using nlohmann::json;

static bool parse(const json& j, std::vector<Role>& roles, std::string& active) {
    if (!j.contains("roles") || !j["roles"].is_array()) return false;
    roles.clear();
    for (const auto& r : j["roles"]) {
        Role role;
        role.name = r.value("name", "");
        role.model = r.value("model", "");
        role.temperature = r.value("temperature", 0.2);
        role.systemPrompt = r.value("systemPrompt", "");
        if (r.contains("allowedTools") && r["allowedTools"].is_array())
            for (const auto& t : r["allowedTools"])
                role.allowedTools.push_back(t.get<std::string>());
        if (!role.name.empty()) roles.push_back(std::move(role));
    }
    active = j.value("activeRole", roles.empty() ? "" : roles.front().name);
    return !roles.empty();
}

bool RoleOrchestrator::loadFromFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    json j;
    try { f >> j; } catch (...) { return false; }
    return parse(j, roles_, activeName_);
}

bool RoleOrchestrator::loadFromString(const std::string& s) {
    json j;
    try { j = json::parse(s); } catch (...) { return false; }
    return parse(j, roles_, activeName_);
}

const Role* RoleOrchestrator::active() const {
    for (const auto& r : roles_)
        if (r.name == activeName_) return &r;
    return roles_.empty() ? nullptr : &roles_.front();
}

bool RoleOrchestrator::setActive(const std::string& name) {
    for (const auto& r : roles_)
        if (r.name == name) { activeName_ = name; return true; }
    return false;
}

} // namespace omniforge
