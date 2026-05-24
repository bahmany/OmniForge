#pragma once
#include <string>
#include <vector>

namespace omniforge {

struct Role {
    std::string name;
    std::string model;
    double temperature = 0.2;
    std::string systemPrompt;
    std::vector<std::string> allowedTools; // ["*"] == all
};

// Hot-swappable agent roles loaded from JSON. Thread-safe-enough for the GUI to
// switch the active role while the worker reads it between iterations.
class RoleOrchestrator {
public:
    bool loadFromFile(const std::string& path);
    bool loadFromString(const std::string& json); // for tests

    const std::vector<Role>& roles() const { return roles_; }
    const Role* active() const;
    bool setActive(const std::string& name);
    std::string activeName() const { return activeName_; }

private:
    std::vector<Role> roles_;
    std::string activeName_;
};

} // namespace omniforge
