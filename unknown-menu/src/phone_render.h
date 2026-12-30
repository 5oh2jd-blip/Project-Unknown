// Project Unknown - phone app renderer.
// Draws the phone app as a clean fixed panel texture (premultiplied BGRA).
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

// Layout coordinates used while drawing the app.
constexpr int kW = 400;
constexpr int kH = 728;

// Output texture size (1.5x the layout for sharp text on screen).
constexpr int kPanelW = 600;
constexpr int kPanelH = 1092;

bool init(const wchar_t* crazePath, const wchar_t* valtyPath);

// Draws the fixed app panel into outBgra (kPanelW * kPanelH pixels,
// premultiplied BGRA uint32 0xAARRGGBB, ready for ViceHook textures).
void renderPanel(const PhoneRenderData& d, uint32_t* outBgra);

}  // namespace phoneui
