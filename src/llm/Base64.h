#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace omniforge {

std::string base64Encode(const std::vector<uint8_t>& data);
std::string base64EncodeFile(const std::string& path); // empty on failure

} // namespace omniforge
