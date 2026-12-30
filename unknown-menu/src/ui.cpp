// Project Unknown - drawing code. Uses only the ViceHook overlay calls.
// Coordinates are 0..1 of the window: x and width of the width, y and height
// of the height. Colours are 0xRRGGBBAA.
#include "menu.h"
#include "version.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include "main.h"

extern float g_uiOffX;
extern float g_uiOffY;
extern int g_uiSizeIndex;
extern int g_uiThemeIndex;
extern int g_uiTransparencyIndex;
extern int g_uiCustomR, g_uiCustomG, g_uiCustomB;
extern int g_inputKind;
extern bool g_textMode;
extern char g_textBuf[64];
extern int g_textLen;

namespace ui {
namespace {

int g_font = 0;       // menu font (Valty Demo) from createFont, 0 = default
int g_logoFont = 0;   // logo font (Craze) from createFont, 0 = default
int g_bg = -1;        // menu background picture (background.png), -1 = none
float g_aspect = 16.0f / 9.0f;
char g_notice[200] = {};       // big centred message (update results)
ULONGLONG g_noticeUntil = 0;  // tick count when g_notice fades out

// Dark grey background with an accent theme color.
constexpr uint32_t C_PANEL = 0x121212D8;
constexpr uint32_t C_HEADER = 0x171717FA;
constexpr uint32_t C_ROW_SEL = 0x2A2A2AD0;
constexpr uint32_t C_TEXT = 0xF2F2F2FF;
constexpr uint32_t C_ITEM = 0xD2D2D2FF;
constexpr uint32_t C_DIM = 0x9A9A9AFF;
constexpr uint32_t C_MUTED = 0x5E5E5EFF;
constexpr uint32_t C_LINE = 0x2E2E2EFF;

struct Theme {
    uint32_t accent;
    uint32_t accentDim;
};
const Theme kThemes[] = {{0xE53935FF, 0x8E1F1CFF}, {0x2F7BFFFF, 0x1B3F8CFF}, {0x2ECC71FF, 0x176B3AFF},
                         {0xA855F7FF, 0x5B2A8AFF}, {0xFF8A1FFF, 0x8A470DFF}, {0x22D3EEFF, 0x116B7AFF},
                         {0xF2C14EFF, 0x8A6A1CFF}, {0xFF6FB5FF, 0x8F335CFF}, {0x14B8A6FF, 0x0B5F58FF},
                         {0x6366F1FF, 0x35378AFF}, {0x9BE03AFF, 0x4C7020FF}, {0xFF2BD6FF, 0x8A126FFF},
                         {0x38BDF8FF, 0x1B5F80FF}, {0xFF5C8AFF, 0x8A2445FF}, {0xF5F5F5FF, 0x8A8A8AFF}};
constexpr int kThemePresets = static_cast<int>(sizeof(kThemes) / sizeof(kThemes[0]));
constexpr int kThemeCount = kThemePresets + 1;  // last entry is Custom
const float kScales[] = {0.97f, 1.10f, 1.21f, 1.34f};
constexpr int kSizeCount = static_cast<int>(sizeof(kScales) / sizeof(kScales[0]));

// Base layout at Medium size.
constexpr float PX = 0.050f;
constexpr float PY = 0.110f;
constexpr float PW = 0.157f;
constexpr float PH = 0.444f;
// Inner opening of the ornate frame in background.png (628 x 1000):
// the frame line is at x 52..576 and y 66..934.
constexpr float FRAME_L = 0.0828f;
constexpr float FRAME_R = 0.0828f;
constexpr float FRAME_T = 0.0660f;
constexpr float FRAME_B = 0.0660f;
constexpr int MAX_ITEM_ROWS = 13;

// Time based tweens so animations run at the same speed on any frame rate.
struct Tween {
    float from = 0.0f, cur = 0.0f, to = 0.0f;
    ULONGLONG start = 0;
    int dur = 0;
};

void snapTween(Tween& t, float v) {
    t.from = t.cur = t.to = v;
    t.start = 0;
    t.dur = 0;
}

void setTween(Tween& t, float v, ULONGLONG now, int ms = 150) {
    if (std::fabs(v - t.to) < 0.000001f) return;
    t.from = t.cur;
    t.to = v;
    t.start = now;
    t.dur = ms;
}

float stepTween(Tween& t, ULONGLONG now) {
    if (t.dur <= 0) {
        t.cur = t.to;
        return t.cur;
    }
    float k = static_cast<float>(now - t.start) / static_cast<float>(t.dur);
    if (k >= 1.0f) {
        t.cur = t.to;
        t.dur = 0;
        return t.cur;
    }
    if (k < 0.0f) k = 0.0f;
    const float inv = 1.0f - k;
    const float e = 1.0f - inv * inv * inv;  // ease out cubic
    t.cur = t.from + (t.to - t.from) * e;
    return t.cur;
}

struct Anim {
    Tween slide, open;
    float selY = 0.0f;    // smooth highlight position (y units)
    float row = 0.0f;     // smooth list cursor (row units)
    float scroll = 0.0f;  // smooth scroll position (row units), same follow rate as row
    ULONGLONG lastFrame = 0;
    int scope = -1;
    int depth = 0;
    int dir = 1;
    bool wasOpen = false;
};
Anim g_anim;

std::string toUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], n, nullptr, nullptr);
    return out;
}

void text(const char* s, float x, float y, float size, uint32_t color, int align) {
    drawTextFont(s, x, y, size, color, align, g_font);
}

void logoText(const char* s, float x, float y, float size, uint32_t color, int align) {
    drawTextFont(s, x, y, size, color, align, g_logoFont);
}

// Shrinks the text size when the string is wider than maxW (fraction of width).
float fitSizeFont(const char* s, float size, float maxW, int font) {
    if (!s || !*s) return size;
    const float w = getTextWidthFont(s, size, font);
    if (w > maxW && w > 0.0f) size *= maxW / w;
    return size;
}

float fitSize(const char* s, float size, float maxW) { return fitSizeFont(s, size, maxW, g_font); }

void textFit(const char* s, float x, float y, float size, float maxW, uint32_t color, int align) {
    text(s, x, y, fitSize(s, size, maxW), color, align);
}

void logoFit(const char* s, float x, float y, float size, float maxW, uint32_t color, int align) {
    logoText(s, x, y, fitSizeFont(s, size, maxW, g_logoFont), color, align);
}

// ---- Footer button icons ---------------------------------------------------
enum class IconType { Key, Up, Down, Left, Right, Dpad, FaceOk, FaceBack };
struct IconSpec {
    IconType type;
    const char* label;
};

float textWidthMenu(const char* s, float size) { return getTextWidthFont(s, size, g_font); }

float badgeWidthKey(const char* label, float S, float h, float ts) {
    float w = textWidthMenu(label, ts) + 0.0050f * S;
    const float minW = h / g_aspect;
    if (w < minW) w = minW;
    return w;
}

void badgeBox(float x, float y, float w, float h, uint32_t accent) {
    drawRect(x, y, w, h, 0x1E1E1EE6);
    const uint32_t edge = (accent & 0xFFFFFF00u) | 0xAA;
    const float t = 0.0005f;
    drawRect(x, y, w, t, edge);
    drawRect(x, y + h - t, w, t, edge);
    drawRect(x, y, t, h, edge);
    drawRect(x + w - t, y, t, h, edge);
}

void drawCircle(float cx, float cy, float rx, float ry, uint32_t color) {
    float pts[40];
    for (int i = 0; i < 20; ++i) {
        const float a = 6.2831853f * static_cast<float>(i) / 20.0f;
        pts[i * 2] = cx + std::cos(a) * rx;
        pts[i * 2 + 1] = cy + std::sin(a) * ry;
    }
    drawPoly(pts, 20, color);
}

void drawRing(float cx, float cy, float rx, float ry, float width, uint32_t color) {
    for (int i = 0; i < 20; ++i) {
        const float a0 = 6.2831853f * static_cast<float>(i) / 20.0f;
        const float a1 = 6.2831853f * static_cast<float>(i + 1) / 20.0f;
        drawLine(cx + std::cos(a0) * rx, cy + std::sin(a0) * ry, cx + std::cos(a1) * rx, cy + std::sin(a1) * ry,
                 width, color);
    }
}

// Filled rounded rectangle. x, y, w, h are window fractions; r is a height fraction.
void drawRoundRect(float x, float y, float w, float h, float r, uint32_t color) {
    if (w <= 0.0f || h <= 0.0f) return;
    if (r <= 0.0f) {
        drawRect(x, y, w, h, color);
        return;
    }
    float rx = r / g_aspect;
    float ry = r;
    if (rx > w * 0.5f) {
        rx = w * 0.5f;
        ry = rx * g_aspect;
    }
    if (ry > h * 0.5f) {
        ry = h * 0.5f;
        rx = ry / g_aspect;
    }
    float pts[64];
    int n = 0;
    const int seg = 6;
    const float cx[4] = {x + rx, x + w - rx, x + w - rx, x + rx};
    const float cy[4] = {y + ry, y + ry, y + h - ry, y + h - ry};
    const float a0[4] = {3.14159265f, 4.71238898f, 0.0f, 1.57079633f};
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i <= seg; ++i) {
            const float a = a0[c] + 1.57079633f * static_cast<float>(i) / static_cast<float>(seg);
            pts[n * 2] = cx[c] + std::cos(a) * rx;
            pts[n * 2 + 1] = cy[c] + std::sin(a) * ry;
            ++n;
        }
    }
    drawPoly(pts, n, color);
}

float iconWidth(const IconSpec& ic, float S, float h, float ts) {
    if (ic.type == IconType::Key) return badgeWidthKey(ic.label, S, h, ts);
    return h / g_aspect;
}

float drawIcon(const IconSpec& ic, float x, float y, float S, float h, float ts, uint32_t accent, int inputKind) {
    if (ic.type == IconType::Key) {
        const float w = badgeWidthKey(ic.label, S, h, ts);
        badgeBox(x, y, w, h, accent);
        text(ic.label, x + w * 0.5f, y + (h - ts) * 0.5f - 0.0004f * S, ts, C_TEXT, 1);
        return w;
    }
    const float w = h / g_aspect;
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    if (ic.type == IconType::Up || ic.type == IconType::Down || ic.type == IconType::Left ||
        ic.type == IconType::Right) {
        badgeBox(x, y, w, h, accent);
        const float ax = (h * 0.26f) / g_aspect, ay = h * 0.26f;
        float tri[6];
        if (ic.type == IconType::Up) {
            tri[0] = cx; tri[1] = cy - ay; tri[2] = cx - ax; tri[3] = cy + ay; tri[4] = cx + ax; tri[5] = cy + ay;
        } else if (ic.type == IconType::Down) {
            tri[0] = cx; tri[1] = cy + ay; tri[2] = cx - ax; tri[3] = cy - ay; tri[4] = cx + ax; tri[5] = cy - ay;
        } else if (ic.type == IconType::Left) {
            const float axy = ax * g_aspect, ayy = ay * g_aspect;  // pixel-square in y units
            tri[0] = cx - axy; tri[1] = cy; tri[2] = cx + axy; tri[3] = cy - ayy; tri[4] = cx + axy; tri[5] = cy + ayy;
        } else {
            const float axy = ax * g_aspect, ayy = ay * g_aspect;
            tri[0] = cx + axy; tri[1] = cy; tri[2] = cx - axy; tri[3] = cy - ayy; tri[4] = cx - axy; tri[5] = cy + ayy;
        }
        drawPoly(tri, 3, C_TEXT);
        return w;
    }
    if (ic.type == IconType::Dpad) {
        badgeBox(x, y, w, h, accent);
        const float armX = w * 0.32f, armY = h * 0.32f;
        const float thX = w * 0.15f, thY = h * 0.15f;
        drawRect(cx - armX, cy - thY * 0.5f, armX * 2.0f, thY, C_TEXT);
        drawRect(cx - thX * 0.5f, cy - armY, thX, armY * 2.0f, C_TEXT);
        return w;
    }
    if (inputKind == 1) {
        // Xbox: A green, B red.
        const bool ok = ic.type == IconType::FaceOk;
        drawCircle(cx, cy, w * 0.46f, h * 0.46f, ok ? 0x4CAF50FF : 0xD94040FF);
        const char* lbl = ok ? "A" : "B";
        const float lts = h * 0.62f;
        text(lbl, cx, y + (h - lts) * 0.5f - 0.0004f * S, lts, 0xFFFFFFFF, 1);
        return w;
    }
    // PlayStation: cross (confirm), circle (back).
    drawCircle(cx, cy, w * 0.46f, h * 0.46f, 0x222222F0);
    drawRing(cx, cy, w * 0.46f, h * 0.46f, 0.0008f * S, (accent & 0xFFFFFF00u) | 0xCC);
    const float rx = w * 0.20f, ry = h * 0.20f;
    if (ic.type == IconType::FaceOk) {
        drawLine(cx - rx, cy - ry, cx + rx, cy + ry, 0.0016f * S, 0xFFFFFFFF);
        drawLine(cx - rx, cy + ry, cx + rx, cy - ry, 0.0016f * S, 0xFFFFFFFF);
    } else {
        drawRing(cx, cy, rx, ry, 0.0016f * S, 0xFFFFFFFF);
    }
    return w;
}

uint32_t withAlpha(uint32_t color, uint32_t alpha) {
    return (color & 0xFFFFFF00u) | (((color & 0xFFu) * alpha) / 255u);
}

// Splits a long notice into two lines: after the first '!', '.' or ',' when there is one, else at a space near the middle.
void splitNotice(const char* s, char* a, size_t an, char* b, size_t bn) {
    a[0] = '\0';
    b[0] = '\0';
    if (!s || !*s) return;
    const size_t len = std::strlen(s);
    if (len <= 26) {
        std::snprintf(a, an, "%s", s);
        return;
    }
    size_t split = 0;
    for (size_t i = 1; i + 1 < len; ++i) {
        if ((s[i] == '!' || s[i] == '.' || s[i] == ',') && s[i + 1] == ' ') {
            split = i + 1;
            break;
        }
    }
    if (!split) {
        size_t best = 0, bestDist = len + 1;
        for (size_t i = 1; i + 1 < len; ++i) {
            if (s[i] == ' ') {
                const size_t d = i > len / 2 ? i - len / 2 : len / 2 - i;
                if (d < bestDist) {
                    bestDist = d;
                    best = i;
                }
            }
        }
        split = best;
    }
    if (!split) {
        std::snprintf(a, an, "%s", s);
        return;
    }
    size_t l1 = split;
    while (l1 > 0 && s[l1 - 1] == ' ') --l1;
    if (l1 >= an) l1 = an - 1;
    std::memcpy(a, s, l1);
    a[l1] = '\0';
    const char* rest = s + split;
    while (*rest == ' ') ++rest;
    std::snprintf(b, bn, "%s", rest);
}

// Big message across the middle of the screen. Drawn while the menu is open or closed.
void drawNotice(uint32_t accent, ULONGLONG now) {
    if (!g_notice[0]) return;
    if (now >= g_noticeUntil) {
        g_notice[0] = '\0';
        return;
    }
    const float left = static_cast<float>(g_noticeUntil - now) / 1000.0f;
    uint32_t alpha = 255;
    if (left < 0.6f) {
        alpha = static_cast<uint32_t>((left / 0.6f) * 255.0f);
        if (alpha < 16) alpha = 16;
    }
    char l1[120] = {}, l2[120] = {};
    splitNotice(g_notice, l1, sizeof(l1), l2, sizeof(l2));
    const bool two = l2[0] != '\0';
    const float w = 0.86f;
    const float h = two ? 0.180f : 0.130f;
    const float x = 0.5f - w * 0.5f;
    const float y = 0.5f - h * 0.5f;
    drawRect(x, y, w, h, withAlpha(0x0B0B0BF0u, alpha));
    const uint32_t edge = withAlpha(accent, alpha);
    const float t = 0.0022f;
    drawRect(x, y, w, t, edge);
    drawRect(x, y + h - t, w, t, edge);
    drawRect(x, y, t, h, edge);
    drawRect(x + w - t, y, t, h, edge);
    drawRect(x + t, y + t, w - 2.0f * t, 0.0007f, withAlpha(accent, alpha / 3));
    drawRect(x + t, y + h - t - 0.0007f, w - 2.0f * t, 0.0007f, withAlpha(accent, alpha / 3));
    logoFit("PROJECT UNKNOWN", 0.5f, y + (two ? 0.012f : 0.014f), 0.016f, w * 0.5f, edge, 1);
    const uint32_t textCol = withAlpha(0xF2F2F2FFu, alpha);
    if (two) {
        textFit(l1, 0.5f, y + 0.048f, 0.038f, w - 0.07f, textCol, 1);
        textFit(l2, 0.5f, y + 0.103f, 0.026f, w - 0.07f, withAlpha(0xE0E0E0FFu, alpha), 1);
    } else {
        textFit(l1, 0.5f, y + 0.050f, 0.044f, w - 0.07f, textCol, 1);
    }
}

// Custom "PU" logo for the phone menu: a rounded badge with the letters in the
// Craze font. It uses the menu accent color, so it follows the chosen theme
// (including a custom color).
void drawPuLogo(float x, float y, float h, uint32_t accent, uint32_t accentDim) {
    const float w = (h * 1.16f) / g_aspect;
    const float cx = x + w * 0.5f;
    const float cy = y + h * 0.5f;
    const float r = h * 0.25f;
    // Soft glow, accent frame and dark tile.
    drawRoundRect(x - w * 0.055f, y - h * 0.060f, w * 1.11f, h * 1.12f, r * 1.18f, withAlpha(accent, 0x22));
    drawRoundRect(x - w * 0.025f, y - h * 0.028f, w * 1.05f, h * 1.056f, r * 1.09f, withAlpha(accent, 0x38));
    drawRoundRect(x, y, w, h, r, accent);
    const float bx = (h * 0.045f) / g_aspect;
    const float by = h * 0.045f;
    drawRoundRect(x + bx, y + by, w - bx * 2.0f, h - by * 2.0f, r * 0.86f, 0x12121AF8);
    // Small accent bars beside the letters.
    const float barW = (h * 0.032f) / g_aspect;
    drawRoundRect(x + w * 0.072f, y + h * 0.27f, barW, h * 0.46f, h * 0.016f, withAlpha(accent, 0x66));
    drawRoundRect(x + w * 0.928f - barW, y + h * 0.27f, barW, h * 0.46f, h * 0.016f, withAlpha(accent, 0x66));
    // PU in the Craze font.
    const char* txt = "PU";
    float ts = h * 0.60f;
    const float maxW = w * 0.68f;
    const float tw = getTextWidthFont(txt, ts, g_logoFont);
    if (tw > maxW && tw > 0.0f) ts *= maxW / tw;
    const float ty = cy - ts * 0.47f - 0.0004f;
    logoText(txt, cx + 0.0008f, ty + 0.0009f, ts, withAlpha(accentDim, 0xD8), 1);
    logoText(txt, cx, ty, ts, accent, 1);
    // Short underline bar.
    const float underW = w * 0.34f, underH = h * 0.036f;
    drawRoundRect(cx - underW * 0.5f, y + h * 0.755f, underW, underH, underH * 0.5f, accentDim);
}

// Phone app screen drawn over the game phone's own screen rectangle. It shows
// the same MenuState and menu list as the F2 panel, so both always match.
void drawPhone(const std::vector<MenuCategory>& cats, MenuState& st, const char* status, float statusAge,
               uint32_t accent, uint32_t accentDim, bool active, float rx, float ry, float rw, float rh,
               bool calib) {
    if (cats.empty()) return;
    if (st.cat < 0 || st.cat >= static_cast<int>(cats.size())) st.cat = 0;
    if (st.page < 0 || st.page > 2) st.page = 0;

    float px = rx, py = ry, pw = rw, ph = rh;
    if (!(pw > 0.05f) || !(ph > 0.15f)) {
        px = 0.775f; py = 0.445f; pw = 0.175f; ph = 0.485f;
    }

    const float pad = ph * 0.055f;
    const float padX = pad / g_aspect;
    const float rowX = px + padX;
    const float rowW = pw - padX * 2.0f;
    const float centerX = px + pw * 0.5f;
    if (rowW <= 0.02f) return;

    clipBegin(px, py, pw, ph);

    // App screen backdrop with rounded corners to sit inside the phone glass.
    drawRoundRect(px, py, pw, ph, ph * 0.042f, 0x08080CFAu);
    drawRect(px + pw * 0.12f, py + 0.0012f, pw * 0.76f, 0.0010f, withAlpha(accent, 0x66));

    // Status row: version on the left, battery on the right.
    const float statusY = py + ph * 0.034f;
    const float statusSize = ph * 0.024f;
    char ver[48];
    std::snprintf(ver, sizeof(ver), "PU %s", PU_VERSION);
    textFit(ver, rowX, statusY, statusSize, rowW * 0.50f, C_DIM, 0);
    const float batH = ph * 0.018f;
    const float batW = (batH * 2.1f) / g_aspect;
    const float batX = rowX + rowW - batW;
    const float batY = statusY + (statusSize - batH) * 0.5f;
    drawRect(batX, batY, batW, batH, withAlpha(accent, 0xD8));
    const float bt = ph * 0.004f;
    drawRect(batX + bt / g_aspect, batY + bt, batW - 2.0f * bt / g_aspect, batH - 2.0f * bt, 0x08080CFF);
    drawRect(batX + bt * 2.2f / g_aspect, batY + bt * 2.2f, (batW - 4.4f * bt / g_aspect) * 0.72f,
             batH - 4.4f * bt, accent);

    const MenuCategory& cat = cats[st.cat];
    const bool hasPages = !cat.pages.empty();
    int sub = hasPages ? st.subSel[st.cat] : 0;
    if (hasPages) {
        if (sub < 0 || sub >= static_cast<int>(cat.pages.size())) {
            sub = 0;
            st.subSel[st.cat] = 0;
        }
    }

    // App header: PU logo badge on the left, title and subtitle on the right.
    const float headerTop = py + ph * 0.066f;
    const float logoH = ph * 0.080f;
    const float logoW = (logoH * 1.16f) / g_aspect;
    drawPuLogo(rowX, headerTop, logoH, accent, accentDim);
    const float textX = rowX + logoW + (ph * 0.030f) / g_aspect;
    const float textMaxW = rowX + rowW - textX;
    const float titleY = headerTop + ph * 0.006f;
    const float subY = titleY + ph * 0.034f;
    const float divY = py + ph * 0.158f;
    char title[96] = {}, subtitle[96] = {};
    if (st.page == 0) {
        logoFit("PROJECT UNKNOWN", textX, titleY, ph * 0.038f, textMaxW, accent, 0);
        std::snprintf(subtitle, sizeof(subtitle), "COMPLETE MENU");
    } else if (st.page == 1) {
        std::snprintf(title, sizeof(title), "%s", cat.name);
        textFit(title, textX, titleY, ph * 0.038f, textMaxW, C_TEXT, 0);
        std::snprintf(subtitle, sizeof(subtitle), "PAGES");
    } else {
        if (hasPages) {
            std::snprintf(title, sizeof(title), "%s", cat.pages[sub].name);
            std::snprintf(subtitle, sizeof(subtitle), "%s", cat.name);
        } else {
            std::snprintf(title, sizeof(title), "%s", cat.name);
            std::snprintf(subtitle, sizeof(subtitle), "FEATURES");
        }
        textFit(title, textX, titleY, ph * 0.038f, textMaxW, C_TEXT, 0);
    }
    textFit(subtitle, textX, subY, ph * 0.022f, textMaxW, accent, 0);
    drawRect(rowX, divY, rowW, 0.0006f, withAlpha(accentDim, 0xCC));

    const float footerTop = py + ph * 0.885f;
    const float contentTop = divY + ph * 0.016f;
    const float contentBottom = footerTop - ph * 0.012f;
    const float contentH = contentBottom - contentTop;
    const float selBarW = (ph * 0.012f) / g_aspect;

    if (contentH > 0.0f) {
        if (st.page == 0) {
            // Category cards with a letter tile.
            const int count = static_cast<int>(cats.size());
            const float rowH = contentH / 8.0f;
            const float rowBox = rowH * 0.86f;
            const int cap = std::max(1, static_cast<int>(contentH / rowH));
            int first = 0;
            if (count > cap) {
                first = st.cat - cap / 2;
                if (first < 0) first = 0;
                if (first > count - cap) first = count - cap;
            }
            for (int idx = first; idx < count; ++idx) {
                const float y = contentTop + static_cast<float>(idx - first) * rowH;
                if (y + rowBox > contentBottom + 0.002f) break;
                const bool selected = (idx == st.cat);
                if (selected) {
                    drawRoundRect(rowX, y, rowW, rowBox, rowBox * 0.30f, withAlpha(accent, 0x3C));
                    drawRoundRect(rowX, y, selBarW, rowBox, rowBox * 0.30f, accent);
                }
                const float iconH = rowBox * 0.66f;
                const float iconW = iconH / g_aspect;
                const float iconX = rowX + rowW * 0.050f;
                const float iconY = y + (rowBox - iconH) * 0.5f;
                drawRoundRect(iconX, iconY, iconW, iconH, iconH * 0.25f, selected ? accent : withAlpha(accentDim, 0xE8));
                char letter[2] = {cats[idx].name[0], '\0'};
                const float lsize = iconH * 0.62f;
                text(letter, iconX + iconW * 0.5f, iconY + (iconH - lsize) * 0.5f - 0.0003f, lsize, 0xFFFFFFFF, 1);
                const float ts = ph * 0.030f;
                const float tx = iconX + iconW + rowW * 0.038f;
                const float maxW = rowX + rowW - tx - rowW * 0.12f;
                const float ty = y + (rowBox - ts) * 0.5f - 0.0004f;
                textFit(cats[idx].name, tx, ty, ts, maxW, selected ? C_TEXT : C_ITEM, 0);
                char cnt[24];
                if (std::strcmp(cats[idx].name, "CREDITS") == 0) std::snprintf(cnt, sizeof(cnt), ">");
                else if (!cats[idx].pages.empty()) std::snprintf(cnt, sizeof(cnt), "%d", static_cast<int>(cats[idx].pages.size()));
                else std::snprintf(cnt, sizeof(cnt), "%d", static_cast<int>(cats[idx].items.size()));
                text(cnt, rowX + rowW - rowW * 0.045f, ty + ph * 0.002f, ph * 0.024f, selected ? accent : C_MUTED, 2);
            }
        } else if (st.page == 1) {
            // Sub-page rows.
            const int count = static_cast<int>(cat.pages.size());
            const float rowH = contentH / 9.0f;
            const float rowBox = rowH * 0.85f;
            const int cap = std::max(1, static_cast<int>(contentH / rowH));
            int& sel = st.subSel[st.cat];
            if (sel < 0 || sel >= count) sel = 0;
            int first = 0;
            if (count > cap) {
                first = sel - cap / 2;
                if (first < 0) first = 0;
                if (first > count - cap) first = count - cap;
            }
            const float ts = ph * 0.029f;
            for (int idx = first; idx < count; ++idx) {
                const float y = contentTop + static_cast<float>(idx - first) * rowH;
                if (y + rowBox > contentBottom + 0.002f) break;
                const bool selected = (idx == sel);
                if (selected) {
                    drawRoundRect(rowX, y, rowW, rowBox, rowBox * 0.30f, withAlpha(accent, 0x3C));
                    drawRoundRect(rowX, y, selBarW, rowBox, rowBox * 0.30f, accent);
                }
                const float tx = rowX + rowW * 0.055f;
                const float ty = y + (rowBox - ts) * 0.5f - 0.0004f;
                char cnt[32];
                std::snprintf(cnt, sizeof(cnt), "%d >", static_cast<int>(cat.pages[idx].items.size()));
                const float cntSize = ts * 0.82f;
                const float cntW = getTextWidthFont(cnt, cntSize, g_font);
                textFit(cat.pages[idx].name, tx, ty, ts, rowW - (tx - rowX) - cntW - rowW * 0.10f,
                        selected ? C_TEXT : C_ITEM, 0);
                text(cnt, rowX + rowW - rowW * 0.042f, ty + ts * 0.10f, cntSize, selected ? accent : C_MUTED, 2);
            }
        } else {
            // Item rows.
            const std::vector<MenuItem>* items = nullptr;
            int* selPtr = nullptr;
            if (hasPages) {
                items = &cat.pages[sub].items;
                selPtr = &st.subItem[st.cat][sub];
            } else {
                items = &cat.items;
                selPtr = &st.item[st.cat];
            }
            const int count = items ? static_cast<int>(items->size()) : 0;
            if (count > 0) {
                int& sel = *selPtr;
                if (sel < 0) sel = 0;
                if (sel >= count) sel = count - 1;
                const float rowH = contentH / 11.0f;
                const float rowBox = rowH * 0.86f;
                const int cap = std::max(1, static_cast<int>(contentH / rowH));
                int first = 0;
                if (count > cap) {
                    first = sel - cap / 2;
                    if (first < 0) first = 0;
                    if (first > count - cap) first = count - cap;
                }
                const float ts = ph * 0.028f;
                for (int idx = first; idx < count; ++idx) {
                    const float y = contentTop + static_cast<float>(idx - first) * rowH;
                    if (y + rowBox > contentBottom + 0.002f) break;
                    const MenuItem& it = (*items)[idx];
                    const bool selected = (idx == sel);
                    const bool enabled = it.enabled();
                    if (selected) {
                        drawRoundRect(rowX, y, rowW, rowBox, rowBox * 0.30f, withAlpha(accent, 0x3C));
                        drawRoundRect(rowX, y, selBarW, rowBox, rowBox * 0.30f, accent);
                    }
                    const float tx = rowX + rowW * 0.052f;
                    const float ty = y + (rowBox - ts) * 0.5f - 0.0004f;
                    const uint32_t nameCol = !enabled ? C_MUTED : (selected ? C_TEXT : C_ITEM);
                    if (it.kind == MenuItem::Kind::Toggle) {
                        const float th = rowBox * 0.36f;
                        const float tw = th * 1.75f / g_aspect;
                        const float nameMax = rowW - (tx - rowX) - tw - rowW * 0.085f;
                        textFit(it.name, tx, ty, ts, nameMax, nameCol, 0);
                        const bool on = it.toggle && *it.toggle;
                        const float swx = rowX + rowW - rowW * 0.045f - tw;
                        const float swy = y + (rowBox - th) * 0.5f;
                        drawRoundRect(swx, swy, tw, th, th * 0.5f, on ? accent : 0x3A3A46FF);
                        const float kh = th * 0.72f, kw = kh / g_aspect;
                        const float kpad = (th - kh) * 0.5f / g_aspect;
                        const float kx = on ? swx + tw - kw - kpad : swx + kpad;
                        drawRoundRect(kx, swy + (th - kh) * 0.5f, kw, kh, kh * 0.5f, on ? 0xFFFFFFFF : 0x9A9AA4FF);
                    } else if (it.kind == MenuItem::Kind::Choice) {
                        const int oc = it.optionCountNow();
                        const int idxv = (it.choice && oc > 0) ? (*it.choice % oc) : 0;
                        char buf[96];
                        std::snprintf(buf, sizeof(buf), "< %s >", (it.choice && oc > 0) ? it.optionAt(idxv) : "");
                        const float chMax = rowW * 0.54f;
                        const float chSize = fitSize(buf, ts * 0.88f, chMax);
                        const float chW = getTextWidthFont(buf, chSize, g_font);
                        const float nameMax = rowW - (tx - rowX) - chW - rowW * 0.060f;
                        textFit(it.name, tx, ty, ts, nameMax, nameCol, 0);
                        text(buf, rowX + rowW - rowW * 0.042f, ty + ts * 0.10f, chSize,
                             selected && enabled ? C_TEXT : C_DIM, 2);
                    } else {
                        const float nameMax = rowW - (tx - rowX) - rowW * 0.085f;
                        textFit(it.name, tx, ty, ts, nameMax, nameCol, 0);
                        text(">", rowX + rowW - rowW * 0.042f, ty + ts * 0.10f, ts * 0.9f,
                             !enabled ? C_MUTED : (selected ? accent : C_MUTED), 2);
                    }
                }
            }
        }
    }

    // Footer hints, status toast and home bar.
    drawRect(rowX, footerTop, rowW, 0.0006f, C_LINE);
    const bool isPad = (g_inputKind == 1 || g_inputKind == 2);
    const char* hint = "";
    if (calib) {
        hint = "Arrows Move  Shift+Arrows Size  Ctrl Fine  F4 Done";
    } else if (isPad) {
        if (st.page == 2) hint = "D-pad Move/Change  A Use  B Back";
        else if (st.page == 1) hint = "D-pad Select  A Open  B Back";
        else hint = "D-pad Select  A Open  B Close";
    } else {
        if (st.page == 2) hint = "W/S Move  A/D Change  Enter Use  Bksp Back";
        else if (st.page == 1) hint = "W/S Select  Enter Open  Bksp Back";
        else hint = "W/S Select  Enter Open  Bksp Close";
    }
    textFit(hint, centerX, footerTop + ph * 0.020f, ph * 0.021f, rowW, calib ? accent : C_DIM, 1);
    if (status && status[0] && statusAge < 4.0f) {
        uint32_t a = 0xFF;
        if (statusAge > 3.0f) a = static_cast<uint32_t>((4.0f - statusAge) * 255.0f) & 0xFF;
        const float toastH = ph * 0.052f;
        const float toastY = footerTop - toastH - ph * 0.008f;
        drawRoundRect(rowX, toastY, rowW, toastH, toastH * 0.38f, 0x181820F0u);
        textFit(status, centerX, toastY + (toastH - ph * 0.023f) * 0.5f - 0.0002f, ph * 0.023f,
                rowW - rowW * 0.07f, (accent & 0xFFFFFF00u) | a, 1);
    }
    const float hiW = rowW * 0.35f, hiH = ph * 0.007f;
    drawRoundRect(centerX - hiW * 0.5f, py + ph * 0.972f, hiW, hiH, hiH * 0.5f, 0xFFFFFF66u);

    // Model name entry popup, drawn on the phone when it has focus.
    if (g_textMode && active) {
        const float bw = rowW;
        const float bh = ph * 0.250f;
        const float bx = rowX;
        const float by = contentTop + contentH * 0.16f;
        const float ft = ph * 0.004f;
        drawRoundRect(bx - ft, by - ft, bw + ft * 2.0f, bh + ft * 2.0f, ph * 0.032f + ft, accent);
        drawRoundRect(bx, by, bw, bh, ph * 0.032f, 0x111118FAu);
        textFit("SPAWN BY MODEL NAME", bx + bw * 0.06f, by + bh * 0.10f, ph * 0.026f, bw * 0.88f, accent, 0);
        char shown[80];
        if (g_textLen > 0) std::snprintf(shown, sizeof(shown), "%s_", g_textBuf);
        else std::snprintf(shown, sizeof(shown), "(type model name)");
        textFit(shown, bx + bw * 0.06f, by + bh * 0.36f, ph * 0.034f, bw * 0.88f, g_textLen > 0 ? C_TEXT : C_MUTED, 0);
        textFit("Enter Spawn  Bksp Delete  Esc Cancel", bx + bw * 0.06f, by + bh * 0.78f, ph * 0.020f,
                bw * 0.88f, C_DIM, 0);
    }

    if (calib) {
        const float bt = ph * 0.004f;
        const float bx = bt / g_aspect;
        drawRect(px, py, pw, bt, accent);
        drawRect(px, py + ph - bt, pw, bt, accent);
        drawRect(px, py, bx, ph, accent);
        drawRect(px + pw - bx, py, bx, ph, accent);
    }

    clipEnd();
}

}  // namespace

void init(void* module) {
    const int sw = GetSystemMetrics(SM_CXSCREEN);
    const int sh = GetSystemMetrics(SM_CYSCREEN);
    if (sw > 0 && sh > 0) g_aspect = static_cast<float>(sw) / static_cast<float>(sh);

    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(static_cast<HMODULE>(module), path, MAX_PATH);
    std::wstring dir(path);
    const size_t cut = dir.find_last_of(L"\\/");
    dir = (cut == std::wstring::npos) ? L"" : dir.substr(0, cut + 1);
    const std::wstring crazePath = dir + L"Project Unknown\\craze.ttf";
    const std::string crazeUtf8 = toUtf8(crazePath);
    g_logoFont = createFont(crazeUtf8.c_str(), 0, FALSE);
    if (g_logoFont < 0) g_logoFont = createFont("Craze", 0, FALSE);
    if (g_logoFont < 0) g_logoFont = 0;

    const std::wstring valtyPath = dir + L"Project Unknown\\valty.otf";
    const std::string valtyUtf8 = toUtf8(valtyPath);
    g_font = createFont(valtyUtf8.c_str(), 0, FALSE);
    if (g_font < 0) g_font = createFont("Valty DEMO", 0, FALSE);
    if (g_font < 0) g_font = 0;

    const std::wstring bgPath = dir + L"Project Unknown\\background.png";
    const std::string bgUtf8 = toUtf8(bgPath);
    g_bg = createTexture(bgUtf8.c_str());
}

void notice(const char* text, float seconds) {
    std::snprintf(g_notice, sizeof(g_notice), "%s", text ? text : "");
    if (seconds < 1.0f) seconds = 1.0f;
    g_noticeUntil = GetTickCount64() + static_cast<ULONGLONG>(seconds * 1000.0f);
}

void draw(const std::vector<MenuCategory>& cats, MenuState& st, const char* status, float statusAge,
          bool showSpeedo, float speedMps, int speedUnit, bool phoneOpen, bool phoneActive,
          float phoneX, float phoneY, float phoneW, float phoneH, bool phoneCalib) {
    const ULONGLONG now = GetTickCount64();
    float dt = g_anim.lastFrame ? static_cast<float>(now - g_anim.lastFrame) / 1000.0f : 0.016f;
    g_anim.lastFrame = now;
    if (dt > 0.05f) dt = 0.05f;
    const float follow = 1.0f - std::exp(-dt * 20.0f);

    int si = g_uiSizeIndex;
    if (si < 0 || si >= kSizeCount) si = 1;
    const float S = kScales[si];
    int ti = g_uiThemeIndex;
    if (ti < 0 || ti >= kThemeCount) ti = 0;
    uint32_t accent, accentDim;
    if (ti == kThemePresets) {
        int cr = g_uiCustomR, cg = g_uiCustomG, cb = g_uiCustomB;
        if (cr < 0) cr = 0;
        if (cr > 255) cr = 255;
        if (cg < 0) cg = 0;
        if (cg > 255) cg = 255;
        if (cb < 0) cb = 0;
        if (cb > 255) cb = 255;
        accent = 0xFF000000u | (static_cast<uint32_t>(cr) << 16) | (static_cast<uint32_t>(cg) << 8) | static_cast<uint32_t>(cb);
        accentDim = 0xFF000000u | (static_cast<uint32_t>(cr * 55 / 100) << 16) |
                    (static_cast<uint32_t>(cg * 55 / 100) << 8) | static_cast<uint32_t>(cb * 55 / 100);
    } else {
        accent = kThemes[ti].accent;
        accentDim = kThemes[ti].accentDim;
    }

    // Speedometer HUD: shown while driving, menu open or closed.
    if (showSpeedo) {
        static const char* const kUnitLabels[] = {"KM/H", "MPH", "M/S"};
        static const float kUnitFactor[] = {3.6f, 2.2369363f, 1.0f};
        int u = speedUnit;
        if (u < 0 || u > 2) u = 0;
        float v = speedMps * kUnitFactor[u];
        if (v < 0.0f) v = 0.0f;
        char sb[48];
        std::snprintf(sb, sizeof(sb), "%.0f %s", v, kUnitLabels[u]);
        if (phoneOpen) text(sb, 0.022f, 0.875f, 0.036f, accent, 0);
        else text(sb, 0.978f, 0.875f, 0.036f, accent, 2);
    }

    // Big centred message (update results), shown even when the menu is closed.
    drawNotice(accent, now);

    if (cats.empty()) return;
    if (!st.open) {
        g_anim.wasOpen = false;
    } else {
    if (st.cat < 0 || st.cat >= static_cast<int>(cats.size())) st.cat = 0;
    if (st.page < 0 || st.page > 2) st.page = 0;

    // Open animation: panel slides in from the left.
    if (!g_anim.wasOpen) {
        g_anim.wasOpen = true;
        g_anim.scope = -1;
        snapTween(g_anim.open, 0.0f);
        setTween(g_anim.open, 1.0f, now, 180);
    }
    const float openCur = stepTween(g_anim.open, now);

    const float px = PX + g_uiOffX + (1.0f - openCur) * -0.04f;
    const float py = PY + g_uiOffY;
    const float pw = PW * S;
    const float ph = PH * S;

    // Inner opening of the ornate frame.
    const float gx = px + pw * FRAME_L;
    const float gy = py + ph * FRAME_T;
    const float gw = pw * (1.0f - FRAME_L - FRAME_R);
    const float gh = ph * (1.0f - FRAME_T - FRAME_B);

    const float rx = gx + 0.0050f * S;
    const float rw = gw - 0.0100f * S;
    const float titleY = gy + 0.0372f * S;
    const float listTop = gy + 0.0535f * S;
    const float footerTop = gy + gh - 0.0405f * S;
    const float catRowH = 0.0370f * S;
    const float itemRowH = 0.0222f * S;
    const float catRowBox = catRowH - 0.0050f * S;
    const float itemRowBox = itemRowH - 0.0032f * S;

    // Panel: dark grey base, ornate frame picture blended in (slightly see-through).
    const int transIdx = (g_uiTransparencyIndex < 0 || g_uiTransparencyIndex > 8) ? 0 : g_uiTransparencyIndex;
    const float panelAlpha = 1.0f - 0.1f * static_cast<float>(transIdx);
    const uint32_t panelAlpha255 = static_cast<uint32_t>(panelAlpha * 255.0f);
    drawRect(px, py, pw, ph, withAlpha(C_PANEL, panelAlpha255));
    if (g_bg >= 0) {
        drawImage(g_bg, px, py, pw, ph, 0.84f * panelAlpha);
        drawRect(px, py, pw, ph, withAlpha(0x10101044u, panelAlpha255));
    }
    // Theme glow and a thin line along the inside of the frame opening.
    for (int i = 0; i < 6; ++i) {
        const float band = static_cast<float>(i + 1) * 0.0008f * S;
        const uint32_t alpha = static_cast<uint32_t>((6 - i) * 9);
        const uint32_t col = (accent & 0xFFFFFF00u) | alpha;
        drawRect(gx, gy, gw, band, col);
        drawRect(gx, gy + gh - band, gw, band, col);
        drawRect(gx, gy, band, gh, col);
        drawRect(gx + gw - band, gy, band, gh, col);
    }
    const float ft = 0.0006f * S;
    drawRect(gx, gy, gw, ft, accent);
    drawRect(gx, gy + gh - ft, gw, ft, accent);
    drawRect(gx, gy, ft, gh, accent);
    drawRect(gx + gw - ft, gy, ft, gh, accent);

    // Logo inside the opening: Craze font, theme color, credit line under it.
    logoFit("PROJECT UNKNOWN", gx + gw * 0.5f, gy + 0.0045f * S, 0.0195f * S, gw - 0.014f * S, accent, 1);
    logoFit("by whosjono", gx + gw * 0.5f, gy + 0.0235f * S, 0.0100f * S, gw - 0.024f * S, accent, 1);

    const MenuCategory& cat = cats[st.cat];
    const bool hasPages = !cat.pages.empty();
    int sub = hasPages ? st.subSel[st.cat] : 0;
    if (hasPages) {
        if (sub < 0 || sub >= static_cast<int>(cat.pages.size())) {
            sub = 0;
            st.subSel[st.cat] = 0;
        }
    }
    // Scope = the list being viewed, not the selected row. The slide plays only when a new list opens,
    // so moving the selection follows smoothly and does not bounce.
    const int scope = st.page * 10000 + (st.page == 0 ? 0 : st.cat * 100 + (st.page == 2 ? sub : 0));
    const bool scopeChanged = (g_anim.scope != scope);
    if (scopeChanged) {
        const int oldDepth = g_anim.depth;
        g_anim.dir = (st.page >= oldDepth) ? 1 : -1;
        g_anim.depth = st.page;
        g_anim.scope = scope;
        snapTween(g_anim.slide, 1.0f);
        setTween(g_anim.slide, 0.0f, now, 180);
    }
    const float slideCur = stepTween(g_anim.slide, now);
    const float dx = g_anim.dir * 0.012f * S * slideCur;
    const float rxc = rx + dx;

    if (st.page == 0) {
        // Page 0: category list. CREDITS stays at the bottom.
        text("CATEGORIES", rxc, titleY, 0.0112f * S, accent, 0);
        const float creditsY = footerTop - catRowH - 0.0010f * S;
        float targetY = listTop;
        int rank = 0;
        for (int i = 0; i < static_cast<int>(cats.size()); ++i) {
            const bool isCredits = std::strcmp(cats[i].name, "CREDITS") == 0;
            const float y = isCredits ? creditsY : listTop + rank * catRowH;
            if (!isCredits) ++rank;
            if (i == st.cat) {
                targetY = y;
                break;
            }
        }
        if (scopeChanged) g_anim.selY = targetY;
        g_anim.selY += (targetY - g_anim.selY) * follow;
        if (std::fabs(targetY - g_anim.selY) < 0.0002f) g_anim.selY = targetY;
        const float hlY = g_anim.selY;

        drawRect(rxc, hlY, rw, catRowBox, C_ROW_SEL);
        drawRect(rxc, hlY, 0.0020f * S, catRowBox, accent);

        rank = 0;
        for (int i = 0; i < static_cast<int>(cats.size()); ++i) {
            const bool isCredits = std::strcmp(cats[i].name, "CREDITS") == 0;
            const bool selected = (i == st.cat);
            const float y = isCredits ? creditsY : listTop + rank * catRowH;
            if (!isCredits) ++rank;
            if (y + catRowBox > footerTop) break;
            const float ty = y + (catRowBox - 0.0125f * S) * 0.5f - 0.0007f * S;
            text(cats[i].name, rxc + 0.008f * S, ty, 0.0125f * S, selected ? C_TEXT : C_ITEM, 0);
            char countBuf[32];
            if (isCredits) std::snprintf(countBuf, sizeof(countBuf), ">");
            else if (!cats[i].pages.empty()) std::snprintf(countBuf, sizeof(countBuf), "%d", static_cast<int>(cats[i].pages.size()));
            else std::snprintf(countBuf, sizeof(countBuf), "%d", static_cast<int>(cats[i].items.size()));
            text(countBuf, rxc + rw - 0.008f * S, ty + 0.0007f * S, 0.0100f * S, selected ? accent : C_MUTED, 2);
        }
    } else if (st.page == 1) {
        // Page 1: sub-pages of the selected category.
        char title[80];
        std::snprintf(title, sizeof(title), "%s / PAGES", cat.name);
        textFit(title, rxc, titleY, 0.0112f * S, rw, accent, 0);
        drawRect(rxc, listTop - 0.0016f * S, rw, 0.0008f * S, C_LINE);

        int& sel = st.subSel[st.cat];
        const int count = static_cast<int>(cat.pages.size());
        if (sel < 0 || sel >= count) sel = 0;
        int& scroll = st.scroll[st.cat];
        if (count <= MAX_ITEM_ROWS) scroll = 0;
        else {
            if (sel < scroll) scroll = sel;
            if (sel >= scroll + MAX_ITEM_ROWS) scroll = sel - MAX_ITEM_ROWS + 1;
            const int maxScroll = count - MAX_ITEM_ROWS;
            if (scroll > maxScroll) scroll = maxScroll;
            if (scroll < 0) scroll = 0;
        }
        if (scopeChanged) {
            g_anim.row = static_cast<float>(sel);
            g_anim.scroll = static_cast<float>(scroll);
        }
        g_anim.row += (static_cast<float>(sel) - g_anim.row) * follow;
        g_anim.scroll += (static_cast<float>(scroll) - g_anim.scroll) * follow;
        if (std::fabs(static_cast<float>(sel) - g_anim.row) < 0.002f) g_anim.row = static_cast<float>(sel);
        if (std::fabs(static_cast<float>(scroll) - g_anim.scroll) < 0.002f)
            g_anim.scroll = static_cast<float>(scroll);
        const float rowCur = g_anim.row;
        const float scrollCur = g_anim.scroll;
        const float listH = footerTop - listTop + 0.004f * S;
        clipBegin(rx - 0.001f, listTop - 0.008f * S, rw + 0.002f, listH + 0.004f * S);
        const float hlY = listTop + (rowCur - scrollCur) * itemRowH;
        drawRect(rxc, hlY, rw, itemRowBox, C_ROW_SEL);
        drawRect(rxc, hlY, 0.0020f * S, itemRowBox, accent);
        const int first = std::max(0, static_cast<int>(std::floor(scrollCur)) - 1);
        for (int idx = first; idx < count; ++idx) {
            const float y = listTop + (static_cast<float>(idx) - scrollCur) * itemRowH;
            if (y > footerTop + 0.004f * S) break;
            if (y + itemRowBox < listTop - 0.008f * S) continue;
            const bool selected = (idx == sel);
            const float ty = y + (itemRowBox - 0.0118f * S) * 0.5f - 0.0004f * S;
            text(cat.pages[idx].name, rxc + 0.008f * S, ty, 0.0118f * S, selected ? C_TEXT : C_ITEM, 0);
            char countBuf[32];
            std::snprintf(countBuf, sizeof(countBuf), "%d >", static_cast<int>(cat.pages[idx].items.size()));
            text(countBuf, rxc + rw - 0.007f * S, ty + 0.0007f * S, 0.0096f * S, selected ? accent : C_MUTED, 2);
        }
        clipEnd();
        if (count > MAX_ITEM_ROWS) {
            if (scroll > 0) text("^", rxc + rw - 0.003f * S, listTop - 0.009f * S, 0.0084f * S, accentDim, 2);
            if (scroll + MAX_ITEM_ROWS < count)
                text("v", rxc + rw - 0.003f * S, listTop + MAX_ITEM_ROWS * itemRowH, 0.0084f * S, accentDim, 2);
        }
    } else {
        // Page 2: items of the selected category (or sub-page).
        if (std::strcmp(cat.name, "CREDITS") == 0) {
            textFit("CREDITS", rxc, titleY, 0.0112f * S, rw, accent, 0);
            drawRect(rxc, listTop - 0.0016f * S, rw, 0.0008f * S, C_LINE);
            static const char* const kUrls[] = {"https://github.com/larp-more-better/larp-more-better",
                                                 "https://github.com/ACDevkit/Kerosene",
                                                 "https://www.1001fonts.com/craze-font.html",
                                                 "https://www.1001fonts.com/valty-demo-font.html"};
            const int urlCount = static_cast<int>(sizeof(kUrls) / sizeof(kUrls[0]));
            logoText("PROJECT UNKNOWN", rxc, listTop + 0.002f * S, 0.0135f * S, C_TEXT, 0);
            logoText("by whosjono", rxc, listTop + 0.016f * S, 0.0112f * S, accent, 0);
            int& sel = st.item[st.cat];
            const int count = static_cast<int>(cat.items.size());
            if (sel < 0) sel = 0;
            if (sel >= count) sel = count - 1;
            const float rowH = 0.048f * S;
            const float rowStep = 0.054f * S;
            const float rowsY = listTop + 0.028f * S;
            const float targetY = rowsY + (sel > 0 ? sel * rowStep : 0.0f);
            if (scopeChanged) g_anim.selY = targetY;
            g_anim.selY += (targetY - g_anim.selY) * follow;
            if (std::fabs(targetY - g_anim.selY) < 0.0002f) g_anim.selY = targetY;
            const float hlY = g_anim.selY;
            drawRect(rxc, hlY, rw, rowH, C_ROW_SEL);
            drawRect(rxc, hlY, 0.0020f * S, rowH, accent);

            for (int i = 0; i < count && i < urlCount; ++i) {
                const float y = rowsY + i * rowStep;
                const bool selected = (i == sel);
                textFit(cat.items[i].name, rxc + 0.007f * S, y + 0.0030f * S, 0.0104f * S, rw - 0.020f * S,
                        selected ? C_TEXT : C_ITEM, 0);
                const char* url = kUrls[i];
                const float avail = rw - 0.022f * S;
                const float size = fitSize(url, 0.0080f * S, avail);
                text(url, rxc + 0.007f * S, y + 0.0180f * S, size, selected ? accent : C_DIM, 0);
                text(">", rxc + rw - 0.007f * S, y + 0.0115f * S, 0.0104f * S, selected ? accent : C_MUTED, 2);
            }
            textFit("Select a name and press Enter / A to open the link.", rxc, listTop + 0.242f * S, 0.0074f * S,
                    rw, C_MUTED, 0);
        } else {
            const std::vector<MenuItem>* items = nullptr;
            int* selPtr = nullptr;
            int* scrollPtr = nullptr;
            char title[96];
            if (hasPages) {
                items = &cat.pages[sub].items;
                selPtr = &st.subItem[st.cat][sub];
                scrollPtr = &st.subScroll[st.cat][sub];
                std::snprintf(title, sizeof(title), "%s / %s", cat.name, cat.pages[sub].name);
            } else {
                items = &cat.items;
                selPtr = &st.item[st.cat];
                scrollPtr = &st.scroll[st.cat];
                std::snprintf(title, sizeof(title), "%s", cat.name);
            }
            textFit(title, rxc, titleY, 0.0112f * S, rw, accent, 0);
            drawRect(rxc, listTop - 0.0016f * S, rw, 0.0008f * S, C_LINE);

            int& sel = *selPtr;
            int& scroll = *scrollPtr;
            const int count = static_cast<int>(items->size());
            if (count <= 0) {
                sel = 0;
                scroll = 0;
                text("No items", rxc + 0.007f * S, listTop + 0.009f * S, 0.0118f * S, C_MUTED, 0);
            } else {
                if (sel < 0) sel = 0;
                if (sel >= count) sel = count - 1;
                if (count <= MAX_ITEM_ROWS) {
                    scroll = 0;
                } else {
                    if (sel < scroll) scroll = sel;
                    if (sel >= scroll + MAX_ITEM_ROWS) scroll = sel - MAX_ITEM_ROWS + 1;
                    const int maxScroll = count - MAX_ITEM_ROWS;
                    if (scroll > maxScroll) scroll = maxScroll;
                    if (scroll < 0) scroll = 0;
                }
                if (scopeChanged) {
                    g_anim.row = static_cast<float>(sel);
                    g_anim.scroll = static_cast<float>(scroll);
                }
                g_anim.row += (static_cast<float>(sel) - g_anim.row) * follow;
                g_anim.scroll += (static_cast<float>(scroll) - g_anim.scroll) * follow;
                if (std::fabs(static_cast<float>(sel) - g_anim.row) < 0.002f) g_anim.row = static_cast<float>(sel);
                if (std::fabs(static_cast<float>(scroll) - g_anim.scroll) < 0.002f)
                    g_anim.scroll = static_cast<float>(scroll);
                const float rowCur = g_anim.row;
                const float scrollCur = g_anim.scroll;
                const float listH = footerTop - listTop + 0.004f * S;
                clipBegin(rx - 0.001f, listTop - 0.008f * S, rw + 0.002f, listH + 0.004f * S);

                const float hlY = listTop + (rowCur - scrollCur) * itemRowH;
                drawRect(rxc, hlY, rw, itemRowBox, C_ROW_SEL);
                drawRect(rxc, hlY, 0.0020f * S, itemRowBox, accent);

                const int first = std::max(0, static_cast<int>(std::floor(scrollCur)) - 1);
                for (int idx = first; idx < count; ++idx) {
                    const float y = listTop + (static_cast<float>(idx) - scrollCur) * itemRowH;
                    if (y > footerTop + 0.004f * S) break;
                    if (y + itemRowBox < listTop - 0.008f * S) continue;
                    const MenuItem& it = (*items)[idx];
                    const bool selected = (idx == sel);
                    const bool enabled = it.enabled();
                    const float ty = y + (itemRowBox - 0.0118f * S) * 0.5f - 0.0004f * S;
                    text(it.name, rxc + 0.008f * S, ty, 0.0118f * S, !enabled ? C_MUTED : (selected ? C_TEXT : C_ITEM), 0);

                    if (it.kind == MenuItem::Kind::Toggle) {
                        const bool on = it.toggle && *it.toggle;
                        const float tw = 0.0118f * S, th = 0.0070f * S, kw = 0.0050f * S;
                        const float tx = rxc + rw - tw - 0.0045f * S;
                        const float tyy = y + (itemRowBox - th) * 0.5f;
                        drawRect(tx, tyy, tw, th, on ? accent : 0x3A3A3AFF);
                        drawRect(on ? tx + tw - kw - 0.0011f * S : tx + 0.0011f * S, tyy + (th - kw) * 0.5f, kw, kw,
                                 on ? 0xFFFFFFFF : 0x8A8A8AFF);
                    } else if (it.kind == MenuItem::Kind::Choice) {
                        const int optCount = it.optionCountNow();
                        const int idxv = (it.choice && optCount > 0) ? (*it.choice % optCount) : 0;
                        char buf[96];
                        std::snprintf(buf, sizeof(buf), "< %s >", (it.choice && optCount > 0) ? it.optionAt(idxv) : "");
                        const float avail = rw - 0.040f * S;
                        const float size = fitSize(buf, 0.0103f * S, avail);
                        text(buf, rxc + rw - 0.007f * S, ty + 0.0007f * S, size, selected ? C_TEXT : C_DIM, 2);
                    } else {
                        text(">", rxc + rw - 0.007f * S, ty + 0.0007f * S, 0.0103f * S,
                             !enabled ? C_MUTED : (selected ? accent : C_MUTED), 2);
                    }
                }
                clipEnd();

                if (count > MAX_ITEM_ROWS) {
                    if (scroll > 0)
                        text("^", rxc + rw - 0.003f * S, listTop - 0.009f * S, 0.0084f * S, accentDim, 2);
                    if (scroll + MAX_ITEM_ROWS < count)
                        text("v", rxc + rw - 0.003f * S, listTop + MAX_ITEM_ROWS * itemRowH, 0.0084f * S,
                             accentDim, 2);
                }
            }
        }
    }

    // Footer: button icons for the active input (keyboard key caps or pad buttons).
    drawRect(rx, footerTop, rw, 0.0007f * S, C_LINE);
    const float bh = 0.0105f * S;
    const float ts = 0.0078f * S;
    const float gapChip = 0.0012f * S;
    const float gapLabel = 0.0024f * S;
    const float gapGroup = 0.0075f * S;
    const float lineStep = 0.0130f * S;
    const float line1Y = footerTop + 0.0048f * S;
    float fx = rx;
    float fy = line1Y;
    const int inputKind = g_inputKind;
    const bool isPad = (inputKind == 1 || inputKind == 2);

    auto drawGroup = [&](std::initializer_list<IconSpec> icons, const char* label) {
        float w = 0.0f;
        int n = 0;
        for (const IconSpec& ic : icons) {
            w += iconWidth(ic, S, bh, ts);
            ++n;
        }
        if (n > 1) w += static_cast<float>(n - 1) * gapChip;
        if (n > 0) w += gapLabel;
        w += textWidthMenu(label, ts);
        if (fx + w > rx + rw && fy <= line1Y + 0.0005f) {
            fx = rx;
            fy += lineStep;
        }
        for (const IconSpec& ic : icons) {
            fx += drawIcon(ic, fx, fy, S, bh, ts, accent, inputKind) + gapChip;
        }
        if (n > 0) fx += gapLabel - gapChip;
        const float ty = fy + (bh - ts) * 0.5f - 0.0004f * S;
        text(label, fx, ty, ts, C_DIM, 0);
        fx += textWidthMenu(label, ts) + gapGroup;
    };

    const IconSpec up{IconType::Up, nullptr};
    const IconSpec down{IconType::Down, nullptr};
    const IconSpec left{IconType::Left, nullptr};
    const IconSpec right{IconType::Right, nullptr};
    const IconSpec dpad{IconType::Dpad, nullptr};
    const IconSpec faceOk{IconType::FaceOk, nullptr};
    const IconSpec faceBack{IconType::FaceBack, nullptr};
    const IconSpec keyEnter{IconType::Key, "Enter"};
    const IconSpec keyBksp{IconType::Key, "Bksp"};
    const IconSpec keyF2{IconType::Key, "F2"};

    if (!isPad) {
        if (st.page == 0) {
            drawGroup({up, down}, "Select");
            drawGroup({keyEnter}, "Open");
            drawGroup({keyF2}, "Close");
        } else if (st.page == 1) {
            drawGroup({up, down}, "Select");
            drawGroup({keyEnter}, "Open");
            drawGroup({keyBksp}, "Back");
            drawGroup({keyF2}, "Close");
        } else {
            drawGroup({up, down}, "Select");
            drawGroup({left, right}, "Change");
            drawGroup({keyEnter}, "Use");
            drawGroup({keyBksp}, "Back");
            drawGroup({keyF2}, "Close");
        }
    } else {
        if (st.page == 0) {
            drawGroup({dpad}, "Select");
            drawGroup({faceOk}, "Open");
            drawGroup({faceBack}, "Close");
        } else if (st.page == 1) {
            drawGroup({dpad}, "Select");
            drawGroup({faceOk}, "Open");
            drawGroup({faceBack}, "Back");
        } else {
            drawGroup({dpad}, "Select / Change");
            drawGroup({faceOk}, "Use");
            drawGroup({faceBack}, "Back");
        }
    }

    if (status && status[0] && statusAge < 4.0f) {
        uint32_t alpha = 0xFF;
        if (statusAge > 3.0f) {
            const float k = (4.0f - statusAge);
            alpha = static_cast<uint32_t>(k * 255.0f) & 0xFF;
        }
        textFit(status, rx, footerTop + 0.0295f * S, 0.0084f * S, rw * 0.62f,
                (accent & 0xFFFFFF00u) | alpha, 0);
    }
    textFit("Project Unknown " PU_VERSION, rx + rw, footerTop + 0.0300f * S, 0.0068f * S, rw * 0.34f,
            C_MUTED, 2);

    // Model name entry popup (Spawn by Model Name).
    if (g_textMode && !phoneActive) {
        const float bw = rw;
        const float bh = 0.0560f * S;
        const float bx = rx;
        const float by = listTop + 0.0400f * S;
        drawRect(bx, by, bw, bh, 0x181818F2);
        const float ft = 0.0007f * S;
        drawRect(bx, by, bw, ft, accent);
        drawRect(bx, by + bh - ft, bw, ft, accent);
        drawRect(bx, by, ft, bh, accent);
        drawRect(bx + bw - ft, by, ft, bh, accent);
        drawRect(bx, by, bw, bh, 0x0A0A0A88);
        textFit("SPAWN BY MODEL NAME", bx + 0.006f * S, by + 0.0052f * S, 0.0088f * S, bw - 0.012f * S,
                accent, 0);
        char shown[80];
        if (g_textLen > 0) std::snprintf(shown, sizeof(shown), "%s_", g_textBuf);
        else std::snprintf(shown, sizeof(shown), "(type model name)");
        const float avail = bw - 0.012f * S;
        const float size = fitSize(shown, 0.0130f * S, avail);
        textFit(shown, bx + 0.006f * S, by + 0.0180f * S, size, avail, g_textLen > 0 ? C_TEXT : C_MUTED, 0);
        textFit("Enter Spawn   Bksp Delete   Esc Cancel", bx + 0.006f * S, by + 0.0410f * S, 0.0068f * S,
                avail, C_DIM, 0);
    }
    }  // if (st.open)

    if (phoneOpen)
        drawPhone(cats, st, status, statusAge, accent, accentDim, phoneActive, phoneX, phoneY, phoneW, phoneH,
                  phoneCalib);
}

uint32_t accentColor() {
    int ti = g_uiThemeIndex;
    if (ti < 0 || ti >= kThemeCount) ti = 0;
    if (ti == kThemePresets) {
        int cr = g_uiCustomR, cg = g_uiCustomG, cb = g_uiCustomB;
        if (cr < 0) cr = 0;
        if (cr > 255) cr = 255;
        if (cg < 0) cg = 0;
        if (cg > 255) cg = 255;
        if (cb < 0) cb = 0;
        if (cb > 255) cb = 255;
        return (static_cast<uint32_t>(cr) << 16) | (static_cast<uint32_t>(cg) << 8) | static_cast<uint32_t>(cb);
    }
    return kThemes[ti].accent & 0x00FFFFFFu;
}

}  // namespace ui
