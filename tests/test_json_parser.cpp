#include <gtest/gtest.h>
#include "core/JsonReActParser.h"

using namespace omniforge;

TEST(JsonReActParser, ParsesCleanObject) {
    auto a = JsonReActParser::parse(
        R"({"thought":"check files","action":"DirectoryTree","parameters":{"path":"."}})");
    ASSERT_TRUE(a.valid) << a.error;
    EXPECT_EQ(a.action, "DirectoryTree");
    EXPECT_EQ(a.thought, "check files");
    EXPECT_EQ(a.parameters.value("path", ""), ".");
}

TEST(JsonReActParser, ExtractsFromFencedBlock) {
    std::string raw =
        "Sure, here is my plan.\n```json\n"
        R"({"thought":"go","action":"TaskComplete","parameters":{"summary":"x"}})"
        "\n```\nDone.";
    auto a = JsonReActParser::parse(raw);
    ASSERT_TRUE(a.valid) << a.error;
    EXPECT_EQ(a.action, "TaskComplete");
}

TEST(JsonReActParser, HandlesBracesInsideStrings) {
    auto a = JsonReActParser::parse(
        R"({"thought":"use {curly} braces","action":"Execute","parameters":{"command":"echo {hi}"}})");
    ASSERT_TRUE(a.valid) << a.error;
    EXPECT_EQ(a.parameters.value("command", ""), "echo {hi}");
}

TEST(JsonReActParser, MissingActionIsInvalid) {
    auto a = JsonReActParser::parse(R"({"thought":"no action here"})");
    EXPECT_FALSE(a.valid);
    EXPECT_FALSE(a.error.empty());
}

TEST(JsonReActParser, NoJsonIsInvalid) {
    auto a = JsonReActParser::parse("I cannot help with that.");
    EXPECT_FALSE(a.valid);
}

TEST(JsonReActParser, DefaultsParametersToEmptyObject) {
    auto a = JsonReActParser::parse(R"({"action":"ListProcesses"})");
    ASSERT_TRUE(a.valid);
    EXPECT_TRUE(a.parameters.is_object());
    EXPECT_TRUE(a.parameters.empty());
}
