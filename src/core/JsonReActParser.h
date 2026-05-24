#pragma once
#include <string>
#include <nlohmann/json.hpp>

namespace omniforge {

struct ReActAction {
    bool valid = false;
    std::string thought;
    std::string action;          // tool name
    nlohmann::json parameters;   // object
    std::string error;           // populated when valid == false
};

// Extracts and parses the ReAct JSON object from raw LLM output. Tolerant of
// surrounding prose and ```json fenced blocks. Schema:
//   {"thought": "...", "action": "ToolName", "parameters": {...}}
class JsonReActParser {
public:
    static ReActAction parse(const std::string& raw);

private:
    // Returns the substring of the first balanced top-level JSON object, or "".
    static std::string extractFirstObject(const std::string& text);
};

} // namespace omniforge
