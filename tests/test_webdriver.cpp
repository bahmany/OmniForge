#include <gtest/gtest.h>
#include "tools/NetworkTools.h"
#include "bridge/ObsidianBridge.h"
#include <nlohmann/json.hpp>

using namespace omniforge;
using nlohmann::json;

TEST(WebDriverUrl, SplitsOriginAndPath) {
    std::string origin, path;
    splitUrl("http://192.168.1.89:4444/session/abc/element", origin, path);
    EXPECT_EQ(origin, "http://192.168.1.89:4444");
    EXPECT_EQ(path, "/session/abc/element");
}

TEST(WebDriverUrl, DefaultsPathWhenAbsent) {
    std::string origin, path;
    splitUrl("http://nexus.internal", origin, path);
    EXPECT_EQ(origin, "http://nexus.internal");
    EXPECT_EQ(path, "/");
}

TEST(WebDriverTool, MissingVerbFails) {
    InternalWebInteractTool tool("http://127.0.0.1:4444");
    auto r = tool.execute(json::object());
    EXPECT_FALSE(r.ok);
}

TEST(ObsidianBridge, AnthropicToOllamaTranslation) {
    std::string body = R"({
        "model":"claude-3",
        "system":"be terse",
        "messages":[
            {"role":"user","content":[{"type":"text","text":"hello"}]},
            {"role":"assistant","content":"hi"}
        ]
    })";
    std::string model;
    std::string out = ObsidianBridge::anthropicToOllama(body, model);
    EXPECT_EQ(model, "claude-3");
    json j = json::parse(out);
    ASSERT_EQ(j.size(), 3u);
    EXPECT_EQ(j[0]["role"], "system");
    EXPECT_EQ(j[0]["content"], "be terse");
    EXPECT_EQ(j[1]["role"], "user");
    EXPECT_EQ(j[1]["content"], "hello");
    EXPECT_EQ(j[2]["content"], "hi");
}

TEST(ObsidianBridge, WrapsResponseAsAnthropic) {
    std::string out = ObsidianBridge::ollamaTextToAnthropic("the answer", "m1");
    json j = json::parse(out);
    EXPECT_EQ(j["type"], "message");
    EXPECT_EQ(j["role"], "assistant");
    EXPECT_EQ(j["model"], "m1");
    ASSERT_TRUE(j["content"].is_array());
    EXPECT_EQ(j["content"][0]["type"], "text");
    EXPECT_EQ(j["content"][0]["text"], "the answer");
}
