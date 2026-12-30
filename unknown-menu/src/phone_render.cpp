// Project Unknown - phone app renderer (GDI+ flat image + quad warp).
// The game phone is held at an angle, so the app image is drawn flat and then
// warped onto the fixed phone screen quad measured from the in-game photo.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "phone_render.h"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace phoneui {
namespace {

using namespace Gdiplus;

constexpr uint32_t C_TEXT = 0xFFF2F2F2u;
constexpr uint32_t C_ITEM = 0xFFD2D2D2u;
constexpr uint32_t C_DIM = 0xFF9A9A9Au;
constexpr uint32_t C_MUTED = 0xFF5E5E5Eu;
constexpr uint32_t C_LINE = 0xFF2E2E2Eu;

ULONG_PTR g_token = 0;
bool g_started = false;
bool g_fontsTried = false;
bool g_fontsOk = false;
PrivateFontCollection* g_bodyPfc = nullptr;
PrivateFontCollection* g_logoPfc = nullptr;
FontFamily* g_bodyFam = nullptr;
FontFamily* g_logoFam = nullptr;

Color clr(uint32_t rgba) {
    return Color(static_cast<BYTE>((rgba >> 24) & 0xFFu), static_cast<BYTE>((rgba >> 16) & 0xFFu),
                 static_cast<BYTE>((rgba >> 8) & 0xFFu), static_cast<BYTE>(rgba & 0xFFu));
}
uint32_t withA(uint32_t rgb, uint32_t alpha) {
    return ((alpha & 0xFFu) << 24) | (rgb & 0x00FFFFFFu);
}

uint32_t blendRgb(uint32_t fg, uint32_t bg, uint32_t alpha) {
    const uint32_t inv = 255u - (alpha & 0xFFu);
    const uint32_t r = (((fg >> 16) & 0xFFu) * alpha + ((bg >> 16) & 0xFFu) * inv) / 255u;
    const uint32_t g = (((fg >> 8) & 0xFFu) * alpha + ((bg >> 8) & 0xFFu) * inv) / 255u;
    const uint32_t b = ((fg & 0xFFu) * alpha + (bg & 0xFFu) * inv) / 255u;
    return (r << 16) | (g << 8) | b;
}

double linearChannel(uint32_t c) {
    const double s = static_cast<double>(c) / 255.0;
    return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
}

// Picks white or near-black text with the stronger contrast on a theme colour.
uint32_t textOn(uint32_t rgb) {
    const double lum = 0.2126 * linearChannel((rgb >> 16) & 0xFFu) + 0.7152 * linearChannel((rgb >> 8) & 0xFFu) +
                       0.0722 * linearChannel(rgb & 0xFFu);
    const double withWhite = 1.05 / (lum + 0.05);
    const double withDark = (lum + 0.05) / (0.0527);
    return withDark >= withWhite ? 0xFF0A0A12u : 0xFFFFFFFFu;
}
std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

void addRound(GraphicsPath& p, float x, float y, float w, float h, float r) {
    if (w <= 0.0f || h <= 0.0f) return;
    if (r < 0.0f) r = 0.0f;
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;
    const float d = r * 2.0f;
    if (r <= 0.0f) {
        p.AddRectangle(RectF(x, y, w, h));
        return;
    }
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}

void fillRound(Graphics& g, float x, float y, float w, float h, float r, uint32_t rgba) {
    if (w <= 0.0f || h <= 0.0f || ((rgba >> 24) & 0xFFu) == 0) return;
    GraphicsPath p;
    addRound(p, x, y, w, h, r);
    SolidBrush br(clr(rgba));
    g.FillPath(&br, &p);
}

void strokeRound(Graphics& g, float x, float y, float w, float h, float r, float thickness, uint32_t rgba) {
    if (w <= 0.0f || h <= 0.0f || thickness <= 0.0f) return;
    const float t = thickness;
    GraphicsPath p;
    addRound(p, x + t * 0.5f, y + t * 0.5f, w - t, h - t, std::max(0.0f, r - t * 0.5f));
    Pen pen(clr(rgba), t);
    g.DrawPath(&pen, &p);
}

void fillRect(Graphics& g, float x, float y, float w, float h, uint32_t rgba) {
    if (w <= 0.0f || h <= 0.0f || ((rgba >> 24) & 0xFFu) == 0) return;
    SolidBrush br(clr(rgba));
    g.FillRectangle(&br, x, y, w, h);
}

const FontFamily* family(int fid) {
    if (fid == 1 && g_logoFam) return g_logoFam;
    if (g_bodyFam) return g_bodyFam;
    return FontFamily::GenericSansSerif();
}

float measureWidth(Graphics& g, const std::wstring& text, float size, int fid) {
    if (text.empty() || size <= 0.0f) return 0.0f;
    Font font(family(fid), size, FontStyleRegular, UnitPixel);
    const StringFormat* fmt = StringFormat::GenericTypographic();
    RectF bounds;
    g.MeasureString(text.c_str(), static_cast<INT>(text.size()), &font, PointF(0.0f, 0.0f), fmt, &bounds);
    return bounds.Width;
}

// Draws text with its top at y. align: 0 left, 1 center, 2 right. maxW > 0 shrinks it to fit.
float drawText(Graphics& g, const std::wstring& text, float x, float y, float size, uint32_t rgba, int fid, int align,
               float maxW) {
    if (text.empty() || size <= 0.0f) return 0.0f;
    float sz = size;
    float w = measureWidth(g, text, sz, fid);
    if (maxW > 0.0f && w > maxW && w > 0.0f) {
        sz *= maxW / w;
        w = measureWidth(g, text, sz, fid);
    }
    float dx = x;
    if (align == 1) dx = x - w * 0.5f;
    else if (align == 2) dx = x - w;
    Font font(family(fid), sz, FontStyleRegular, UnitPixel);
    const StringFormat* fmt = StringFormat::GenericTypographic();
    SolidBrush br(clr(rgba));
    g.DrawString(text.c_str(), static_cast<INT>(text.size()), &font, PointF(dx, y), fmt, &br);
    return w;
}

float fitSize(Graphics& g, const std::wstring& text, float size, float maxW, int fid) {
    if (text.empty() || size <= 0.0f) return size;
    const float w = measureWidth(g, text, size, fid);
    if (w > maxW && w > 0.0f) return size * maxW / w;
    return size;
}

// Top y that visually centres a line of glyphs in a box.
float textTop(float boxY, float boxH, float size) {
    return boxY + (boxH - size * 0.72f) * 0.5f - size * 0.06f;
}

void drawPuLogo(Graphics& g, float x, float y, float h, uint32_t accent, uint32_t accentDim) {
    const float w = h * 1.16f;
    const float cx = x + w * 0.5f;
    const float cy = y + h * 0.5f;
    const float r = h * 0.25f;
    fillRound(g, x - w * 0.055f, y - h * 0.060f, w * 1.11f, h * 1.12f, r * 1.18f, withA(accent, 0x22));
    fillRound(g, x - w * 0.025f, y - h * 0.028f, w * 1.05f, h * 1.056f, r * 1.09f, withA(accent, 0x38));
    fillRound(g, x, y, w, h, r, withA(accent, 0xFF));
    const float bx = h * 0.045f, by = h * 0.045f;
    fillRound(g, x + bx, y + by, w - bx * 2.0f, h - by * 2.0f, r * 0.86f, 0xFF12121Au);
    const float barW = h * 0.032f;
    fillRound(g, x + w * 0.072f, y + h * 0.27f, barW, h * 0.46f, h * 0.016f, withA(accent, 0x66));
    fillRound(g, x + w * 0.928f - barW, y + h * 0.27f, barW, h * 0.46f, h * 0.016f, withA(accent, 0x66));
    float ts = h * 0.60f;
    const float maxW = w * 0.68f;
    const float tw = measureWidth(g, L"PU", ts, 1);
    if (tw > maxW && tw > 0.0f) ts *= maxW / tw;
    const float ty = cy - ts * 0.48f;
    drawText(g, L"PU", cx + 0.8f, ty + 0.9f, ts, withA(accentDim, 0xD8), 1, 1, 0.0f);
    drawText(g, L"PU", cx, ty, ts, withA(accent, 0xFF), 1, 1, 0.0f);
    const float underW = w * 0.34f, underH = h * 0.036f;
    fillRound(g, cx - underW * 0.5f, y + h * 0.755f, underW, underH, underH * 0.5f, withA(accentDim, 0xFF));
}

void drawLogoText(Graphics& g, const std::wstring& text, float x, float y, float size, float maxW, uint32_t rgba) {
    float sz = size;
    const float w = measureWidth(g, text, sz, 1);
    if (w > maxW && w > 0.0f) sz *= maxW / w;
    drawText(g, text, x, y, sz, rgba, 1, 0, maxW);
}

void ensureInit() {
    if (!g_started) {
        GdiplusStartupInput input;
        if (GdiplusStartup(&g_token, &input, nullptr) == Ok) g_started = true;
    }
}

}  // namespace

bool init(const wchar_t* crazePath, const wchar_t* valtyPath) {
    ensureInit();
    if (g_fontsTried) return g_fontsOk;
    g_fontsTried = true;
    if (!g_started) return false;

    g_bodyPfc = new PrivateFontCollection();
    if (valtyPath && valtyPath[0]) g_bodyPfc->AddFontFile(valtyPath);
    if (g_bodyPfc->GetFamilyCount() > 0) {
        g_bodyFam = new FontFamily();
        INT found = 0;
        g_bodyPfc->GetFamilies(1, g_bodyFam, &found);
        if (found <= 0) {
            delete g_bodyFam;
            g_bodyFam = nullptr;
        }
    }
    g_logoPfc = new PrivateFontCollection();
    if (crazePath && crazePath[0]) g_logoPfc->AddFontFile(crazePath);
    if (g_logoPfc->GetFamilyCount() > 0) {
        g_logoFam = new FontFamily();
        INT found = 0;
        g_logoPfc->GetFamilies(1, g_logoFam, &found);
        if (found <= 0) {
            delete g_logoFam;
            g_logoFam = nullptr;
        }
    }
    g_fontsOk = (g_bodyFam != nullptr || g_logoFam != nullptr);
    return g_fontsOk;
}

void renderFlat(const PhoneRenderData& d, uint8_t* out) {
    ensureInit();
    Bitmap bmp(kW, kH, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAlias);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.Clear(Color(0, 0, 0, 0));

    const uint32_t accent = withA(d.accent, 0xFF);
    const uint32_t accentDim = withA(d.accentDim, 0xFF);
    const float centerX = kW * 0.5f;

    // Full opaque backdrop so the app covers the whole phone screen, including
    // its corners (the fixed quad is fitted to the phone glass edge).
    fillRect(g, 0.0f, 0.0f, static_cast<float>(kW), static_cast<float>(kH), 0xFF08080Cu);
    fillRect(g, 52.0f, 2.0f, kW - 104.0f, 2.0f, withA(d.accent, 0x66));

    const float rowX = 26.0f;
    const float rowW = kW - rowX * 2.0f;

    // Status row: version on the left, battery on the right.
    {
        const std::wstring ver = widen(std::string("PU ") + d.version);
        const float statusSize = 12.5f;
        drawText(g, ver, rowX, 21.0f, statusSize, C_DIM, 0, 0, rowW * 0.5f);
        const float batW = 20.0f, batH = 9.0f;
        const float batX = rowX + rowW - batW, batY = 23.0f;
        fillRect(g, batX, batY, batW, batH, withA(d.accent, 0xD8));
        fillRect(g, batX + 1.0f, batY + 1.0f, batW - 2.0f, batH - 2.0f, 0xFF08080C);
        fillRect(g, batX + 2.0f, batY + 2.0f, (batW - 4.0f) * 0.72f, batH - 4.0f, accent);
    }

    // Header: PU logo on the left, title and subtitle on the right.
    const float headerTop = 43.0f;
    const float logoH = 56.0f;
    const float logoW = logoH * 1.16f;
    drawPuLogo(g, rowX, headerTop, logoH, d.accent, d.accentDim);
    const float textX = rowX + logoW + 12.0f;
    const float textMaxW = rowX + rowW - textX;
    const float titleY = headerTop + 3.0f;
    const float subY = titleY + 29.0f;
    const float divY = 104.0f;
    if (d.page == 0) {
        drawLogoText(g, L"PROJECT UNKNOWN", textX, titleY, 24.0f, textMaxW, accent);
        drawText(g, L"by whosjono", textX, subY, 12.0f, accent, 0, 0, textMaxW);
    } else {
        drawText(g, widen(d.title), textX, titleY, 23.0f, C_TEXT, 0, 0, textMaxW);
        drawText(g, widen(d.subtitle), textX, subY, 12.0f, accent, 0, 0, textMaxW);
    }
    fillRect(g, rowX, divY, rowW, 1.0f, withA(d.accentDim, 0xCC));

    const float footerTop = 646.0f;
    const float contentTop = divY + 10.0f;
    const float contentBottom = footerTop - 10.0f;
    const float contentH = contentBottom - contentTop;
    const float selBarW = 4.0f;

    const int count = static_cast<int>(d.rows.size());
    if (count > 0 && contentH > 0.0f) {
        const float rowH = contentH / (d.page == 0 ? 8.0f : (d.page == 1 ? 9.0f : 11.0f));
        const float rowBox = rowH * 0.86f;
        const float ts = d.page == 0 ? 17.5f : (d.page == 1 ? 16.5f : 15.5f);
        for (int idx = 0; idx < count; ++idx) {
            const PhoneRenderRow& row = d.rows[idx];
            const float y = contentTop + static_cast<float>(idx) * rowH;
            if (y + rowBox > contentBottom + 2.0f) break;
            if (row.selected) {
                fillRound(g, rowX, y, rowW, rowBox, rowBox * 0.30f, withA(d.accent, 0x3C));
                fillRound(g, rowX, y, selBarW, rowBox, rowBox * 0.30f, accent);
            }
            if (d.page == 0) {
                const float iconH = rowBox * 0.66f;
                const float iconW = iconH;
                const float iconX = rowX + rowW * 0.050f;
                const float iconY = y + (rowBox - iconH) * 0.5f;
                const uint32_t iconBg = row.selected ? (d.accent & 0x00FFFFFFu)
                                                     : blendRgb(d.accentDim & 0x00FFFFFFu, 0xFF08080Cu, 0xE8u);
                fillRound(g, iconX, iconY, iconW, iconH, iconH * 0.25f, withA(iconBg, 0xFF));
                char letter[2] = {row.name.empty() ? '?' : row.name[0], '\0'};
                const std::wstring wsLetter = widen(std::string(letter));
                const float lsize = iconH * 0.62f;
                const float lw = measureWidth(g, wsLetter, lsize, 0);
                drawText(g, wsLetter, iconX + iconW * 0.5f - lw * 0.5f, iconY + (iconH - lsize * 0.72f) * 0.5f - 1.0f,
                         lsize, textOn(iconBg), 0, 0, 0.0f);
                const float tx = iconX + iconW + rowW * 0.038f;
                const float maxW = rowX + rowW - tx - rowW * 0.12f;
                const float ty = textTop(y, rowBox, ts);
                drawText(g, widen(row.name), tx, ty, ts, row.selected ? C_TEXT : C_ITEM, 0, 0, maxW);
                if (!row.right.empty()) {
                    const float rs = 14.0f;
                    drawText(g, widen(row.right), rowX + rowW - rowW * 0.045f, ty + 1.0f, rs,
                             row.selected ? accent : C_MUTED, 0, 2, 0.0f);
                }
            } else if (d.page == 1) {
                const float tx = rowX + rowW * 0.055f;
                const float ty = textTop(y, rowBox, ts);
                const std::wstring wr = widen(row.right);
                const float rs = ts * 0.82f;
                const float rw = measureWidth(g, wr, rs, 0);
                const float maxW = rowW - (tx - rowX) - rw - rowW * 0.10f;
                drawText(g, widen(row.name), tx, ty, ts, row.selected ? C_TEXT : C_ITEM, 0, 0, maxW);
                if (!wr.empty())
                    drawText(g, wr, rowX + rowW - rowW * 0.042f, ty + ts * 0.10f, rs, row.selected ? accent : C_MUTED,
                             0, 2, 0.0f);
            } else {
                const float tx = rowX + rowW * 0.052f;
                const float ty = textTop(y, rowBox, ts);
                const uint32_t nameCol = !row.enabled ? C_MUTED : (row.selected ? C_TEXT : C_ITEM);
                if (row.kind == 2) {
                    const float th = rowBox * 0.36f;
                    const float tw = th * 1.75f;
                    const float maxW = rowW - (tx - rowX) - tw - rowW * 0.085f;
                    drawText(g, widen(row.name), tx, ty, ts, nameCol, 0, 0, maxW);
                    const float swx = rowX + rowW - rowW * 0.045f - tw;
                    const float swy = y + (rowBox - th) * 0.5f;
                    fillRound(g, swx, swy, tw, th, th * 0.5f, row.toggleOn ? accent : 0xFF3A3A46u);
                    const float kh = th * 0.72f;
                    const float kpad = (th - kh) * 0.5f;
                    const float kx = row.toggleOn ? swx + tw - kh - kpad : swx + kpad;
                    fillRound(g, kx, swy + (th - kh) * 0.5f, kh, kh, kh * 0.5f,
                              row.toggleOn ? textOn(d.accent & 0x00FFFFFFu) : 0xFF9A9AA4u);
                } else if (row.kind == 3) {
                    const std::wstring wv = widen(row.right);
                    const float chMax = rowW * 0.54f;
                    const float chSize = fitSize(g, wv, ts * 0.88f, chMax, 0);
                    const float chW = measureWidth(g, wv, chSize, 0);
                    const float maxW = rowW - (tx - rowX) - chW - rowW * 0.060f;
                    drawText(g, widen(row.name), tx, ty, ts, nameCol, 0, 0, maxW);
                    if (!wv.empty())
                        drawText(g, wv, rowX + rowW - rowW * 0.042f, ty + ts * 0.10f, chSize,
                                 row.selected && row.enabled ? C_TEXT : C_DIM, 0, 2, chMax);
                } else {
                    const float maxW = rowW - (tx - rowX) - rowW * 0.085f;
                    drawText(g, widen(row.name), tx, ty, ts, nameCol, 0, 0, maxW);
                    const uint32_t ac = !row.enabled ? C_MUTED : (row.selected ? accent : C_MUTED);
                    drawText(g, L">", rowX + rowW - rowW * 0.042f, ty + ts * 0.10f, ts * 0.9f, ac, 0, 2, 0.0f);
                }
            }
        }
    }

    // Footer hint, status toast and home bar.
    fillRect(g, rowX, footerTop, rowW, 1.0f, C_LINE);
    const wchar_t* hint = L"";
    if (d.padHints) {
        if (d.page == 2) hint = L"D-pad Move/Change  A Use  B Back";
        else if (d.page == 1) hint = L"D-pad Select  A Open  B Back";
        else hint = L"D-pad Select  A Open  B Close";
    } else {
        if (d.page == 2) hint = L"W/S Move  A/D Change  Enter Use  Bksp Back";
        else if (d.page == 1) hint = L"W/S Select  Enter Open  Bksp Back";
        else hint = L"W/S Select  Enter Open  Bksp Close";
    }
    drawText(g, hint, centerX, footerTop + 8.0f, 11.5f, C_DIM, 0, 1, rowW);
    if (!d.status.empty() && d.statusAlpha > 0) {
        const float toastH = 36.0f;
        const float toastY = footerTop - toastH - 6.0f;
        fillRound(g, rowX, toastY, rowW, toastH, 14.0f, 0xF0181820u);
        drawText(g, widen(d.status), centerX, toastY + (toastH - 15.5f * 0.72f) * 0.5f - 1.0f, 15.5f,
                 withA(d.accent, static_cast<uint32_t>(d.statusAlpha)), 0, 1, rowW - rowW * 0.07f);
    }
    fillRound(g, centerX - 65.0f, 711.0f, 130.0f, 4.0f, 2.0f, 0x66FFFFFFu);

    // Model name entry popup.
    if (d.textMode) {
        const float bw = rowW;
        const float bh = 176.0f;
        const float bx = rowX;
        const float by = contentTop + contentH * 0.16f;
        const float ft = 3.0f;
        fillRound(g, bx - ft, by - ft, bw + ft * 2.0f, bh + ft * 2.0f, 19.0f, accent);
        fillRound(g, bx, by, bw, bh, 16.0f, 0xFF111118u);
        drawText(g, L"SPAWN BY MODEL NAME", bx + bw * 0.06f, by + bh * 0.10f, 15.0f, accent, 0, 0, bw * 0.88f);
        const std::wstring shown = d.textBuf.empty() ? std::wstring(L"(type model name)") : widen(d.textBuf + "_");
        drawText(g, shown, bx + bw * 0.06f, by + bh * 0.36f, 19.0f, d.textBuf.empty() ? C_MUTED : C_TEXT, 0, 0,
                 bw * 0.88f);
        drawText(g, L"Enter Spawn  Bksp Delete  Esc Cancel", bx + bw * 0.06f, by + bh * 0.78f, 11.5f, C_DIM, 0, 0,
                 bw * 0.88f);
    }

    // Copy Bitmap (ARGB bytes B,G,R,A) to RGBA output.
    Rect r(0, 0, kW, kH);
    BitmapData data;
    if (bmp.LockBits(&r, ImageLockModeRead, PixelFormat32bppARGB, &data) == Ok) {
        const uint8_t* scan = static_cast<const uint8_t*>(data.Scan0);
        for (int y = 0; y < kH; ++y) {
            const uint8_t* src = scan + static_cast<size_t>(y) * static_cast<size_t>(data.Stride);
            uint8_t* dst = out + static_cast<size_t>(y) * kW * 4u;
            for (int x = 0; x < kW; ++x) {
                dst[x * 4 + 0] = src[x * 4 + 2];
                dst[x * 4 + 1] = src[x * 4 + 1];
                dst[x * 4 + 2] = src[x * 4 + 0];
                dst[x * 4 + 3] = src[x * 4 + 3];
            }
        }
        bmp.UnlockBits(&data);
    }
}

void warpToTexture(const uint8_t* flatRgba, uint32_t* outBgra) {
    // Inverse homography: destination normalized (nx, ny) -> source unit (u, v).
    static const double H[3][3] = {
        {5.8626546, 0.42998621, -2.4168048},
        {-0.14847055, 1.72239898, -0.23248327},
        {0.27202778, -0.03257413, 1.0},
    };
    for (int y = 0; y < kTexH; ++y) {
        const double ny = static_cast<double>(kBBoxY) + (static_cast<double>(y) + 0.5) / kTexH * kBBoxH;
        for (int x = 0; x < kTexW; ++x) {
            const double nx = static_cast<double>(kBBoxX) + (static_cast<double>(x) + 0.5) / kTexW * kBBoxW;
            const double w = H[2][0] * nx + H[2][1] * ny + H[2][2];
            if (w <= 1e-12) {
                outBgra[y * kTexW + x] = 0u;
                continue;
            }
            double u = (H[0][0] * nx + H[0][1] * ny + H[0][2]) / w;
            double v = (H[1][0] * nx + H[1][1] * ny + H[1][2]) / w;
            if (u < -0.02 || u > 1.02 || v < -0.02 || v > 1.02) {
                outBgra[y * kTexW + x] = 0u;
                continue;
            }
            if (u < 0.0) u = 0.0;
            if (u > 1.0) u = 1.0;
            if (v < 0.0) v = 0.0;
            if (v > 1.0) v = 1.0;
            const double fx = u * (kW - 1);
            const double fy = v * (kH - 1);
            int x0 = static_cast<int>(fx);
            int y0 = static_cast<int>(fy);
            if (x0 >= kW - 1) x0 = kW - 2;
            if (y0 >= kH - 1) y0 = kH - 2;
            if (x0 < 0) x0 = 0;
            if (y0 < 0) y0 = 0;
            const double tx = fx - x0;
            const double ty = fy - y0;
            const uint8_t* p00 = flatRgba + (static_cast<size_t>(y0) * kW + x0) * 4u;
            const uint8_t* p10 = p00 + 4u;
            const uint8_t* p01 = p00 + kW * 4u;
            const uint8_t* p11 = p01 + 4u;
            double c[4];
            for (int k = 0; k < 4; ++k) {
                const double top = p00[k] * (1.0 - tx) + p10[k] * tx;
                const double bot = p01[k] * (1.0 - tx) + p11[k] * tx;
                c[k] = top * (1.0 - ty) + bot * ty;
            }
            const int a = static_cast<int>(c[3] + 0.5);
            if (a <= 0) {
                outBgra[y * kTexW + x] = 0u;
                continue;
            }
            const int r = static_cast<int>(c[0] * a / 255.0 + 0.5);
            const int g = static_cast<int>(c[1] * a / 255.0 + 0.5);
            const int bl = static_cast<int>(c[2] * a / 255.0 + 0.5);
            outBgra[y * kTexW + x] = (static_cast<uint32_t>(a) << 24) | (static_cast<uint32_t>(r) << 16) |
                                     (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(bl);
        }
    }
}

}  // namespace phoneui
