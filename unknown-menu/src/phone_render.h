// Project Unknown - phone app renderer.
// Draws the phone app into a flat RGBA image and warps it onto the phone
// screen quad from the in-game reference photo. No overlay transforms needed.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct PhoneRenderRow {
    int kind = 0;  // 0 category, 1 sub-page, 2 toggle, 3 choice, 4 action
    std::string name;
    std::string right;  // right-side text for category/sub-page/choice
    bool selected = false;
    bool enabled = true;
    bool toggleOn = false;
};

struct PhoneRenderData {
    int page = 0;  // 0 category list, 1 sub-page list, 2 items
    std::string title;
    std::string subtitle;
    std::vector<PhoneRenderRow> rows;
    std::string status;
    int statusAlpha = 0;  // 0 = no toast
    std::string version;
    uint32_t accent = 0xE53935u;     // 0xRRGGBB
    uint32_t accentDim = 0x8E1F1Cu;  // 0xRRGGBB
    bool textMode = false;
    std::string textBuf;
    bool padHints = false;
};

namespace phoneui {

constexpr int kW = 400;
constexpr int kH = 728;
constexpr int kTexW = 640;
constexpr int kTexH = 992;

// Fixed phone screen quad from the in-game reference photo (normalized window
// coordinates, 0..1). Order: top-left, top-right, bottom-right, bottom-left.
constexpr float kQuadTLX = 0.39981f, kQuadTLY = 0.16944f;
constexpr float kQuadTRX = 0.59575f, kQuadTRY = 0.18633f;
constexpr float kQuadBRX = 0.54231f, kQuadBRY = 0.83222f;
constexpr float kQuadBLX = 0.35450f, kQuadBLY = 0.78722f;
// Small outward margin (~1.5 px at 1600x900) so the app's edge covers the
// game screen edge exactly. Edge pixels outside the quad are clamped.
constexpr float kEdgeMargin = 0.0014f;
constexpr float kBBoxX = kQuadBLX - kEdgeMargin;
constexpr float kBBoxY = kQuadTLY - kEdgeMargin;
constexpr float kBBoxW = kQuadTRX - kQuadBLX + kEdgeMargin * 2.0f;
constexpr float kBBoxH = kQuadBRY - kQuadTLY + kEdgeMargin * 2.0f;

bool init(const wchar_t* crazePath, const wchar_t* valtyPath);

// Draws the phone app UI into out (kW * kH pixels, RGBA8, straight alpha).
void renderFlat(const PhoneRenderData& d, uint8_t* out);

// Warps the flat image onto the fixed quad inside a kTexW x kTexH texture
// (premultiplied BGRA uint32 0xAARRGGBB, ready for ViceHook textures).
void warpToTexture(const uint8_t* flatRgba, uint32_t* outBgra);

}  // namespace phoneui
