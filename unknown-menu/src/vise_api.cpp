// Project Unknown - direct bindings to the VISE 1.2.1 core weapon tuning C API table.
#include "vise_api.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdio>
#include <cstring>

namespace puapi {
namespace {

constexpr int32_t kOk = 0;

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

using GetApiFn = int (*)(void*, uint32_t);

HMODULE g_core = nullptr;
bool g_initTried = false;
TuningApi g_tuning{};
bool g_tuningLoaded = false;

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

}  // namespace puapi
