#include <gtest/gtest.h>
#include "core/RoleOrchestrator.h"

using namespace omniforge;

static const char* kRoles = R"({
  "activeRole": "A",
  "roles": [
    {"name":"A","model":"m1","temperature":0.1,"systemPrompt":"pa","allowedTools":["ReadFile","TaskComplete"]},
    {"name":"B","model":"m2","temperature":0.5,"systemPrompt":"pb","allowedTools":["*"]}
  ]
})";

TEST(RoleOrchestrator, LoadsRoles) {
    RoleOrchestrator ro;
    ASSERT_TRUE(ro.loadFromString(kRoles));
    EXPECT_EQ(ro.roles().size(), 2u);
    EXPECT_EQ(ro.activeName(), "A");
}

TEST(RoleOrchestrator, ActiveReturnsCorrectRole) {
    RoleOrchestrator ro;
    ASSERT_TRUE(ro.loadFromString(kRoles));
    const Role* a = ro.active();
    ASSERT_NE(a, nullptr);
    EXPECT_EQ(a->model, "m1");
    EXPECT_NEAR(a->temperature, 0.1, 1e-9);
    EXPECT_EQ(a->allowedTools.size(), 2u);
}

TEST(RoleOrchestrator, HotSwapActive) {
    RoleOrchestrator ro;
    ASSERT_TRUE(ro.loadFromString(kRoles));
    EXPECT_TRUE(ro.setActive("B"));
    ASSERT_NE(ro.active(), nullptr);
    EXPECT_EQ(ro.active()->name, "B");
    EXPECT_FALSE(ro.setActive("Nope"));
    EXPECT_EQ(ro.active()->name, "B"); // unchanged on failure
}

TEST(RoleOrchestrator, RejectsMalformed) {
    RoleOrchestrator ro;
    EXPECT_FALSE(ro.loadFromString("{ not json"));
    EXPECT_FALSE(ro.loadFromString(R"({"roles":[]})"));
}
