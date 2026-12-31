// Project Unknown - body shape controls through the game's own body setter (GTA VI 1.0.2.1).
// Ported from the old Project Unknown menu (src/bodyshape.cpp): the ped's body controls live in a
// parameter store (ped+0x9C ECS id -> entity -> component slots -> store); the store keeps a list
// of 12-byte entries {id, type, .., slot u16 at +0xA} at +0x20 (count at +0x50), and their float
// values at the frame pointer at +0x68. Body controls have type 0x2DEEFADD. The game's own setter
// 0x04F95310 (store, id, value) writes one. The installed ViceHook's pedBodySet returned FALSE on
// this game (menu.log: "body: 0 controls"), so the menu calls the setter directly.
#include "body_shape.h"

#include <windows.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game.h"
#include "vh.h"

extern void logGame(const char* text);

namespace bodymod {
namespace {

constexpr uint32_t kBuildStamp = 1794606036u;  // 1.0.2.1 PE timestamp
constexpr uint32_t kPedEntityRva = 0x0526E340;
constexpr uint32_t kEntityFromId = 0x04D9FA40, kSetParam = 0x04F95310;
constexpr uint32_t kType3 = 0x0ABC3B18, kType1 = 0x099A9FE8, kType2 = 0x0A95DF30;
constexpr uint32_t kBodyDof = 0x2DEEFADD;
constexpr size_t kEcsOff = 0x9C;

struct Sig {
    uint32_t rva;
    uint8_t n;
    uint8_t b[24];
};
const Sig kSigs[] = {
    {kPedEntityRva, 12, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x86, 0x8F, 0x1C, 0xFB, 0x48, 0x85}},
    {kEntityFromId, 16, {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x09, 0x48, 0x8B}},
    {kSetParam, 16, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58}},
    {0x0006D6C5, 20, {0x0F, 0xB6, 0x0D, 0x4C, 0x64, 0xB5, 0x0A, 0x01, 0xC9, 0x48, 0x8D, 0x0C, 0x49, 0x8A, 0x54, 0x08, 0x18, 0x80, 0xFA, 0x1E}},
    {0x0046EF37, 20, {0x0F, 0xB6, 0x0D, 0xAA, 0xB0, 0x53, 0x09, 0x01, 0xC9, 0x48, 0x8D, 0x0C, 0x49, 0x8A, 0x54, 0x08, 0x18, 0x80, 0xFA, 0x1E}},
    {0x00B496BD, 20, {0x0F, 0xB6, 0x0D, 0x6C, 0x48, 0xE1, 0x09, 0x0F, 0xB6, 0x8C, 0x08, 0xC0, 0x00, 0x00, 0x00, 0x48, 0x81, 0xF9, 0xFF, 0x00}},
};

uintptr_t g_base = 0;
int g_state = 0;  // 0 not checked, 1 usable, -1 not usable
bool g_faulted = false;

bool peek(uintptr_t a, void* out, size_t n) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(a), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
template <class T>
bool rd(uintptr_t a, T& v) {
    return a > 0x10000 && peek(a, &v, sizeof(T));
}
bool sigOk(const Sig& s) {
    uint8_t now[24] = {};
    if (!peek(g_base + s.rva, now, 24)) return false;
    if (std::memcmp(now, s.b, s.n) == 0) return true;
    // The larp launcher patches some routine entries with a jump; the bytes after stay the same.
    if (now[0] == 0xE9 && std::memcmp(now + 5, s.b + 5, s.n - 5) == 0) return true;
    return false;
}
bool check() {
    if (g_state) return g_state > 0;
    g_state = -1;
    g_base = reinterpret_cast<uintptr_t>(getGameBase());
    if (!g_base) return false;
    uint32_t pe = 0, stamp = 0;
    if (!rd(g_base + 0x3C, pe) || pe < 0x40 || pe > 0x1000 || !rd(g_base + pe + 8, stamp) || stamp != kBuildStamp) {
        logGame("body: game build is not 1.0.2.1; body sliders use ViceHook only");
        return false;
    }
    for (const Sig& s : kSigs) {
        if (!sigOk(s)) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "body: game body code at %08X does not match 1.0.2.1; body sliders off", s.rva);
            logGame(buf);
            return false;
        }
    }
    g_state = 1;
    return true;
}

uintptr_t guardedEntity(uint32_t id) {
    __try {
        return reinterpret_cast<uintptr_t (*)(uint32_t)>(g_base + kEntityFromId)(id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faulted = true;
        return 0;
    }
}
bool guardedSet(uintptr_t store, uint32_t id, float v) {
    __try {
        reinterpret_cast<void (*)(uintptr_t, uint32_t, float)>(g_base + kSetParam)(store, id, v);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_faulted = true;
        return false;
    }
}
uintptr_t pedObject(Entity ped) {
    alignas(16) uint64_t ref[2] = {ped.a, ped.b};
    uintptr_t out = 0;
    __try {
        out = reinterpret_cast<uintptr_t (__fastcall*)(const void*)>(g_base + kPedEntityRva)(ref);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        out = 0;
    }
    return out;
}

// A component of an object by its type: six candidate slots at +0x18 + type * 6, 0x1E meaning none; the slot's
// pointer is at +0xA0 + slot * 8.
uintptr_t component(uintptr_t obj, size_t type) {
    for (int k = 0; k < 6; ++k) {
        uint8_t s = 0;
        if (!rd(obj + 0x18 + type * 6 + k, s)) return 0;
        if (s != 0x1E) {
            uintptr_t v = 0;
            return rd(obj + 0xA0 + size_t(s) * 8, v) ? v : 0;
        }
    }
    return 0;
}
uintptr_t storeOf(uintptr_t ped) {
    uint32_t ecs = 0;
    if (!ped || !rd(ped + kEcsOff, ecs) || !ecs) return 0;
    const uintptr_t ent = guardedEntity(ecs);
    uint8_t t3 = 0, t1 = 0, t2 = 0;
    if (!ent || !rd(g_base + kType3, t3) || !rd(g_base + kType1, t1) || !rd(g_base + kType2, t2)) return 0;
    const uintptr_t x = component(ent, t3);
    uintptr_t obj = 0, c = 0, s = 0;
    if (!x || !rd(x + 8, obj) || !obj) return 0;
    const uintptr_t a = component(obj, t1);
    uint8_t i = 0xFF;
    if (!a || !rd(a + 0x18, c) || !c || !rd(c + 0xC0 + t2, i) || i == 0xFF || !rd(c + 0x10 + size_t(i) * 8, s)) return 0;
    return s;
}

// The store's body controls: each entry {id, type, .., slot u16 at +0xA}; values at frame + slot * 4.
bool readControl(uintptr_t s, uint32_t id, float* out) {
    uintptr_t list = 0, frame = 0;
    uint32_t n = 0;
    if (!s || !rd(s + 0x20, list) || !rd(s + 0x50, n) || n == 0 || n > 50000) return false;
    if (!rd(s + 0x68, frame) || !frame) return false;
    for (uint32_t k = 0; k < n; ++k) {
        uint32_t cid = 0, ty = 0;
        uint16_t slot = 0;
        if (!rd(list + k * 12, cid) || !rd(list + k * 12 + 4, ty) || !rd(list + k * 12 + 0xA, slot)) return false;
        if (ty != kBodyDof || cid != id) continue;
        float v = 0.f;
        if (!rd(frame + size_t(slot) * 4, v) || !std::isfinite(v)) return false;
        *out = v;
        return true;
    }
    return false;
}

int countIn(uintptr_t s) {
    uintptr_t list = 0;
    uint32_t n = 0;
    if (!s || !rd(s + 0x20, list) || !rd(s + 0x50, n) || n > 50000) return -1;
    int c = 0;
    for (uint32_t k = 0; k < n; ++k) {
        uint32_t ty = 0;
        if (!rd(list + k * 12 + 4, ty)) return -1;
        if (ty == kBodyDof) ++c;
    }
    return c;
}

}  // namespace

bool setControl(Entity ped, uint32_t id, float value) {
    if (g_faulted || !check() || !game::exists(ped) || !std::isfinite(value)) return false;
    const uintptr_t obj = pedObject(ped);
    if (!obj) return false;
    const uintptr_t store = storeOf(obj);
    if (!store) return false;
    float now = 0.f;
    if (!readControl(store, id, &now)) return false;  // this body has no such control
    if (std::fabs(now - value) <= 1e-4f) return true;
    return guardedSet(store, id, value);
}

int controlCount(Entity ped) {
    if (g_faulted || !check() || !game::exists(ped)) return -1;
    const uintptr_t obj = pedObject(ped);
    if (!obj) return -1;
    const uintptr_t store = storeOf(obj);
    return store ? countIn(store) : -1;
}

}  // namespace bodymod
