#include <gtest/gtest.h>
#include "llm/MultiModelOrchestrator.h"
#include "bridge/ObsidianBridge.h"

using namespace omniforge;

TEST(MultiModelOrchestrator, AddAndQuery) {
    MultiModelOrchestrator mmo;
    EXPECT_FALSE(mmo.hasModel(Domain::Coding));
    mmo.addModel(Domain::Coding, {"http://localhost:11434", "codellama:7b", 0.1});
    EXPECT_TRUE(mmo.hasModel(Domain::Coding));
}

TEST(MultiModelOrchestrator, OverwriteModel) {
    MultiModelOrchestrator mmo;
    mmo.addModel(Domain::Analysis, {"http://a:11434", "m1", 0.3});
    mmo.addModel(Domain::Analysis, {"http://b:11434", "m2", 0.5});
    EXPECT_TRUE(mmo.hasModel(Domain::Analysis)); // still present after overwrite
}

TEST(ObsidianBridge, DetectQueryByDefault) {
    EXPECT_EQ(ObsidianBridge::detectOperation(
                  R"({"messages":[{"role":"user","content":"what is X?"}]})"),
              ObsidianOp::Query);
}

TEST(ObsidianBridge, DetectIngestByKeyword) {
    EXPECT_EQ(ObsidianBridge::detectOperation(
                  R"({"messages":[{"role":"user","content":"ingest this document"}]})"),
              ObsidianOp::Ingest);
}

TEST(ObsidianBridge, DetectLintByKeyword) {
    EXPECT_EQ(ObsidianBridge::detectOperation(
                  R"({"messages":[{"role":"user","content":"lint the vault"}]})"),
              ObsidianOp::Lint);
}

TEST(ObsidianBridge, DetectSaveByKeyword) {
    EXPECT_EQ(ObsidianBridge::detectOperation(
                  R"({"messages":[{"role":"user","content":"save note to wiki"}]})"),
              ObsidianOp::Save);
}

TEST(ObsidianBridge, DetectByExplicitField) {
    EXPECT_EQ(ObsidianBridge::detectOperation(
                  R"({"omniforge_op":"lint","messages":[]})"),
              ObsidianOp::Lint);
    EXPECT_EQ(ObsidianBridge::detectOperation(
                  R"({"omniforge_op":"ingest","messages":[]})"),
              ObsidianOp::Ingest);
}
