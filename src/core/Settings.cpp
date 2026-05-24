#include "core/Settings.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace omniforge {

using nlohmann::json;

template <typename T>
static void getTo(const json& j, const char* key, T& dst) {
    if (j.contains(key)) {
        try { dst = j.at(key).get<T>(); } catch (...) {}
    }
}

static bool validateUrl(const std::string& url) {
    // Minimal validation: must contain :// and not be empty
    return !url.empty() && url.find("://") != std::string::npos;
}

Settings Settings::load(const std::string& path) {
    Settings s;
    std::ifstream f(path);
    if (!f) return s;
    json j;
    try { f >> j; } catch (...) { return s; }

    // Validate bridgePort is a valid port number
    if (j.contains("bridgePort")) {
        try {
            int p = j.at("bridgePort").get<int>();
            if (p > 0 && p <= 65535) s.bridgePort = p;
        } catch (...) {}
    }
    // Validate maxIterations is reasonable
    if (j.contains("maxIterations")) {
        try {
            int m = j.at("maxIterations").get<int>();
            if (m > 0 && m <= 1000) s.maxIterations = m;
        } catch (...) {}
    }
    // Validate temperature is in [0, 2]
    if (j.contains("temperature")) {
        try {
            double t = j.at("temperature").get<double>();
            if (t >= 0.0 && t <= 2.0) s.temperature = t;
        } catch (...) {}
    }

    getTo(j, "ollamaUrl",         s.ollamaUrl);
    getTo(j, "ollamaChatPath",    s.ollamaChatPath);
    getTo(j, "model",             s.model);
    getTo(j, "seleniumUrl",       s.seleniumUrl);
    getTo(j, "gitServer",         s.gitServer);
    getTo(j, "defaultWorkspace",  s.defaultWorkspace);
    getTo(j, "rolesFile",         s.rolesFile);

    getTo(j, "coordinatorModel",  s.coordinatorModel);
    getTo(j, "codingModel",       s.codingModel);
    getTo(j, "analysisModel",     s.analysisModel);
    getTo(j, "researchModel",     s.researchModel);
    getTo(j, "reverseEngModel",   s.reverseEngModel);
    getTo(j, "coordinatorUrl",    s.coordinatorUrl);
    getTo(j, "codingUrl",         s.codingUrl);
    getTo(j, "analysisUrl",       s.analysisUrl);
    getTo(j, "researchUrl",       s.researchUrl);
    getTo(j, "reverseEngUrl",     s.reverseEngUrl);
    return s;
}

std::vector<std::string> Settings::validationErrors() const {
    std::vector<std::string> errs;
    if (bridgePort <= 0 || bridgePort > 65535)
        errs.push_back("bridgePort must be 1-65535");
    if (!ollamaUrl.empty() && !validateUrl(ollamaUrl))
        errs.push_back("ollamaUrl must be a valid URL");
    if (maxIterations <= 0 || maxIterations > 1000)
        errs.push_back("maxIterations must be 1-1000");
    if (temperature < 0.0 || temperature > 2.0)
        errs.push_back("temperature must be 0.0-2.0");
    return errs;
}

bool Settings::save(const std::string& path) const {
    json j;
    j["ollamaUrl"]        = ollamaUrl;
    j["ollamaChatPath"]   = ollamaChatPath;
    j["model"]            = model;
    j["seleniumUrl"]      = seleniumUrl;
    j["gitServer"]        = gitServer;
    j["defaultWorkspace"] = defaultWorkspace;
    j["bridgePort"]       = bridgePort;
    j["rolesFile"]        = rolesFile;
    j["maxIterations"]    = maxIterations;
    j["temperature"]      = temperature;

    j["coordinatorModel"] = coordinatorModel;
    j["codingModel"]      = codingModel;
    j["analysisModel"]    = analysisModel;
    j["researchModel"]    = researchModel;
    j["reverseEngModel"]  = reverseEngModel;
    j["coordinatorUrl"]   = coordinatorUrl;
    j["codingUrl"]        = codingUrl;
    j["analysisUrl"]      = analysisUrl;
    j["researchUrl"]      = researchUrl;
    j["reverseEngUrl"]    = reverseEngUrl;

    std::ofstream f(path);
    if (!f) return false;
    f << j.dump(2);
    return true;
}

} // namespace omniforge
