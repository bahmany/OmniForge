#include <gtest/gtest.h>
#include "tools/ToolRegistry.h"
#include "tools/ITool.h"

using namespace omniforge;

namespace {
// Mocked tool that echoes a parameter, used to validate dispatch + whitelist.
class MockEchoTool : public ITool {
public:
    std::string name() const override { return "MockEcho"; }
    std::string description() const override { return "echoes 'msg'"; }
    ToolResult execute(const nlohmann::json& p) override {
        return ToolResult::success("echo:" + p.value("msg", std::string()));
    }
};

class ThrowingTool : public ITool {
public:
    std::string name() const override { return "Boom"; }
    std::string description() const override { return "throws"; }
    ToolResult execute(const nlohmann::json&) override {
        throw std::runtime_error("kaboom");
    }
};
} // namespace

TEST(ToolDispatcher, DispatchesToMock) {
    ToolRegistry reg;
    reg.add(std::make_unique<MockEchoTool>());
    ASSERT_TRUE(reg.has("MockEcho"));
    auto r = reg.dispatch("MockEcho", {{"msg", "hi"}});
    EXPECT_TRUE(r.ok);
    EXPECT_EQ(r.output, "echo:hi");
}

TEST(ToolDispatcher, UnknownToolFails) {
    ToolRegistry reg;
    auto r = reg.dispatch("DoesNotExist", {});
    EXPECT_FALSE(r.ok);
}

TEST(ToolDispatcher, WhitelistBlocksDisallowed) {
    ToolRegistry reg;
    reg.add(std::make_unique<MockEchoTool>());
    auto blocked = reg.dispatch("MockEcho", {{"msg", "x"}}, {"OtherTool"});
    EXPECT_FALSE(blocked.ok);
    auto allowed = reg.dispatch("MockEcho", {{"msg", "x"}}, {"MockEcho"});
    EXPECT_TRUE(allowed.ok);
    auto wildcard = reg.dispatch("MockEcho", {{"msg", "x"}}, {"*"});
    EXPECT_TRUE(wildcard.ok);
}

TEST(ToolDispatcher, CatchesExceptions) {
    ToolRegistry reg;
    reg.add(std::make_unique<ThrowingTool>());
    auto r = reg.dispatch("Boom", {});
    EXPECT_FALSE(r.ok);
    EXPECT_NE(r.output.find("kaboom"), std::string::npos);
}

TEST(ToolDispatcher, DefaultRegistryHasCoreTools) {
    auto reg = buildDefaultRegistry("D:/ws", "http://192.168.1.89:4444",
                                    "http://192.168.1.20");
    EXPECT_TRUE(reg->has("ReadFile"));
    EXPECT_TRUE(reg->has("WriteFile"));
    EXPECT_TRUE(reg->has("DumpStaticAssets"));
    EXPECT_TRUE(reg->has("InternalWebInteract"));
    EXPECT_TRUE(reg->has("GitCloneLocal"));
    EXPECT_TRUE(reg->has("TaskComplete"));
}
