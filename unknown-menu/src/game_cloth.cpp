// Project Unknown - clothes and weapons through the game's own code (GTA VI 1.0.2.1).
// The ViceHook SDK calls giveWeapon and pedWornEquip returned FALSE on this build, so
// these go through the routes Kerosene (ACDevkit, MIT) proved in game:
//   clothes: 0x01A67930 BuildItemKey, 0x007A0E80 RequestMetaPedAsset, 0x019E4DD0
//            IsMetaPedAssetResident, then the script command 0x33E80177B03DA5B6.
//   weapons: VI_GIVE_ITEM_TO_PED_ASYNC (0xF6B90B9A3B4F8493) with the calling script's
//            task token, then HAS_PED_GOT_WEAPON and SET_CURRENT_PED_WEAPON.
#include "game.h"

#include <windows.h>

#ifdef _WIN32
#include <intrin.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

#include "vh.h"

namespace game {
namespace {

constexpr uint32_t kBuild = 1794606036u;  // 1.0.2.1 PE timestamp
constexpr uint64_t kKeyRva = 0x01A67930, kResidentRva = 0x019E4DD0, kRequestRva = 0x007A0E80;
constexpr uint64_t kPinRva = 0x381A110, kUnpinRva = 0x205D410;
constexpr uint64_t kResolveRva = 0x0526E340;  // ped reference -> CPed*
const uint8_t kResolveSig[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x86, 0x8F, 0x1C, 0xFB, 0x48, 0x85};
constexpr uint64_t kWearNative = 0x33E80177B03DA5B6ull;
constexpr uint64_t kGiveItemNative = 0xF6B90B9A3B4F8493ull;
constexpr uint64_t kVehicleTask = 0xB160382E3F59FF92ull;
constexpr uint64_t kHasGotWeapon = 0x770BD74372134FD0ull;
constexpr uint64_t kCarryingWeapon = 0x2BD74AAD0D65E791ull;
constexpr uint64_t kSetCurrentWeapon = 0xAB6883F352096D4Dull;

// First bytes of each game routine in 1.0.2.1 (a moved routine is never called).
const uint8_t kKeySig[] = {0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x44, 0x89, 0xC0, 0x44,
                           0x89, 0xC5, 0x89, 0x11, 0x44, 0x89, 0x49, 0x04, 0x66, 0xC7, 0x41, 0x09};
const uint8_t kResidentSig[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCE, 0x48, 0x8D,
                                0x7C, 0x24, 0x20, 0x48, 0x89, 0xF9, 0x48, 0x89, 0xF2, 0xE8};
const uint8_t kRequestSig[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x78, 0x4C, 0x89, 0xC8, 0x4C, 0x8B, 0x8C, 0x24, 0xB8,
                               0x00, 0x00, 0x00, 0x48, 0x89, 0xCF, 0x48, 0x8B, 0x8C, 0x24, 0xB0, 0x00, 0x00, 0x00};

struct Delegate {
    const void* ctx;
    uint64_t invoke, copy, destroy;
};
using KeyFn = uint8_t*(__fastcall*)(uint8_t*, uint32_t, uint32_t, uint32_t);
using ResidentFn = uint8_t(__fastcall*)(const uint8_t*);
using RequestFn = void*(__fastcall*)(uint8_t*, const uint8_t*, uint32_t, const float*, const Delegate*, const Delegate*);

uint64_t g_base = 0, g_imgLo = 0, g_imgHi = 0;
int g_state = 0;  // 0 unchecked, 1 ready, -1 no
uint32_t g_stamp = 0;

bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
}
uint64_t rd64(uint64_t p) { return readable(p, 8) ? *reinterpret_cast<uint64_t*>(p) : 0; }
uint32_t rd32(uint64_t p) { return readable(p, 4) ? *reinterpret_cast<uint32_t*>(p) : 0; }

bool imgReady() {
    if (g_state) return g_state > 0;
    g_state = -1;
    g_base = reinterpret_cast<uint64_t>(getGameBase());
    if (!g_base || !readable(g_base, 0x400)) return false;
    const uint32_t pe = rd32(g_base + 0x3C);
    if (pe < 0x40 || pe > 0x1000) return false;
    g_stamp = rd32(g_base + pe + 8);
    const uint32_t size = rd32(g_base + pe + 0x18 + 0x38);
    if (g_stamp != kBuild || !size) {
        logGame("game: build is not 1.0.2.1; clothes & weapon give use ViceHook calls");
        return false;
    }
    g_imgLo = g_base;
    g_imgHi = g_base + size;
    const struct { uint64_t rva; const uint8_t* sig; size_t n; const char* name; } list[] = {
        {kKeyRva, kKeySig, sizeof kKeySig, "item key"},
        {kResidentRva, kResidentSig, sizeof kResidentSig, "resident"},
        {kRequestRva, kRequestSig, sizeof kRequestSig, "request"},
        {kResolveRva, kResolveSig, sizeof kResolveSig, "ped resolve"},
    };
    for (const auto& s : list) {
        if (!readable(g_base + s.rva, s.n) || std::memcmp(reinterpret_cast<const void*>(g_base + s.rva), s.sig, s.n) != 0) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "game: %s routine does not match 1.0.2.1; off", s.name);
            logGame(buf);
            return false;
        }
    }
    g_state = 1;
    return true;
}

// ---- script program and type tokens (for the item give native) ----
int g_slot = -1;

uint64_t blockAt(int slot) {
#ifdef _WIN32
    return rd64(__readgsqword(0x58) + uint64_t(slot) * 8);
#else
    (void)slot;
    return 0;
#endif
}
bool inImage(uint64_t p) { return p >= g_imgLo && p < g_imgHi; }
uint64_t programVia(int slot) {
    const uint64_t blk = blockAt(slot);
    const uint64_t ctx = blk ? rd64(blk + 0x1478) : 0;
    const uint64_t vt = ctx && readable(ctx, 8) ? rd64(ctx) : 0;
    const uint64_t f4 = vt && inImage(vt) ? rd64(vt + 0x20) : 0;
    if (!f4 || !inImage(f4)) return 0;
    const uint64_t prog = reinterpret_cast<uint64_t (*)(uint64_t)>(f4)(ctx);
    const uint32_t count = prog ? rd32(prog + 0x144) : 0;
    return (count > 0 && count <= 64 && readable(rd64(prog + 0x148), 24)) ? prog : 0;
}
uint64_t currentProgram() {
    if (!imgReady()) return 0;
    if (g_slot >= 0) {
        if (const uint64_t p = programVia(g_slot)) return p;
    }
    for (int k = 0; k < 128; ++k) {
        if (const uint64_t p = programVia(k)) {
            g_slot = k;
            return p;
        }
    }
    return 0;
}
uint32_t tokenFor(uint64_t prog, uint64_t typeHash) {
    struct K { uint64_t prog, hash; uint32_t tok; };
    static std::vector<K> known;
    for (const K& k : known)
        if (k.prog == prog && k.hash == typeHash) return k.tok;
    uint32_t tok = 0;
    const uint64_t tab = rd64(prog + 0x148);
    const uint32_t count = std::min<uint32_t>(rd32(prog + 0x144), 64);
    for (uint32_t i = 0; i < count && !tok; ++i) {
        const uint64_t e = tab + i * 24ull;
        if (!readable(e, 24)) break;
        const uint64_t recs = rd64(rd64(e) + 0x30);
        const uint32_t base = rd32(e + 0x10), end = rd32(e + 0x14);
        if (!recs || end <= base || end - base > 200000) continue;
        for (uint32_t first = base; first < end && !tok; first += 1024) {
            const uint32_t n = std::min<uint32_t>(1024, end - first);
            const uint64_t blk = recs + uint64_t(first - base) * 136;
            if (!readable(blk, size_t(n) * 136)) break;
            for (uint32_t t = 0; t < n; ++t)
                if (*reinterpret_cast<uint64_t*>(blk + uint64_t(t) * 136 + 0x10) == typeHash) {
                    tok = first + t;
                    break;
                }
        }
    }
    if (known.size() > 256) known.clear();
    known.push_back({prog, typeHash, tok});
    return tok;
}
bool looksLikeProgram(uint64_t p) {
    if (!readable(p, 0x150)) return false;
    const uint32_t n = rd32(p + 0x144);
    return n > 0 && n <= 512 && readable(rd64(p + 0x148), 24);
}
uint64_t lenderFor(uint64_t prog, uint64_t hash) {
    struct K { uint64_t prog, hash, lender; };
    static std::vector<K> known;
    for (const K& k : known)
        if (k.prog == prog && k.hash == hash) return k.lender;
    uint64_t found = 0;
    std::vector<uint64_t> seen{prog}, queue{prog};
    for (size_t qi = 0; qi < queue.size() && qi < 64 && !found; ++qi) {
        const uint64_t at = queue[qi];
        const uint64_t tab = rd64(at + 0x148);
        const uint32_t n = std::min<uint32_t>(rd32(at + 0x144), 512);
        for (uint32_t i = 0; i < n && !found; ++i) {
            const uint64_t e = tab + i * 24ull;
            if (!readable(e, 24)) break;
            const uint64_t imp = rd64(e);
            if (!imp || std::find(seen.begin(), seen.end(), imp) != seen.end() || !looksLikeProgram(imp)) continue;
            seen.push_back(imp);
            if (tokenFor(imp, hash)) found = imp;
            else queue.push_back(imp);
        }
    }
    const uint64_t libs[] = {0x550000000ull, 0x548000000ull};
    for (uint64_t b : libs)
        if (!found && b != prog && looksLikeProgram(b) && tokenFor(b, hash)) found = b;
    if (known.size() > 64) known.clear();
    known.push_back({prog, hash, found});
    return found;
}
struct Lend {
    uint64_t at = 0, was = 0;
    bool begin(uint64_t lender) {
        const uint64_t blk = blockAt(g_slot);
        const uint64_t ctx = blk ? rd64(blk + 0x1478) : 0;
        const uint64_t vt = ctx && readable(ctx, 8) ? rd64(ctx) : 0;
        const uint64_t f4 = vt && inImage(vt) ? rd64(vt + 0x20) : 0;
        if (!f4 || !inImage(f4)) return false;
        auto ask = [&] { return reinterpret_cast<uint64_t (*)(uint64_t)>(f4)(ctx); };
        const uint64_t own = ask();
        if (!own) return false;
        auto tryAt = [&](uint64_t a) {
            if (!readable(a, 8) || rd64(a) != own) return false;
            *reinterpret_cast<uint64_t*>(a) = lender;
            if (ask() == lender) {
                at = a;
                was = own;
                return true;
            }
            *reinterpret_cast<uint64_t*>(a) = own;
            return false;
        };
        auto block = [&](int off) -> uint64_t {
            const uint64_t p = rd64(ctx + uint64_t(off));
            if (!p || p == ctx || p == own || inImage(p) || !readable(p, 0x100) || looksLikeProgram(p)) return 0;
            return p;
        };
        std::vector<int> firsts{0x48};
        for (int off = 8; off < 0x100; off += 8)
            if (off != 0x48) firsts.push_back(off);
        for (int f : firsts) {
            const uint64_t p = block(f);
            if (!p) continue;
            for (int s2 = 0; s2 < 0x100; s2 += 8)
                if (tryAt(p + uint64_t(s2))) return true;
        }
        for (int off = 8; off < 0x400; off += 8)
            if (tryAt(ctx + uint64_t(off))) return true;
        return false;
    }
    ~Lend() {
        if (at) *reinterpret_cast<uint64_t*>(at) = was;
    }
};
bool tokenOrLender(uint64_t& prog, uint64_t hash, uint32_t* token, uint64_t* lender) {
    *lender = 0;
    *token = tokenFor(prog, hash);
    for (int f = 0; f < 5 && !*token; ++f) {
        WAIT(0);
        if (const uint64_t p = currentProgram()) {
            prog = p;
            *token = tokenFor(prog, hash);
        }
    }
    if (*token) return true;
    const uint64_t l = lenderFor(prog, hash);
    *token = l ? tokenFor(l, hash) : 0;
    *lender = l;
    return *token != 0;
}
uint64_t resolveStrong(uint32_t handle) {
    const uint64_t blk = blockAt(g_slot);
    const uint64_t heap = blk ? rd64(blk + 0x1470) : 0;
    if (!heap) return 0;
    const uint64_t slots = rd64(heap + 0x1610);
    const uint32_t stride = rd32(heap + 0x161C);
    if (!slots || !stride) return 0;
    return rd64(slots + uint64_t((handle >> 4) & 0xFFFFFF) * stride) & 0x00FFFFFFFFFFFFFFull;
}

// One give through VI_GIVE_ITEM_TO_PED_ASYNC. True when the game took it.
bool itemGiveAsync(Entity ped, uint32_t item, uint64_t c3, uint64_t c4, uint64_t c5) {
    if (!imgReady()) return false;
    uint64_t prog = currentProgram();
    if (!prog) {
        logGame("loadout: no script program found for the item give");
        return false;
    }
    uint32_t token = 0;
    uint64_t lender = 0;
    if (!tokenOrLender(prog, kVehicleTask, &token, &lender)) {
        logGame("loadout: no item task type in this script program");
        return false;
    }
    Lend lend;
    if (lender && !lend.begin(lender)) {
        logGame("loadout: could not lend the item task type");
        return false;
    }
    nativeInit(kGiveItemNative);
    nativePush64(ped.a);
    nativePush64(ped.b);
    nativePush64(0);  // parent guid lo
    nativePush64(0);  // parent guid hi
    nativePush64(item);
    nativePush64(c3);
    nativePush64(c4);
    nativePush64(c5);
    nativePush64(0);
    nativePush64(token);
    const uint64_t task = nativeCall()[0];
    if (!readable(task, 0x40)) return false;
    uint64_t holder[4] = {};
    reinterpret_cast<void (*)(void*, void*)>(g_imgLo + kPinRva)(holder, reinterpret_cast<void*>(task));
    if (!uint32_t(holder[0])) return true;
    for (int frame = 0; frame < 90; ++frame) {
        const uint64_t at = resolveStrong(uint32_t(holder[0]));
        if (at && readable(at, 0x40)) {
            const uint32_t st = uint32_t((reinterpret_cast<const uint64_t*>(at)[2] >> 16) & 0xFF);
            if (st >= 5) {
                reinterpret_cast<void (*)(void*, void*)>(g_imgLo + kUnpinRva)(holder, nullptr);
                return st == 5;
            }
        }
        WAIT(0);
    }
    return true;  // left running; the caller checks whether the weapon arrived
}

}  // namespace

// ---- Items and clothes ----

// Builds the 12-byte MetaPed key for an item on a body gender (1 man, 0 woman).
// False when the game has no version of the item for that body.
bool buildItemKey(uint32_t item, uint32_t gender, uint32_t pack, uint8_t key[12]) {
    if (!imgReady() || !item) return false;
    alignas(16) uint8_t k[16] = {};
    int r = 0;
    __try {
        reinterpret_cast<KeyFn>(g_base + kKeyRva)(k, item, gender, pack);
        r = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = -1;
    }
    if (r != 1) return false;
    k[10] = 0x0F;  // every LOD
    uint32_t got = 0;
    std::memcpy(&got, k, 4);
    if (got != item) return false;
    std::memcpy(key, k, 12);
    return true;
}

static bool assetResident(const uint8_t key[12]) {
    if (!imgReady()) return false;
    int r = 0;
    __try {
        r = reinterpret_cast<ResidentFn>(g_base + kResidentRva)(key) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = -1;
    }
    return r == 1;
}

static bool requestAsset(const uint8_t key[12]) {
    if (!imgReady()) return false;
    alignas(16) uint8_t out[16] = {};
    alignas(16) float pos[4] = {};
    alignas(16) Delegate none[2] = {};
    int r = 0;
    __try {
        reinterpret_cast<RequestFn>(g_base + kRequestRva)(out, key, 0, pos, &none[0], &none[1]);
        r = std::memcmp(out, key, 12) == 0 ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = -1;
    }
    return r == 1;
}

// The body gender the game builds a ped's item keys with (1 man, 0 woman), read from its
// model field. -1 when it can't be read.
int bodyGender(Entity ped) {
    if (!imgReady() || !exists(ped)) return -1;
    using ResolveFn = uint64_t(__fastcall*)(const void*);
    alignas(16) uint64_t ref[2] = {ped.a, ped.b};
    uint64_t obj = 0;
    __try {
        obj = reinterpret_cast<ResolveFn>(g_base + kResolveRva)(ref);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        obj = 0;
    }
    if (!obj || !readable(obj + 0x20, 8)) return -1;
    const uint64_t mi = rd64(obj + 0x20);
    if (!mi || !readable(mi + 0x264, 4)) return -1;
    const uint32_t h = rd32(mi + 0x264);
    return (h != 0 && h != 0xF6A70676u) ? 1 : 0;
}

bool pedWearsItem(Entity ped, uint32_t item) {
    if (!exists(ped) || !item) return false;
    VhWornPiece buf[128] = {};
    const int n = pedWorn(ped, buf, 128);
    for (int i = 0; i < n && i < 128; ++i)
        if (buf[i].item == item) return true;
    return false;
}

// Loads the piece's asset and puts it on through the game's own equip command.
bool wearItemByKey(Entity ped, const uint8_t key[12]) {
    if (!imgReady() || !exists(ped)) return false;
    uint32_t item = 0, hi = 0;
    uint64_t lo = 0;
    std::memcpy(&item, key, 4);
    std::memcpy(&lo, key, 8);
    std::memcpy(&hi, key + 8, 4);
    const ULONGLONG t0 = GetTickCount64();
    ULONGLONG nextReq = 0;
    for (;;) {
        if (assetResident(key)) break;
        const ULONGLONG now = GetTickCount64();
        if (now >= nextReq) {
            requestAsset(key);
            nextReq = now + 1000;
        }
        if (now - t0 > 6000) break;
        WAIT(50);
    }
    for (int tries = 0; tries < 4; ++tries) {
        callNative<bool>(kWearNative, ped, lo, hi, true);
        for (int f = 0; f < 15; ++f) {
            WAIT(0);
            if (pedWearsItem(ped, item)) return true;
        }
    }
    return pedWearsItem(ped, item);
}

// ---- Own look 0 (repair an invisible character) ----
// From the old menu's looks.cpp: look 0 of the ped's model (its own default look) as a MetaPed
// key: ModelInfo 0x000BF810 (key -> number, record), DefaultLook 0x05B56080 (number, index ->
// 16-byte look key), the wardrobe's request (0x007A0E80) & resident check (0x019E4DD0), then
// OutfitRecord 0x02778940 (+0x3D8 stamp) & DirectEquipItem 0x019E4E60 (mode 2: the whole look).
constexpr uint64_t kModelRva = 0x000BF810, kLookRva = 0x05B56080, kRecordRva = 0x02778940, kDressRva = 0x019E4E60;
const uint8_t kModelSig[] = {0x56, 0x57, 0x55, 0x53, 0x48, 0x85, 0xC9, 0x74, 0x4B, 0x44, 0x8B, 0x15};
const uint8_t kLookSig[] = {0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCE, 0xC7, 0x41, 0x08, 0x00, 0x00, 0x03, 0xFF};
const uint8_t kRecordSig[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D, 0x74, 0x24, 0x28, 0x48, 0x89, 0xCA};
const uint8_t kDressSig[] = {0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x90, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xB4, 0x24, 0xD8, 0x00, 0x00, 0x00};
static_assert(sizeof(Delegate) == 32, "DirectEquipItem copies a delegate as 32 bytes");
using LookModelFn = uint64_t(__fastcall*)(uint64_t, uint32_t*, uint8_t);
using LookKeyFn = uint8_t*(__fastcall*)(uint8_t*, uint32_t, uint32_t);
using LookRecordFn = uint64_t(__fastcall*)(const uint8_t*);
using LookDressFn = uint8_t(__fastcall*)(uint64_t, const uint8_t*, uint8_t, uint64_t, const Delegate*, const Delegate*);

bool lookReady() {
    const struct { uint64_t rva; const uint8_t* sig; size_t n; } list[] = {
        {kModelRva, kModelSig, sizeof kModelSig},
        {kLookRva, kLookSig, sizeof kLookSig},
        {kRecordRva, kRecordSig, sizeof kRecordSig},
        {kDressRva, kDressSig, sizeof kDressSig},
    };
    for (const auto& s : list)
        if (!readable(g_base + s.rva, s.n) || std::memcmp(reinterpret_cast<const void*>(g_base + s.rva), s.sig, s.n) != 0) {
            logGame("look: own look routines do not match 1.0.2.1");
            return false;
        }
    return true;
}

bool wearOwnLook0(Entity ped, std::string* why) {
    if (!imgReady() || !exists(ped)) {
        if (why) *why = "no ped or game code";
        return false;
    }
    if (!lookReady()) {
        if (why) *why = "game code";
        return false;
    }
    alignas(16) uint64_t ref[2] = {ped.a, ped.b};
    uint64_t obj = 0;
    __try {
        obj = reinterpret_cast<uint64_t(__fastcall*)(const void*)>(g_base + kResolveRva)(ref);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        obj = 0;
    }
    const uint64_t info = obj && readable(obj + 0x20, 8) ? rd64(obj + 0x20) : 0;
    if (!obj || !info) {
        if (why) *why = "ped";
        return false;
    }
    const uint64_t modelKey = callNative<uint64_t>(0x6DEF2C9A2589560CULL, ped);  // GET_ENTITY_MODEL
    uint32_t number = 0x3FFFFF;
    uint64_t rec = 0;
    __try {
        rec = reinterpret_cast<LookModelFn>(g_base + kModelRva)(modelKey, &number, 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        rec = 0;
    }
    number &= 0x3FFFFF;
    if (!rec || number == 0x3FFFFF || rec != info) {
        if (why) *why = "this model has no looks";
        logGame("look: own look 0: this model has no looks the game can put on");
        return false;
    }
    const uint32_t filed = rd32(rec + 0x21C);
    alignas(16) uint8_t k16[16] = {};
    int got = 0;
    __try {
        reinterpret_cast<LookKeyFn>(g_base + kLookRva)(k16, number, 0);
        got = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        got = 0;
    }
    uint32_t id = 0, under = 0;
    std::memcpy(&id, k16, 4);
    std::memcpy(&under, k16 + 4, 4);
    if (!got || !filed || !id || under != filed) {
        if (why) *why = "no look 0";
        logGame("look: own look 0: this model has no look 0");
        return false;
    }
    uint8_t k12[12];
    std::memcpy(k12, k16, 12);
    const ULONGLONG t0 = GetTickCount64();
    ULONGLONG nextReq = 0;
    for (;;) {
        if (assetResident(k12)) break;
        const ULONGLONG now = GetTickCount64();
        if (now >= nextReq) {
            requestAsset(k12);
            nextReq = now + 1000;
        }
        if (now - t0 > 10000) break;
        WAIT(50);
    }
    bool taken = false;
    ULONGLONG nextTry = GetTickCount64() + 750;
    for (int guard = 0; guard < 400 && !taken; ++guard) {
        if (GetTickCount64() >= nextTry) {
            alignas(16) Delegate none[2] = {};
            int r = 2;
            __try {
                const uint64_t orec = reinterpret_cast<LookRecordFn>(g_base + kRecordRva)(k16);
                if (orec && readable(orec + 0x3D8, 8)) {
                    const uint64_t stamp = rd64(orec + 0x3D8);
                    r = reinterpret_cast<LookDressFn>(g_base + kDressRva)(obj, k16, 2, stamp, &none[0], &none[1]) ? 1 : 0;
                } else {
                    r = 2;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                r = -1;
            }
            if (r == 1) {
                taken = true;
                break;
            }
            if (r < 0) break;
            nextTry = GetTickCount64() + 250;
        }
        WAIT(50);
    }
    char buf[160];
    std::snprintf(buf, sizeof(buf), "look: own look 0 (id %08X) on model %016llX: %s", id,
                  static_cast<unsigned long long>(modelKey), taken ? "on" : "not taken");
    logGame(buf);
    if (!taken && why) *why = "the game did not take the look";
    return taken;
}

// Writes the ped's look as the outfits the game keeps for the story character (the safe-house
// mirror's script natives; the old menu's keepInSave, pull request #159): after a save & reload,
// and after a start without this menu, the game dresses the lead from these.
bool keepLookInSave(Entity ped, uint32_t characterHash, std::string* why) {
    if (!exists(ped) || !characterHash) {
        if (why) *why = "no ped or character";
        return false;
    }
    uint32_t name = 0;
    int look1 = 0, look2 = 0, fill1 = 0, fill2 = 0, keep1 = 0, keep2 = 0, step = 0;
    bool fault = false;
    __try {
        name = static_cast<uint32_t>(callNative<int32_t>(0x191BF9A5317725A0ull, characterHash, false));
        step = 1;
        look1 = callNative<int32_t>(0xF3C87E2F9F2FF6B1ull);
        step = 2;
        fill1 = callNative<int32_t>(0xC4A66B60B1AB2291ull, ped, look1) != 0 ? 1 : 0;
        step = 3;
        if (fill1) keep1 = callNative<int32_t>(0xFE3B247C095DE5E5ull, characterHash, look1, 0x3DB5F65Au) != 0 ? 1 : 0;
        callNative<void>(0x8D7FC24751107432ull, look1);
        step = 5;
        look2 = callNative<int32_t>(0xF3C87E2F9F2FF6B1ull);
        step = 6;
        fill2 = callNative<int32_t>(0x01905CE10F8F2159ull, ped, look2) != 0 ? 1 : 0;
        step = 7;
        if (fill2 && name) keep2 = callNative<int32_t>(0xFE3B247C095DE5E5ull, characterHash, look2, name) != 0 ? 1 : 0;
        callNative<void>(0x8D7FC24751107432ull, look2);
        step = 9;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fault = true;
    }
    const bool ok = !fault && keep1 == 1 && keep2 == 1;
    char buf[160];
    std::snprintf(buf, sizeof(buf), "look: kept in save (%s): name %08X, filled %d/%d, kept %d/%d, step %d%s",
                  characterHash == 0x072B3FF4u ? "Jason" : "Lucia", name, fill1, fill2, keep1, keep2, step,
                  fault ? ", FAULT" : ok ? "" : ", NOT kept");
    logGame(buf);
    if (!ok && why) *why = fault ? "the outfit calls faulted" : "the game did not take it";
    return ok;
}

// ---- Weapons ----

bool pedHasWeapon(Entity ped, uint32_t hash) {
    if (!exists(ped) || !hash) return false;
    if (nativeExists(kCarryingWeapon) && callNative<bool>(kCarryingWeapon, ped, hash)) return true;
    if (nativeExists(kHasGotWeapon) && callNative<bool>(kHasGotWeapon, ped, hash, 0, false)) return true;
    return false;
}

void equipWeapon(Entity ped, uint32_t hash) {
    if (!exists(ped) || !hash) return;
    if (nativeExists(kSetCurrentWeapon)) callNative<void>(kSetCurrentWeapon, ped, hash, true, 0, false, false, 0);
    WAIT(0);
}

// Gives one weapon as an inventory item (the game's own async give, with a swap when
// the weapon kind is full) and puts it in the player's hand.
bool giveWeaponItem(Entity ped, uint32_t hash) {
    if (!exists(ped) || !hash) return false;
    if (pedHasWeapon(ped, hash)) {
        equipWeapon(ped, hash);
        return true;
    }
    const uint64_t count1 = 1ull | (0xFFFFFFFFull << 32);
    const uint64_t reason = 0xE4DF46D5ull << 32;  // joaat("default")
    const uint64_t fitKeep = 0;                   // equip if there is room
    const uint64_t fitSwapRemove = 1ull | (2ull << 32);  // replace one of that kind and remove it
    const uint64_t fits[2] = {fitKeep, fitSwapRemove};
    for (int t = 0; t < 2; ++t) {
        if (!itemGiveAsync(ped, hash, count1, reason, fits[t])) continue;
        for (int i = 0; i < 30 && !pedHasWeapon(ped, hash); ++i) WAIT(0);
        if (pedHasWeapon(ped, hash)) {
            equipWeapon(ped, hash);
            return true;
        }
    }
    return pedHasWeapon(ped, hash);
}

}  // namespace game
