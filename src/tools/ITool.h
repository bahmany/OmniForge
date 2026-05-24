#pragma once
#include <string>
#include <nlohmann/json.hpp>

namespace omniforge {

struct ToolResult {
    bool ok = true;
    std::string output;
    static ToolResult success(std::string s) { return {true, std::move(s)}; }
    static ToolResult failure(std::string s) { return {false, std::move(s)}; }
};

class ITool {
public:
    virtual ~ITool() = default;
    virtual std::string name() const = 0;
    virtual std::string description() const = 0; // includes parameter hints
    virtual ToolResult execute(const nlohmann::json& params) = 0;
};

} // namespace omniforge
