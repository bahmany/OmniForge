#include "core/Settings.h"
#include "core/RoleOrchestrator.h"
#include "core/AgentLoop.h"
#include "llm/OllamaClient.h"
#include "llm/MultiModelOrchestrator.h"
#include "tools/ToolRegistry.h"
#include "bridge/ObsidianBridge.h"
#include "gui/App.h"

#include <filesystem>
#include <cstdio>

using namespace omniforge;

static MultiModelOrchestrator buildOrchestrator(const Settings& s) {
    MultiModelOrchestrator mmo;
    // Each domain falls back to ollamaUrl if no specific URL is configured.
    auto url = [&](const std::string& specific) -> std::string {
        return specific.empty() ? s.ollamaUrl : specific;
    };
    mmo.addModel(Domain::Coordinator, {url(s.coordinatorUrl), s.coordinatorModel, s.temperature});
    mmo.addModel(Domain::Coding,      {url(s.codingUrl),      s.codingModel,      s.temperature});
    mmo.addModel(Domain::Analysis,    {url(s.analysisUrl),    s.analysisModel,    s.temperature});
    mmo.addModel(Domain::Research,    {url(s.researchUrl),    s.researchModel,    s.temperature});
    mmo.addModel(Domain::ReverseEng,  {url(s.reverseEngUrl),  s.reverseEngModel,  s.temperature});
    return mmo;
}

int main(int argc, char** argv) {
    std::string settingsPath = "config/settings.json";
    if (argc > 1) settingsPath = argv[1];

    Settings settings = Settings::load(settingsPath);
    std::error_code ec;
    std::filesystem::create_directories(settings.defaultWorkspace, ec);

    RoleOrchestrator roles;
    if (!roles.loadFromFile(settings.rolesFile))
        fprintf(stderr, "warning: could not load roles from %s\n",
                settings.rolesFile.c_str());

    OllamaClient llm(settings.ollamaUrl, settings.ollamaChatPath);
    llm.setModel(settings.model);
    llm.setTemperature(settings.temperature);

    auto tools = buildDefaultRegistry(settings.defaultWorkspace,
                                      settings.seleniumUrl, settings.gitServer);

    AgentLoop loop(&llm, tools.get(), &roles, settings.maxIterations);
    loop.start();

    // Multi-model orchestrator (used by the Obsidian bridge and available for
    // future agent modes that need cross-domain delegation).
    MultiModelOrchestrator mmo = buildOrchestrator(settings);

    ObsidianBridge bridge(&mmo, settings.model);
    bridge.start(settings.bridgePort);
    printf("Obsidian bridge on :%d  (POST /v1/messages)\n", settings.bridgePort);
    printf("  ingest -> %s (%s)\n", Domain::Research, settings.researchModel.c_str());
    printf("  query  -> coordinator (%s)\n", settings.coordinatorModel.c_str());
    printf("  lint   -> %s (%s)\n", Domain::Analysis, settings.analysisModel.c_str());
    printf("  save   -> coordinator (%s)\n", settings.coordinatorModel.c_str());

    App app(settings, &llm, tools.get(), &roles, &loop);
    int rc = app.run();

    bridge.stop();
    loop.stop();
    return rc;
}
