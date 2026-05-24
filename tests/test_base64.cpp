#include <gtest/gtest.h>
#include "llm/Base64.h"
#include "llm/ClipboardCapture.h"
#include <vector>

using namespace omniforge;

TEST(Base64, EmptyInput) {
    EXPECT_EQ(base64Encode({}), "");
}

TEST(Base64, SingleByte) {
    // 0x00 -> AA==
    EXPECT_EQ(base64Encode({0x00}), "AA==");
}

TEST(Base64, TwoBytes) {
    // 0x00 0x00 -> AAA=
    EXPECT_EQ(base64Encode({0x00, 0x00}), "AAA=");
}

TEST(Base64, ThreeBytes) {
    // "Man" -> "TWFu"
    std::vector<uint8_t> man = {'M', 'a', 'n'};
    EXPECT_EQ(base64Encode(man), "TWFu");
}

TEST(Base64, RoundTripKnownString) {
    // "Hello, World!" -> known base64
    std::string s = "Hello, World!";
    std::vector<uint8_t> v(s.begin(), s.end());
    EXPECT_EQ(base64Encode(v), "SGVsbG8sIFdvcmxkIQ==");
}

TEST(Base64, AllByteValues) {
    // Encode all 256 byte values. Output should be 344 chars with no whitespace.
    std::vector<uint8_t> all(256);
    for (int i = 0; i < 256; ++i) all[i] = (uint8_t)i;
    std::string enc = base64Encode(all);
    EXPECT_EQ(enc.size(), 344u);  // ceil(256/3)*4
    for (char c : enc)
        EXPECT_NE(std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=")
                      .find(c), std::string::npos);
}

TEST(Base64, MissingFilePath) {
    EXPECT_EQ(base64EncodeFile("Z:/nonexistent/file.png"), "");
}

TEST(Base64InlineImageMarker, DataUriPrefixExtracted) {
    // Simulate what OllamaClient does with clipboard inline images.
    std::string uri = "data:image/png;base64,SGVsbG8=";
    auto comma = uri.find(',');
    ASSERT_NE(comma, std::string::npos);
    EXPECT_EQ(uri.substr(comma + 1), "SGVsbG8=");
}
