#include "core/JsonReActParser.h"

namespace omniforge {

using nlohmann::json;

// Strip markdown fences (```json ... ```) if present.
static std::string stripFences(const std::string& text) {
    std::string s = text;
    // Remove leading whitespace
    size_t p = s.find_first_not_of(" \t\r\n");
    if (p != std::string::npos) s = s.substr(p);

    // Strip ```json or ``` at the start
    if (s.rfind("```json", 0) == 0) {
        s = s.substr(7);
    } else if (s.rfind("```", 0) == 0) {
        s = s.substr(3);
    }

    // Strip trailing ```
    size_t end = s.rfind("```");
    if (end != std::string::npos) s = s.substr(0, end);

    // Trim trailing whitespace
    end = s.find_last_not_of(" \t\r\n");
    if (end != std::string::npos) s = s.substr(0, end + 1);

    return s;
}

std::string JsonReActParser::extractFirstObject(const std::string& text) {
    size_t start = text.find('{');
    if (start == std::string::npos) return {};

    int depth = 0;
    bool inStr = false;
    bool escape = false;
    for (size_t i = start; i < text.size(); ++i) {
        char c = text[i];
        if (inStr) {
            if (escape) {
                escape = false;
            } else if (c == '\\') {
                escape = true;
            } else if (c == '"') {
                inStr = false;
            }
            continue;
        }
        if (c == '"') {
            inStr = true;
        } else if (c == '{') {
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0) return text.substr(start, i - start + 1);
        }
    }
    return {};
}

ReActAction JsonReActParser::parse(const std::string& raw) {
    ReActAction out;
    std::string cleaned = stripFences(raw);
    std::string obj = extractFirstObject(cleaned);
    if (obj.empty()) {
        out.error = "no JSON object found in model output";
        return out;
    }
    json j;
    try {
        j = json::parse(obj);
    } catch (const std::exception& e) {
        out.error = std::string("JSON parse error: ") + e.what();
        return out;
    }
    if (!j.is_object()) {
        out.error = "top-level value is not an object";
        return out;
    }

    // Strict schema validation
    if (!j.contains("action")) {
        out.error = "missing required field 'action'";
        return out;
    }
    if (!j["action"].is_string()) {
        out.error = "field 'action' must be a string";
        return out;
    }
    out.action = j["action"].get<std::string>();
    if (out.action.empty()) {
        out.error = "field 'action' cannot be empty";
        return out;
    }

    if (j.contains("thought")) {
        if (j["thought"].is_string()) {
            out.thought = j["thought"].get<std::string>();
        } else {
            out.error = "field 'thought' must be a string";
            return out;
        }
    }

    if (j.contains("parameters")) {
        if (j["parameters"].is_object()) {
            out.parameters = j["parameters"];
        } else if (j["parameters"].is_null()) {
            out.parameters = json::object();
        } else {
            out.error = "field 'parameters' must be an object or null";
            return out;
        }
    } else {
        out.parameters = json::object();
    }

    out.valid = true;
    return out;
}

} // namespace omniforge
