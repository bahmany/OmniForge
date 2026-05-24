#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace omniforge {

// Grabs the current image from the Windows clipboard (CF_BITMAP / CF_DIB) and
// encodes it as a base64 PNG string using GDI+. Returns empty string if the
// clipboard holds no image or GDI+ fails.
std::string captureClipboardImageBase64();

// Encode raw PNG/JPEG bytes (already in memory) to base64.
std::string base64EncodeBytes(const std::vector<uint8_t>& data);

} // namespace omniforge
