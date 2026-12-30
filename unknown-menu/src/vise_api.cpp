// Project Unknown - direct bindings to VISE 1.2.1 core C API tables
// (vise_core_get_weapon_tuning_api_v1 and vise_core_get_timecycle_api_v1).
#include "vise_api.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "vise_gameui.hpp"

namespace puapi {
namespace {

constexpr int32_t kOk = 0;
constexpr vise_status_t VISE_OK = 0;
constexpr vise_status_t VISE_ERR_INVALID_ARG = 1;
constexpr vise_status_t VISE_ERR_NOT_SUPPORTED = 3;
constexpr vise_status_t VISE_ERR_NOT_FOUND = 6;
constexpr vise_status_t VISE_ERR_UNAVAILABLE = 7;

struct TuningFieldDesc {
    uint32_t size;
    uint32_t field_id;
    uint32_t scalar_type;
    uint32_t target_block;
    uint32_t byte_offset;
    uint32_t flags;
    double min_value;
    double max_value;
    char name[64];
};
static_assert(sizeof(TuningFieldDesc) == 104, "VISE weapon tuning descriptor size");

struct TuningValue {
    uint32_t size;
    uint32_t scalar_type;
    float f32_value;
    uint32_t u32_value;
    int32_t i32_value;
    uint32_t reserved0;
};
static_assert(sizeof(TuningValue) == 24, "VISE weapon tuning value size");

struct TuningApi {
    uint32_t size;
    uint32_t version;
    void* ctx;
    int32_t (*is_available)(void*);
    int32_t (*list_fields)(void*, TuningFieldDesc*, uint32_t, uint32_t*);
    int32_t (*find_field)(void*, const char*, TuningFieldDesc*);
    int32_t (*list_weapons)(void*, uint32_t*, uint32_t, uint32_t*);
    int32_t (*get_field)(void*, uint32_t, uint32_t, TuningValue*);
    int32_t (*get_original_field)(void*, uint32_t, uint32_t, TuningValue*);
    int32_t (*set_field)(void*, uint64_t, uint32_t, uint32_t, const TuningValue*, uint32_t);
    int32_t (*reset_field)(void*, uint64_t, uint32_t, uint32_t);
    uint32_t (*clear_owner)(void*, uint64_t);
    uint32_t (*reset_all)(void*);
    int32_t (*stats)(void*, void*);
};
static_assert(sizeof(TuningApi) == 104, "VISE weapon tuning API table size");

struct TimecycleModifierInfo {
    uint32_t size;
    uint32_t name_hash;
    int32_t index;
    uint32_t var_count;
    uint32_t flags;
    int32_t priority;
    int32_t curve_index;
    float strength_scale;
    uint16_t child_count;
    uint16_t reserved0;
    uint32_t reserved1;
};
static_assert(sizeof(TimecycleModifierInfo) == 40, "VISE timecycle modifier info size");

struct TimecycleModifierPush {
    uint32_t size;
    uint32_t modifier_hash;
    float strength;
    float fade_seconds;
    int32_t priority;
    int32_t layer_order;
    char id[64];
    const char* modifier_name;
};
static_assert(sizeof(TimecycleModifierPush) == 96, "VISE timecycle modifier push size");

struct TimecycleApi {
    uint32_t size;
    uint32_t version;
    void* ctx;
    int32_t (*is_available)(void*);
    int32_t (*status)(void*, char*, uint32_t);
    int32_t (*get_script_state)(void*, void*);
    int32_t (*find_modifier)(void*, uint32_t, const char*, TimecycleModifierInfo*);
    int32_t (*list_modifiers)(void*, void*, uint32_t, uint32_t*);
    int32_t (*list_active_modifiers)(void*, void*, uint32_t, uint32_t*);
    int32_t (*get_var)(void*, uint32_t, const char*, void*);
    int32_t (*push_modifier)(void*, uint64_t, const TimecycleModifierPush*);
    int32_t (*remove_modifier)(void*, uint64_t, const char*, float);
    int32_t (*set_var_override)(void*, uint64_t, const void*);
    int32_t (*remove_var_override)(void*, uint64_t, const char*, uint32_t, const char*, float);
    int32_t (*apply_preset_json)(void*, uint64_t, const char*, uint32_t, float, char*, uint32_t);
    uint32_t (*clear_owner)(void*, uint64_t);
    int32_t (*stats)(void*, void*);
};
static_assert(sizeof(TimecycleApi) == 128, "VISE timecycle API table size");

using GetApiFn = int (*)(void*, uint32_t);

HMODULE g_core = nullptr;
bool g_initTried = false;
TuningApi g_tuning{};
TimecycleApi g_tc{};
bool g_tuningLoaded = false;
bool g_tcLoaded = false;

// ---- VISE GameUI phone app -------------------------------------------------
#include "phone_icon.inc"

void (*g_logSink)(const char*) = nullptr;
using GetGameUiFn = int (*)(void*, uint32_t);
GetGameUiFn g_getGameUi = nullptr;
vise_gameui_api_v1 g_gui{};
bool g_guiTried = false;
bool g_guiReady = false;
bool g_guiFailed = false;
bool g_guiWaitLogged = false;
uint32_t g_appId = 0;
uint64_t g_iconKey = 0;
uint32_t g_iconAccent = 0;
int g_iconSlot = 0;
ULONGLONG g_nextAppTry = 0;
ULONGLONG g_nextIconTry = 0;
ULONGLONG g_lastAddLog = 0;
vise_status_t g_lastAddStatus = 0;
ULONGLONG g_nextPollLog = 0;
ULONGLONG g_lastOverlayLog = 0;

void logLine(const char* fmt, ...) {
    if (!g_logSink) return;
    char buf[768];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    g_logSink(buf);
}

bool hasGuiField(size_t offset, size_t size) {
    return g_guiReady && g_gui.size >= offset + size;
}

bool ensureGameUi() {
    if (g_guiReady) return true;
    if (g_guiFailed) return false;
    if (!g_core) g_core = GetModuleHandleW(L"vise_core.dll");
    if (!g_core) return false;
    if (!g_guiTried) {
        g_guiTried = true;
        g_getGameUi = reinterpret_cast<GetGameUiFn>(
            reinterpret_cast<void*>(GetProcAddress(g_core, "vise_core_get_gameui_api")));
        if (!g_getGameUi) {
            logLine("phoneapp: VISE gameui API not found in vise_core.dll");
            g_guiFailed = true;
            return false;
        }
    }
    if (!g_getGameUi) return false;
    std::memset(&g_gui, 0, sizeof(g_gui));
    const int ok = g_getGameUi(&g_gui, static_cast<uint32_t>(sizeof(g_gui)));
    if (ok == 0 || g_gui.size < sizeof(uint32_t)) {
        if (!g_guiWaitLogged) {
            g_guiWaitLogged = true;
            logLine("phoneapp: waiting for the VISE gameui table");
        }
        return false;
    }
    const bool base = g_gui.version == VISE_GAMEUI_API_VERSION && g_gui.available != 0 && g_gui.ctx &&
                      g_gui.phone_app_add && g_gui.phone_app_poll && g_gui.phone_is_open && g_gui.phone_screen_rect;
    if (!base) {
        logLine("phoneapp: VISE gameui phone API unavailable (available=%u version=%u table=%u)", g_gui.available,
                g_gui.version, g_gui.size);
        g_guiFailed = true;
        return false;
    }
    g_guiReady = true;
    const char* status = nullptr;
    if (g_gui.status) g_gui.status(g_gui.ctx, &status);
    char shortStatus[260] = {};
    if (status) std::snprintf(shortStatus, sizeof(shortStatus), "%.250s", status);
    logLine("phoneapp: VISE gameui ready (table=%u)%s%s", g_gui.size, status ? "; " : "", shortStatus);
    return true;
}

void buildPhoneIcon(uint32_t accentRgb, uint8_t* rgba) {
    const uint8_t tileR = 18, tileG = 18, tileB = 26;
    const uint8_t accR = static_cast<uint8_t>((accentRgb >> 16) & 0xFFu);
    const uint8_t accG = static_cast<uint8_t>((accentRgb >> 8) & 0xFFu);
    const uint8_t accB = static_cast<uint8_t>(accentRgb & 0xFFu);
    const int count = kPhoneIconSize * kPhoneIconSize;
    for (int i = 0; i < count; ++i) {
        const uint32_t mix = kPhoneIconRA[i * 2];
        const uint32_t inv = 255u - mix;
        rgba[i * 4 + 0] = static_cast<uint8_t>((tileR * inv + accR * mix) / 255u);
        rgba[i * 4 + 1] = static_cast<uint8_t>((tileG * inv + accG * mix) / 255u);
        rgba[i * 4 + 2] = static_cast<uint8_t>((tileB * inv + accB * mix) / 255u);
        rgba[i * 4 + 3] = kPhoneIconRA[i * 2 + 1];
    }
}

bool uploadPhoneIcon(uint32_t accentRgb) {
    if (!ensureGameUi()) return false;
    if (!hasGuiField(offsetof(vise_gameui_api_v1, picture_rgba), sizeof(g_gui.picture_rgba)) || !g_gui.picture_rgba)
        return false;
    static uint8_t pixels[kPhoneIconSize * kPhoneIconSize * 4];
    buildPhoneIcon(accentRgb, pixels);
    // Alternate between two picture names so each new theme color gets a new
    // key. The phone home tile then loads the new texture instead of keeping
    // the old one, and only two picture slots are used.
    static const char* const kIconNames[2] = {"project_unknown_icon_a", "project_unknown_icon_b"};
    const int slot = (g_iconKey == 0) ? 0 : (g_iconSlot == 0 ? 1 : 0);
    uint64_t key = 0;
    const vise_status_t st = g_gui.picture_rgba(g_gui.ctx, kIconNames[slot], static_cast<uint32_t>(kPhoneIconSize),
                                                static_cast<uint32_t>(kPhoneIconSize), pixels, sizeof(pixels), &key);
    if (st == VISE_OK && key != 0) {
        g_iconKey = key;
        g_iconAccent = accentRgb;
        g_iconSlot = slot;
        return true;
    }
    if (g_nextIconTry == 0) {
        g_nextIconTry = GetTickCount64() + 5000;
        logLine("phoneapp: icon upload failed status=%d", static_cast<int>(st));
    }
    return false;
}

void ensureInit() {
    if (g_initTried) return;
    g_initTried = true;
    g_core = GetModuleHandleW(L"vise_core.dll");
    if (!g_core) return;

    auto tuneFn = reinterpret_cast<GetApiFn>(reinterpret_cast<void*>(
        GetProcAddress(g_core, "vise_core_get_weapon_tuning_api_v1")));
    if (tuneFn) {
        std::memset(&g_tuning, 0, sizeof(g_tuning));
        g_tuning.size = sizeof(g_tuning);
        if (tuneFn(&g_tuning, sizeof(g_tuning)) != 0 && g_tuning.is_available && g_tuning.find_field &&
            g_tuning.set_field && g_tuning.clear_owner) {
            g_tuningLoaded = true;
        }
    }

    auto tcFn = reinterpret_cast<GetApiFn>(reinterpret_cast<void*>(
        GetProcAddress(g_core, "vise_core_get_timecycle_api_v1")));
    if (tcFn) {
        std::memset(&g_tc, 0, sizeof(g_tc));
        g_tc.size = sizeof(g_tc);
        if (tcFn(&g_tc, sizeof(g_tc)) != 0 && g_tc.is_available && g_tc.find_modifier && g_tc.push_modifier &&
            g_tc.clear_owner) {
            g_tcLoaded = true;
        }
    }
}

}  // namespace

bool tuningReady() {
    ensureInit();
    if (!g_tuningLoaded) return false;
    return g_tuning.is_available(g_tuning.ctx) != 0;
}

bool findTuningField(const char* name, uint32_t* fieldId, uint32_t* scalarType) {
    ensureInit();
    if (!g_tuningLoaded || !name || !fieldId || !scalarType) return false;
    TuningFieldDesc desc{};
    desc.size = sizeof(desc);
    if (g_tuning.find_field(g_tuning.ctx, name, &desc) != kOk) return false;
    *fieldId = desc.field_id;
    *scalarType = desc.scalar_type;
    return true;
}

bool setTuningF32(uint64_t ownerId, uint32_t weaponHash, uint32_t fieldId, uint32_t scalarType, float value) {
    ensureInit();
    if (!g_tuningLoaded || !tuningReady()) return false;
    TuningValue v{};
    v.size = sizeof(v);
    v.scalar_type = scalarType;
    v.f32_value = value;
    // VISE_WEAPON_TUNING_SET_CLAMP = 1.
    return g_tuning.set_field(g_tuning.ctx, ownerId, weaponHash, fieldId, &v, 1u) == kOk;
}

uint32_t clearTuningOwner(uint64_t ownerId) {
    ensureInit();
    if (!g_tuningLoaded || !g_tuning.clear_owner) return 0;
    return g_tuning.clear_owner(g_tuning.ctx, ownerId);
}

bool timecycleReady() {
    ensureInit();
    if (!g_tcLoaded) return false;
    return g_tc.is_available(g_tc.ctx) != 0;
}

bool hasTimecycleModifier(const char* name) {
    ensureInit();
    if (!g_tcLoaded || !name) return false;
    TimecycleModifierInfo info{};
    info.size = sizeof(info);
    return g_tc.find_modifier(g_tc.ctx, 0u, name, &info) == kOk;
}

bool pushTimecycleModifier(uint64_t ownerId, const char* modifierName, const char* layerId, float strength,
                           float fadeSeconds) {
    ensureInit();
    if (!g_tcLoaded || !modifierName || !layerId || !timecycleReady()) return false;
    TimecycleModifierPush req{};
    req.size = sizeof(req);
    req.modifier_hash = 0u;
    req.strength = strength;
    req.fade_seconds = fadeSeconds;
    req.priority = -1;
    req.layer_order = 0;
    std::strncpy(req.id, layerId, sizeof(req.id) - 1u);
    req.modifier_name = modifierName;
    return g_tc.push_modifier(g_tc.ctx, ownerId, &req) == kOk;
}

uint32_t clearTimecycleOwner(uint64_t ownerId) {
    ensureInit();
    if (!g_tcLoaded || !g_tc.clear_owner) return 0;
    return g_tc.clear_owner(g_tc.ctx, ownerId);
}

void setLogSink(void (*fn)(const char*)) { g_logSink = fn; }

bool phoneAppEnsure(uint32_t accentRgb, uint32_t* outId) {
    if (outId) *outId = 0;
    if (!ensureGameUi()) return false;
    if (g_appId != 0) {
        phoneAppSetAccent(accentRgb);
        if (outId) *outId = g_appId;
        return true;
    }
    const ULONGLONG now = GetTickCount64();
    if (now < g_nextAppTry) return false;
    g_nextAppTry = now + 1500;
    if (g_iconKey == 0 || g_iconAccent != accentRgb) {
        if (!uploadPhoneIcon(accentRgb)) return false;
    }
    uint32_t id = 0;
    const vise_status_t st = g_gui.phone_app_add(g_gui.ctx, "project_unknown", "Project Unknown", g_iconKey, &id);
    if (id != 0 && (st == VISE_OK || st == VISE_ERR_UNAVAILABLE)) {
        g_appId = id;
        g_lastAddStatus = st;
        logLine("phoneapp: app registered id=%u (%s)", id, st == VISE_OK ? "live" : "queued for phone open");
        if (outId) *outId = id;
        return true;
    }
    if (st != g_lastAddStatus || now - g_lastAddLog >= 15000) {
        g_lastAddStatus = st;
        g_lastAddLog = now;
        logLine("phoneapp: app add failed status=%d id=%u", static_cast<int>(st), id);
    }
    return false;
}

void phoneAppSetAccent(uint32_t accentRgb) {
    if (g_appId == 0 || g_iconAccent == accentRgb) return;
    const ULONGLONG now = GetTickCount64();
    if (now < g_nextIconTry) return;
    g_nextIconTry = now + 1000;
    if (!uploadPhoneIcon(accentRgb)) return;
    // Registering the same app name again updates the existing tile's icon
    // key (and keeps its id and unread dot).
    uint32_t id = 0;
    const vise_status_t st =
        g_gui.phone_app_add(g_gui.ctx, "project_unknown", "Project Unknown", g_iconKey, &id);
    if (st == VISE_OK || st == VISE_ERR_UNAVAILABLE) logLine("phoneapp: icon color updated");
    else logLine("phoneapp: icon color update add status=%d", static_cast<int>(st));
}

uint32_t phoneAppPollOpened() {
    if (g_appId == 0 || !g_guiReady) return 0;
    uint32_t opened = 0;
    const vise_status_t st = g_gui.phone_app_poll(g_gui.ctx, g_appId, &opened);
    if (st == VISE_OK && opened != 0) return opened;
    if (st != VISE_OK && st != VISE_ERR_NOT_SUPPORTED) {
        const ULONGLONG now = GetTickCount64();
        if (now >= g_nextPollLog) {
            g_nextPollLog = now + 10000;
            logLine("phoneapp: app poll status=%d", static_cast<int>(st));
        }
    }
    return 0;
}

bool phoneIsOpen() {
    if (!g_guiReady) return false;
    int32_t open = 0;
    return g_gui.phone_is_open(g_gui.ctx, &open) == VISE_OK && open != 0;
}

bool phoneOverlaySet(bool active) {
    if (!ensureGameUi()) return false;
    if (!hasGuiField(offsetof(vise_gameui_api_v1, phone_overlay_set), sizeof(g_gui.phone_overlay_set)) ||
        !g_gui.phone_overlay_set)
        return false;
    if (active && g_appId == 0) return false;
    const vise_status_t st = active
        ? g_gui.phone_overlay_set(g_gui.ctx, g_appId, 1, "Project Unknown")
        : g_gui.phone_overlay_set(g_gui.ctx, g_appId, 0, nullptr);
    if (st != VISE_OK) {
        const ULONGLONG now = GetTickCount64();
        if (now >= g_lastOverlayLog) {
            g_lastOverlayLog = now + 5000;
            logLine("phoneapp: overlay %s status=%d", active ? "claim" : "release", static_cast<int>(st));
        }
        return false;
    }
    return true;
}

bool phoneSetScreenRect(float x, float y, float w, float h) {
    if (!ensureGameUi()) return false;
    if (!hasGuiField(offsetof(vise_gameui_api_v1, phone_set_screen_rect), sizeof(g_gui.phone_set_screen_rect)) ||
        !g_gui.phone_set_screen_rect)
        return false;
    return g_gui.phone_set_screen_rect(g_gui.ctx, x, y, w, h) == VISE_OK;
}

PhoneRect phoneScreenRect() {
    PhoneRect r;
    if (!g_guiReady || !g_gui.phone_screen_rect) return r;
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    if (g_gui.phone_screen_rect(g_gui.ctx, &x, &y, &w, &h) != VISE_OK) return r;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w) || !std::isfinite(h) || w <= 0.01f || h <= 0.01f)
        return r;
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    return r;
}

}  // namespace puapi
