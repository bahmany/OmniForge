#include "llm/ClipboardCapture.h"
#include "llm/Base64.h"

#include <windows.h>
#ifdef NOMINMAX
#undef NOMINMAX
#endif
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

namespace omniforge {

std::string base64EncodeBytes(const std::vector<uint8_t>& data) {
    return base64Encode(data);
}

static CLSID getPngClsid() {
    UINT num = 0, sz = 0;
    Gdiplus::GetImageEncodersSize(&num, &sz);
    std::vector<uint8_t> buf(sz);
    auto* codecs = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, sz, codecs);
    for (UINT i = 0; i < num; ++i)
        if (wcscmp(codecs[i].MimeType, L"image/png") == 0)
            return codecs[i].Clsid;
    return {};
}

std::string captureClipboardImageBase64() {
    if (!IsClipboardFormatAvailable(CF_BITMAP) &&
        !IsClipboardFormatAvailable(CF_DIB))
        return {};
    if (!OpenClipboard(nullptr)) return {};

    // Initialize GDI+ locally (token-based, safe to init/deinit per call).
    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartup(&token, &gsi, nullptr);

    std::string result;

    HBITMAP hbm = nullptr;
    if (IsClipboardFormatAvailable(CF_BITMAP)) {
        hbm = static_cast<HBITMAP>(GetClipboardData(CF_BITMAP));
    } else {
        // CF_DIB: create a compatible bitmap from the DIB data.
        HANDLE hDib = GetClipboardData(CF_DIB);
        if (hDib) {
            auto* bi = static_cast<BITMAPINFO*>(GlobalLock(hDib));
            if (bi) {
                HDC hdc = GetDC(nullptr);
                hbm = CreateCompatibleBitmap(hdc, bi->bmiHeader.biWidth,
                                             abs(bi->bmiHeader.biHeight));
                SetDIBits(hdc, hbm, 0, abs(bi->bmiHeader.biHeight),
                          reinterpret_cast<uint8_t*>(bi) + bi->bmiHeader.biSize,
                          bi, DIB_RGB_COLORS);
                ReleaseDC(nullptr, hdc);
                GlobalUnlock(hDib);
            }
        }
    }

    if (hbm) {
        Gdiplus::Bitmap bmp(hbm, nullptr);
        IStream* stream = nullptr;
        if (SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &stream))) {
            CLSID pngClsid = getPngClsid();
            if (bmp.Save(stream, &pngClsid) == Gdiplus::Ok) {
                HGLOBAL hg = nullptr;
                GetHGlobalFromStream(stream, &hg);
                SIZE_T sz = GlobalSize(hg);
                void* ptr = GlobalLock(hg);
                if (ptr && sz > 0) {
                    std::vector<uint8_t> bytes(static_cast<uint8_t*>(ptr),
                                              static_cast<uint8_t*>(ptr) + sz);
                    result = base64Encode(bytes);
                }
                GlobalUnlock(hg);
            }
            stream->Release();
        }
    }

    CloseClipboard();
    Gdiplus::GdiplusShutdown(token);
    return result;
}

} // namespace omniforge
