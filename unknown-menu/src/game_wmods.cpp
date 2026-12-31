// Project Unknown - weapon customization through the game's inventory (GTA VI 1.0.2.1).
// Parts, attachments, colours and variants are booked into the gun's own item slots and
// fitted the way the game fits them. The route is ported from Kerosene / Project Unknown
// (ACDevkit, MIT): src/weaponmods.cpp, src/inventory.cpp, src/wallet.cpp (addItemAt by
// Maxello1, PR #122) and src/wardrobe.cpp (equip).
#include "wmods.h"

#include <windows.h>

#ifdef _WIN32
#include <intrin.h>
#endif

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "game.h"
#include "vh.h"
#include "weapon_mods_catalog.inc"

namespace wmods {
namespace {

constexpr uint32_t kBuildStamp = 1794606036u;  // 1.0.2.1 PE timestamp
constexpr uint64_t kInvFromPed = 0x5C09919CEC2DCB5Dull;    // _INVENTORY_GET_INVENTORY_ID_FROM_PED
constexpr uint64_t kGuidFromItem = 0xE7A37576779202C1ull;  // INVENTORY_GET_GUID_FROM_ITEMID
constexpr uint64_t kGetItem = 0x3B546F7668FF1710ull;       // INVENTORY_GET_INVENTORY_ITEM
constexpr uint64_t kGetChild = 0xD4C7C4BB3265B7A0ull;      // _INVENTORY_GET_INVENTORY_ITEM_CHILD
constexpr uint64_t kEquip = 0x7AD89F2F8CBCEE1Dull;         // (inv, guid*, BOOL on, Hash reason) -> int
constexpr uint64_t kGetCurrentWeapon = 0x465FE2ABC5781BB4ull;
constexpr uint64_t kSetCurrentWeapon = 0xAB6883F352096D4Dull;
constexpr uint32_t kCharacterItem = 0x4F31C2D3u;
constexpr uint32_t kUnarmed = 0x5595784Fu;
constexpr uint32_t kLockerSlots[] = {0x7A78C04Du, 0xB0D77466u, 0x1D2757A5u};

uint64_t g_base = 0, g_imgLo = 0, g_imgHi = 0;
int g_ready = 0;

bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
}
uint32_t rd32(uint64_t p) { return readable(p, 4) ? *reinterpret_cast<uint32_t*>(p) : 0; }
void logText(const char* s) { logGame(s); }

// ---- add request (addItemAt, Maxello1's PR #122) ----
struct AddRequestFields {
    uint32_t reason = 0xE4DF46D5u;  // joaat("default")
    uint32_t reserved[6] = {};
    uint32_t item = 0;
    int32_t quantity = 0;
    uint32_t parent[4] = {};
    uint32_t slot = 0;
    uint32_t flags = 0;
    uint32_t options = 0;
    uintptr_t additionalData = 0;
};
static_assert(offsetof(AddRequestFields, quantity) == 0x20 && offsetof(AddRequestFields, parent) == 0x24 &&
                  offsetof(AddRequestFields, slot) == 0x34 && offsetof(AddRequestFields, additionalData) == 0x40,
              "the add request's layout");
constexpr uint64_t kAddManager = 0x0A922BD8, kAddMutex = 0x0AAD44E0, kAddLock = 0x00004B40, kAddUnlock = 0x04D9DAB0;
constexpr uint64_t kAddFind = 0x00B44D50, kAddConstruct = 0x05A76220, kAddFill = 0x03EA46A0, kAddValidate = 0x03EA4B70;
constexpr uint64_t kAddThread = 0x055DB994, kAddSubmit = 0x0583D700, kAddDestroy = 0x00BFE920;
constexpr uint64_t kNoTransactionRva = 0x0AB3CD80;
struct AddSig {
    uint32_t rva;
    uint8_t b[12];
};
const AddSig kAddSigs[] = {
    {uint32_t(kAddFind), {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0xB1, 0x00, 0x78}},
    {uint32_t(kAddConstruct), {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC}},
    {uint32_t(kAddFill), {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x50, 0x8B, 0x01, 0x48, 0x8D, 0x5C}},
    {uint32_t(kAddValidate), {0x48, 0x83, 0xEC, 0x28, 0x89, 0xCA, 0xB1, 0x01, 0xE8, 0xA3, 0x13, 0x01}},
    {uint32_t(kAddThread), {0x45, 0x33, 0xC0, 0x33, 0xC9, 0x41, 0x8D, 0x50, 0x02, 0xE9, 0x52, 0x1B}},
    {uint32_t(kAddSubmit), {0xE9, 0xAB, 0x3A, 0x2D, 0xFC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {uint32_t(kAddDestroy), {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48}},
    {uint32_t(kAddLock), {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28}},
    {uint32_t(kAddUnlock), {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A, 0x49, 0xB8, 0x00, 0x00}},
    {0x04AA146A, {0x48, 0x8B, 0x0D, 0x67, 0x17, 0xE8, 0x05, 0xE8, 0xDA, 0x38, 0x0A, 0xFC}},
    {0x03C04879, {0x48, 0x8D, 0x0D, 0x60, 0xFC, 0xEC, 0x06, 0x48, 0x83, 0xC4, 0x30, 0x5E}},
    {0x011FC939, {0x8B, 0x05, 0x41, 0x04, 0x94, 0x09, 0x89, 0x02, 0xC3, 0xCC, 0xCC, 0xCC}},
};

bool imageOk() {
    if (g_ready) return g_ready > 0;
    g_ready = -1;
    g_base = reinterpret_cast<uint64_t>(getGameBase());
    if (!g_base || !readable(g_base, 0x400)) return false;
    const uint32_t pe = rd32(g_base + 0x3C);
    if (pe < 0x40 || pe > 0x1000) return false;
    if (rd32(g_base + pe + 8) != kBuildStamp) {
        logText("wmods: build is not 1.0.2.1; weapon customization off");
        return false;
    }
    const uint32_t size = rd32(g_base + pe + 0x18 + 0x38);
    if (!size) return false;
    g_imgLo = g_base;
    g_imgHi = g_base + size;
    for (const AddSig& s : kAddSigs) {
        if (!readable(g_base + s.rva, 12) ||
            std::memcmp(reinterpret_cast<const void*>(g_base + s.rva), s.b, 12) != 0) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "wmods: add request bytes at %08X do not match 1.0.2.1; off", s.rva);
            logText(buf);
            return false;
        }
    }
    g_ready = 1;
    return true;
}

int guardedAddAt(int invId, uint32_t item, const uint64_t parent[2], uint32_t slot, int quantity) {
    __try {
        void* const mutex = reinterpret_cast<void*>(g_base + kAddMutex);
        reinterpret_cast<void (*)(void*)>(g_base + kAddLock)(mutex);
        int r = 1;
        __try {
            void* const manager = *reinterpret_cast<void* const*>(g_base + kAddManager);
            void* const inventory = manager ? reinterpret_cast<void* (*)(void*, int)>(g_base + kAddFind)(manager, invId) : nullptr;
            if (!inventory) {
                r = -1;
            } else {
                AddRequestFields f;
                std::memcpy(f.parent, parent, 16);
                f.item = item;
                f.quantity = quantity;
                f.slot = slot;
                if (reinterpret_cast<bool (*)(uint32_t)>(g_base + kAddValidate)(f.reason)) {
                    alignas(16) uint8_t request[0x200] = {};
                    reinterpret_cast<void (*)(void*)>(g_base + kAddConstruct)(request);
                    reinterpret_cast<void (*)(const AddRequestFields*, void*)>(g_base + kAddFill)(&f, request);
                    reinterpret_cast<void (*)()>(g_base + kAddThread)();
                    const uint32_t none = *reinterpret_cast<const uint32_t*>(g_base + kNoTransactionRva);
                    uint32_t id = none;
                    reinterpret_cast<void (*)(void*, uint32_t*, const void*, bool)>(g_base + kAddSubmit)(inventory, &id, request, false);
                    reinterpret_cast<void (*)(void*)>(g_base + kAddDestroy)(request);
                    r = id == none ? 1 : 0;
                }
            }
        } __finally {
            reinterpret_cast<void (*)(void*)>(g_base + kAddUnlock)(mutex);
        }
        return r;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 4;
    }
}

int addItemAt(Entity ped, uint32_t item, const uint64_t parent[2], uint32_t slot, int quantity) {
    if (!imageOk()) return -1;
    const int inv = vh::invoke<int>(kInvFromPed, ped);
    if (inv == 0 || inv == -1) return -1;
    const int r = guardedAddAt(inv, item, parent, slot, quantity);
    char buf[160];
    std::snprintf(buf, sizeof(buf), "wmods: addItemAt %08X x%d into slot %08X under %016llX%016llX: %s", item, quantity,
                  slot, static_cast<unsigned long long>(parent[0]), static_cast<unsigned long long>(parent[1]),
                  r == 0 ? "queued" : r == 1 ? "refused" : r == 4 ? "fault" : "unavailable");
    logText(buf);
    return r;
}

// ---- inventory records ----
struct PartRec {
    alignas(16) uint8_t b[128] = {};
    uint32_t u32(int o) const {
        uint32_t v;
        std::memcpy(&v, b + o, 4);
        return v;
    }
    uint32_t item() const { return u32(0x10); }
    uint32_t slot() const { return u32(0x24); }
    uint32_t kids() const {
        const uint32_t k = u32(0x38);
        return k < 8192 ? k : 8192;
    }
};
struct Found {
    uint64_t guid[2] = {};
    uint32_t slot = 0, parentItem = 0;
    bool worn = false;
};
struct Part {
    uint32_t item = 0, slot = 0, rootSlot = 0;
    bool fitted = false;
    int depth = 0;
    uint64_t guid[2] = {}, parent[2] = {};
};
struct Gun {
    int inv = -1;
    uint32_t weapon = 0, slot = 0;
    uint64_t guid[2] = {};
    std::vector<Part> parts;
    int copies = 0, copy = 0;
    std::string copyText;
};

bool recOf(int inv, const uint64_t guid[2], PartRec* r) {
    alignas(16) uint64_t g[4] = {guid[0], guid[1], 0, 0};
    *r = PartRec{};
    return vh::invoke<BOOL>(kGetItem, inv, g, r->b, FALSE) != FALSE;
}
bool childOf(int inv, const uint64_t guid[2], uint32_t i, PartRec* r) {
    alignas(16) uint64_t g[4] = {guid[0], guid[1], 0, 0};
    *r = PartRec{};
    return vh::invoke<BOOL>(kGetChild, inv, g, static_cast<int>(i), r->b) != FALSE;
}
bool rootOf(int inv, uint64_t root[2]) {
    alignas(16) uint64_t zero[4] = {}, g[4] = {};
    if (!vh::invoke<BOOL>(kGuidFromItem, inv, zero, 0x350BCC77u, 0x3DABBFA7u, g) &&
        !vh::invoke<BOOL>(kGuidFromItem, inv, zero, 0x7C407083u, 0xF8248DC6u, g))
        return false;
    PartRec r;
    for (int up = 0; up < 16 && recOf(inv, g, &r); ++up) {
        if (!(r.u32(0x14) | r.u32(0x18) | r.u32(0x1C) | r.u32(0x20))) break;
        std::memcpy(g, r.b + 0x14, 16);
    }
    root[0] = g[0];
    root[1] = g[1];
    return true;
}
bool subtreeHas(int inv, const uint64_t from[2], uint32_t item) {
    struct Node {
        uint64_t g[2];
        int depth;
    };
    std::vector<Node> todo{{{from[0], from[1]}, 0}};
    int visited = 0;
    while (!todo.empty() && visited < 8000) {
        const Node nd = todo.back();
        todo.pop_back();
        PartRec cur;
        if (!recOf(inv, nd.g, &cur)) continue;
        for (uint32_t i = 0; i < cur.kids() && i < 256; ++i) {
            PartRec c;
            if (!childOf(inv, nd.g, i, &c)) continue;
            ++visited;
            if (c.item() == item) return true;
            if (nd.depth < 5 && c.kids()) {
                Node k;
                std::memcpy(k.g, c.b, 16);
                k.depth = nd.depth + 1;
                todo.push_back(k);
            }
        }
    }
    return false;
}
// The character node (Jason or Lucia) that holds this weapon; else the first one.
bool characterNodeFor(int inv, uint32_t weapon, uint64_t out[2]) {
    uint64_t root[2];
    if (!rootOf(inv, root)) return false;
    PartRec r;
    if (!recOf(inv, root, &r)) return false;
    bool any = false;
    for (uint32_t i = 0; i < r.kids() && i < 64; ++i) {
        PartRec k;
        if (!childOf(inv, root, i, &k) || k.item() != kCharacterItem) continue;
        uint64_t g[2] = {};
        std::memcpy(g, k.b, 16);
        if (!any) {
            out[0] = g[0];
            out[1] = g[1];
            any = true;
        }
        if (subtreeHas(inv, g, weapon)) {
            out[0] = g[0];
            out[1] = g[1];
            return true;
        }
    }
    return any;
}

bool lockerSlot(uint32_t s) { return s == kLockerSlots[0] || s == kLockerSlots[1] || s == kLockerSlots[2]; }

struct Copy {
    uint64_t g[2];
    uint32_t slot;
    bool worn;
};
int gunCopies(int inv, const uint64_t from[2], uint32_t item, Copy* out, int max) {
    struct Node {
        uint64_t g[2];
        int depth;
    };
    std::vector<Node> stack{{{from[0], from[1]}, 0}};
    int n = 0, visited = 0;
    while (!stack.empty() && visited < 30000) {
        const Node nd = stack.back();
        stack.pop_back();
        PartRec cur;
        if (!recOf(inv, nd.g, &cur)) continue;
        for (uint32_t i = 0; i < cur.kids() && i < 512; ++i) {
            PartRec c;
            if (!childOf(inv, nd.g, i, &c)) continue;
            ++visited;
            if (c.item() == item) {
                if (n < max) {
                    std::memcpy(out[n].g, c.b, 16);
                    out[n].slot = c.slot();
                    out[n].worn = c.b[0x28] != 0;
                }
                ++n;
                continue;
            }
            if (c.kids() && nd.depth < 6) {
                Node k;
                std::memcpy(k.g, c.b, 16);
                k.depth = nd.depth + 1;
                stack.push_back(k);
            }
        }
    }
    return n;
}

bool readGun(Entity ped, uint32_t weapon, Gun* g, std::string* why = nullptr) {
    *g = Gun{};
    g->weapon = weapon;
    g->inv = vh::invoke<int>(kInvFromPed, ped);
    if (g->inv == 0 || g->inv == -1) {
        if (why) *why = "inventory";
        return false;
    }
    uint64_t ch[2] = {};
    if (!characterNodeFor(g->inv, weapon, ch)) {
        if (why) *why = "inventory";
        return false;
    }
    Copy copies[64];
    const int n = gunCopies(g->inv, ch, weapon, copies, 64);
    if (n <= 0) {
        if (why) *why = "gun";
        return false;
    }
    int pick = -1;
    for (int i = 0; i < n && i < 64 && pick < 0; ++i)
        if (lockerSlot(copies[i].slot) && copies[i].worn) pick = i;
    for (int i = 0; i < n && i < 64 && pick < 0; ++i)
        if (lockerSlot(copies[i].slot)) pick = i;
    if (pick < 0) pick = 0;
    std::memcpy(g->guid, copies[pick].g, 16);
    g->slot = copies[pick].slot;
    g->copies = n;
    g->copy = pick;
    PartRec r;
    if (!recOf(g->inv, g->guid, &r)) {
        if (why) *why = "gun";
        return false;
    }
    struct Q {
        uint64_t g[2];
        int depth;
        uint32_t owner, rootSlot;
    };
    std::vector<Q> todo{{{g->guid[0], g->guid[1]}, 0, weapon, 0}};
    while (!todo.empty() && g->parts.size() < 256) {
        const Q q = todo.back();
        todo.pop_back();
        PartRec cur;
        if (!recOf(g->inv, q.g, &cur)) continue;
        for (uint32_t i = 0; i < cur.kids() && i < 128; ++i) {
            PartRec k;
            if (!childOf(g->inv, q.g, i, &k)) continue;
            Part part;
            part.item = k.item();
            part.slot = k.slot();
            part.fitted = k.b[0x28] != 0;
            part.depth = q.depth;
            part.rootSlot = q.depth == 0 ? part.slot : q.rootSlot;
            std::memcpy(part.guid, k.b, 16);
            part.parent[0] = q.g[0];
            part.parent[1] = q.g[1];
            g->parts.push_back(part);
            if (q.depth < 2 && k.kids()) {
                Q next;
                std::memcpy(next.g, part.guid, 16);
                next.depth = q.depth + 1;
                next.owner = part.item;
                next.rootSlot = part.rootSlot;
                todo.push_back(next);
            }
        }
    }
    return true;
}

const WmWeapon* findWeapon(uint32_t weapon) {
    for (const WmWeapon& w : kWmWeapons)
        if (w.weapon == weapon) return &w;
    return nullptr;
}
const WmPart* findPart(uint32_t hash) {
    for (const WmPart& p : kWmParts)
        if (p.hash == hash) return &p;
    return nullptr;
}
uint32_t baseSlotOf(uint32_t weapon) {
    const WmWeapon* w = findWeapon(weapon);
    return w ? w->baseSlot : 0;
}
bool inUse(const Gun& g, const Part& p) {
    const uint32_t bs = baseSlotOf(g.weapon);
    if (bs && p.slot == bs && p.depth == 0) return true;
    if (p.depth == 0) return !bs;
    return !bs || p.rootSlot == bs;
}
const Part* basePartIn(const Gun& g, uint32_t slot) {
    uint32_t standard = 0;
    if (const WmWeapon* w = findWeapon(g.weapon)) standard = w->basePart;
    const Part* std_ = nullptr;
    const Part* fitted = nullptr;
    const Part* any = nullptr;
    for (const Part& p : g.parts) {
        if (p.depth != 0 || (slot && p.slot != slot)) continue;
        if (standard && p.item == standard && !std_) std_ = &p;
        if (p.fitted && !fitted) fitted = &p;
        if (!any) any = &p;
    }
    return std_ ? std_ : fitted ? fitted : any;
}
const Part* basePart(const Gun& g) { return basePartIn(g, baseSlotOf(g.weapon)); }
const Part* partIn(const Gun& g, uint32_t slot) {
    const uint32_t bs = baseSlotOf(g.weapon);
    const Part* base = basePart(g);
    auto counts = [&](const Part& p) {
        if (p.slot != slot) return false;
        if (bs && slot == bs) return p.depth == 0;
        if (!base) return true;
        return p.depth == 1 && p.parent[0] == base->guid[0] && p.parent[1] == base->guid[1];
    };
    for (const Part& p : g.parts)
        if (counts(p) && p.fitted) return &p;
    for (const Part& p : g.parts)
        if (counts(p)) return &p;
    return nullptr;
}
bool childIn(int inv, const uint64_t owner[2], uint32_t item, uint32_t slot, Found* out) {
    PartRec r;
    if (!recOf(inv, owner, &r)) return false;
    bool found = false;
    for (uint32_t i = 0; i < r.kids() && i < 256; ++i) {
        PartRec c;
        if (!childOf(inv, owner, i, &c) || c.item() != item || (slot && c.slot() != slot)) continue;
        std::memcpy(out->guid, c.b, 16);
        out->slot = c.slot();
        out->parentItem = r.item();
        out->worn = c.b[0x28] != 0;
        found = true;
        if (out->worn) break;
    }
    return found;
}

int equipItem(int inv, const uint64_t guid[2], bool on, uint32_t reason) {
    alignas(16) uint64_t g[4] = {guid[0], guid[1], 0, 0};
    return vh::invoke<int>(kEquip, inv, g, on ? TRUE : FALSE, reason);
}

void redrawNow(Entity ped, uint32_t weapon) {
    if (!game::exists(ped) || !weapon) return;
    uint32_t cur = 0;
    vh::invoke<uint64_t>(kGetCurrentWeapon, ped, &cur, 0, FALSE);
    if (cur != weapon) return;
    vh::invoke<void>(kSetCurrentWeapon, ped, kUnarmed, TRUE, 0, FALSE, FALSE, 0);
    WAIT(0);
    WAIT(0);
    vh::invoke<void>(kSetCurrentWeapon, ped, weapon, TRUE, 0, FALSE, FALSE, 0);
}

std::string takeOff(Entity ped, uint32_t weapon, const uint64_t guid[2]) {
    Gun g;
    std::string why;
    if (!readGun(ped, weapon, &g, &why)) return why;
    const int r = equipItem(g.inv, guid, false, 0);
    bool off = false;
    for (int i = 0; i < 10 && !off; ++i) {
        WAIT(i ? 50 : 0);
        PartRec rec;
        off = recOf(g.inv, guid, &rec) && rec.b[0x28] == 0;
    }
    char buf[160];
    std::snprintf(buf, sizeof(buf), "wmods: take off %016llX%016llX from %08X: equip %d, %s",
                  static_cast<unsigned long long>(guid[0]), static_cast<unsigned long long>(guid[1]), weapon, r,
                  off ? "off" : "still on");
    logText(buf);
    return off ? "" : "equip";
}

std::string fitPart(Entity ped, uint32_t weapon, uint32_t part, uint32_t slot, std::string* how) {
    Gun g;
    std::string why;
    if (!readGun(ped, weapon, &g, &why)) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "wmods: fit %08X on %08X: %s (%s)", part, weapon,
                      why == "gun" ? "the gun is not in your inventory" : "no character inventory", why.c_str());
        logText(buf);
        return why;
    }
    const Part* had = slot ? partIn(g, slot) : nullptr;
    const uint32_t before = had ? had->item : 0;
    uint32_t gunSlot = baseSlotOf(weapon);
    if (!gunSlot && slot)
        for (const Part& q : g.parts)
            if (q.depth == 0 && q.slot == slot) gunSlot = slot;
    const Part* base = basePartIn(g, gunSlot);
    // A gun without its standard base part can't show parts: put the base on first.
    if (const WmWeapon* w = findWeapon(weapon)) {
        if (w->baseSlot && w->basePart && !base && part != w->basePart) {
            std::string h2;
            const std::string r0 = fitPart(ped, weapon, w->basePart, w->baseSlot, &h2);
            char buf[160];
            std::snprintf(buf, sizeof(buf), "wmods: %08X base part %08X %s", weapon, w->basePart,
                          r0.empty() ? "fitted" : r0.c_str());
            logText(buf);
            if (r0.empty()) return fitPart(ped, weapon, part, slot, how);
            return r0;
        }
    }
    const bool onGun = !base || (slot && slot == gunSlot);
    uint64_t owner[2] = {g.guid[0], g.guid[1]};
    if (!onGun) {
        owner[0] = base->guid[0];
        owner[1] = base->guid[1];
    }
    Found f;
    bool have = childIn(g.inv, owner, part, slot, &f);
    std::string steps = have ? "on the gun already" : "";
    int booking = 0;
    if (!have) {
        booking = addItemAt(ped, part, owner, slot, 1);
        for (int i = 0; booking == 0 && i < 20 && !have; ++i) {
            WAIT(i ? 100 : 0);
            have = childIn(g.inv, owner, part, slot, &f);
        }
        char buf[128];
        std::snprintf(buf, sizeof(buf), "wmods: booked %08X: %d, %s", part, booking, have ? "found" : "not found");
        steps += "; ";
        steps += buf;
        if (booking == 0 && !have) booking = 3;
    }
    if (!have) {
        char buf[200];
        std::snprintf(buf, sizeof(buf), "wmods: fit %08X on %08X (slot %08X, held %08X): not booked (%s)", part,
                      weapon, slot, before, steps.c_str());
        logText(buf);
        if (how) *how = steps;
        return booking == 1 ? "noslot" : "slot";
    }
    bool on = f.worn;
    int r1 = -99;
    if (!on) {
        r1 = equipItem(g.inv, f.guid, true, f.slot);
        for (int i = 0; i < 10 && !on; ++i) {
            WAIT(i ? 50 : 0);
            PartRec rec;
            on = recOf(g.inv, f.guid, &rec) && rec.b[0x28] != 0;
        }
    }
    int offs = 0;
    if (on) {
        Gun now;
        if (readGun(ped, weapon, &now))
            for (const Part& o : now.parts)
                if (o.slot == f.slot && o.fitted && (o.guid[0] != f.guid[0] || o.guid[1] != f.guid[1])) {
                    equipItem(g.inv, o.guid, false, 0);
                    ++offs;
                }
    }
    char buf[240];
    std::snprintf(buf, sizeof(buf),
                  "wmods: fit %08X on %08X: in slot %08X (held %08X before, %d taken off), %s, equip %d, %s", part,
                  weapon, f.slot, before, offs, steps.c_str(), r1, on ? "fitted" : "not fitted");
    logText(buf);
    if (how) *how = steps;
    return on ? "" : "equip";
}

// One slot's choices: part hashes (0 = none / game's own) and their names.
struct Choice {
    uint32_t hash;
    std::string name;
};
std::string kindText(uint16_t k) {
    std::string s = kWmKinds[k];
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == '|') s[i] = ' ';
    if (s.rfind("Parts ", 0) == 0) s = s.substr(6);
    return s;
}
std::string slotLabel(const WmSlot& s) {
    const std::string s0 = kWmKinds[s.kind];
    const size_t bar = s0.find('|');
    const std::string region = s0.substr(0, bar);
    const std::string aspect = s0.substr(bar == std::string::npos ? s0.size() : bar + 1);
    if (region == "Parts") return aspect;
    return region + " - " + aspect;
}
void choicesOf(const WmSlot& s, std::vector<Choice>* out) {
    out->clear();
    if (s.palette >= 0) {
        const WmPalette& pl = kWmPalettes[s.palette];
        out->push_back({0, "Game's Own"});
        for (uint16_t i = 0; i < pl.count; ++i) {
            const WmFinish& f = kWmFinishes[pl.first + i];
            if (*f.name) {
                out->push_back({f.hash, f.name});
            } else {
                char buf[64];
                std::snprintf(buf, sizeof(buf), "%s %d", kindText(s.kind).c_str(), i + 1);
                out->push_back({f.hash, buf});
            }
        }
        return;
    }
    bool anyDefault = false;
    for (uint16_t i = 0; i < s.count; ++i) anyDefault |= (kWmParts[s.first + i].flags & 1) != 0;
    const bool optional = !anyDefault || s.finish;
    if (optional) out->push_back({0, s.finish ? "None" : "Game's Own"});
    for (uint16_t i = 0; i < s.count; ++i) {
        const WmPart& p = kWmParts[s.first + i];
        Choice c;
        c.hash = p.hash;
        if (*p.name) {
            c.name = p.name;
        } else {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%s %d", kindText(s.kind).c_str(), i + 1);
            c.name = buf;
        }
        out->push_back(c);
    }
}
const WmSlot* slotOf(uint32_t weapon, int index, const WmWeapon** outW) {
    const WmWeapon* w = findWeapon(weapon);
    if (outW) *outW = w;
    if (!w || index < 0 || index >= w->count) return nullptr;
    return &kWmSlots[w->first + index];
}

}  // namespace

bool customizable(uint32_t weapon) { return findWeapon(weapon) != nullptr; }

int slotCount(uint32_t weapon) {
    const WmWeapon* w = findWeapon(weapon);
    return w ? w->count : 0;
}

bool slotAt(uint32_t weapon, int index, uint32_t* slot, std::string* label) {
    const WmSlot* s = slotOf(weapon, index, nullptr);
    if (!s) return false;
    if (slot) *slot = s->slot;
    if (label) {
        std::vector<Choice> c;
        choicesOf(*s, &c);
        char buf[160];
        std::snprintf(buf, sizeof(buf), "%s (%d)", slotLabel(*s).c_str(), static_cast<int>(c.size()));
        *label = buf;
    }
    return true;
}

int partCount(uint32_t weapon, int slotIndex) {
    const WmSlot* s = slotOf(weapon, slotIndex, nullptr);
    if (!s) return 0;
    std::vector<Choice> c;
    choicesOf(*s, &c);
    return static_cast<int>(c.size());
}

bool partAt(uint32_t weapon, int slotIndex, int index, uint32_t* hash, std::string* label) {
    const WmSlot* s = slotOf(weapon, slotIndex, nullptr);
    if (!s) return false;
    std::vector<Choice> c;
    choicesOf(*s, &c);
    if (index < 0 || index >= static_cast<int>(c.size())) return false;
    if (hash) *hash = c[index].hash;
    if (label) *label = c[index].name;
    return true;
}

std::string listParts(uint32_t weapon) {
    const Entity ped = game::playerPed();
    Gun g;
    std::string why;
    if (!readGun(ped, weapon, &g, &why)) return why;
    int fitted = 0, stored = 0;
    std::string text;
    for (const Part& p : g.parts) {
        if (!inUse(g, p)) continue;
        const WmPart* wp = findPart(p.item);
        char line[200];
        std::snprintf(line, sizeof(line), "wmods: part %08X in slot %08X %s (%s) on %08X", p.item, p.slot,
                      p.fitted ? "fitted" : "stored", wp && *wp->name ? wp->name : "?", weapon);
        logText(line);
        if (p.fitted) {
            ++fitted;
            const std::string nm = wp && *wp->name ? wp->name : "part";
            if (!text.empty()) text += ", ";
            text += nm;
        } else {
            ++stored;
        }
    }
    char buf[260];
    if (fitted > 0) {
        std::snprintf(buf, sizeof(buf), "Fitted: %d (%s). Stored: %d. Copy %d/%d.", fitted, text.c_str(), stored,
                      g.copy + 1, g.copies);
    } else {
        std::snprintf(buf, sizeof(buf), "No parts fitted. Stored: %d. Copy %d/%d.", stored, g.copy + 1, g.copies);
    }
    return buf;
}

void redraw(uint32_t weapon) { redrawNow(game::playerPed(), weapon); }

std::string applySlot(uint32_t weapon, int slotIndex, uint32_t hash, std::string* how) {
    const Entity ped = game::playerPed();
    const WmWeapon* w = nullptr;
    const WmSlot* s = slotOf(weapon, slotIndex, &w);
    if (!w || !s) return "gun";
    Gun gun;
    std::string why;
    if (!readGun(ped, weapon, &gun, &why)) return why;
    if (!hash) {
        for (const Part& p : gun.parts)
            if (p.slot == s->slot && p.fitted && inUse(gun, p)) {
                const std::string r = takeOff(ped, weapon, p.guid);
                if (r.empty()) redrawNow(ped, weapon);
                return r;
            }
        return "";
    }
    for (const Part& p : gun.parts)
        if (p.slot == s->slot && p.fitted && p.item == hash && inUse(gun, p)) return "";
    if (const WmPart* want = findPart(hash)) {
        if (want->needs) {
            uint16_t have = 0;
            for (const Part& p : gun.parts)
                if (p.fitted && inUse(gun, p))
                    if (const WmPart* c = findPart(p.item)) have |= c->gives;
            for (int b = 0; b < 12; ++b) {
                if (!(want->needs & (1 << b)) || (have & (1 << b))) continue;
                for (uint16_t i = 0; i < w->count; ++i) {
                    const WmSlot& o = kWmSlots[w->first + i];
                    bool done = false;
                    for (uint16_t k = 0; o.palette < 0 && k < o.count && !done; ++k) {
                        if (kWmParts[o.first + k].gives & (1 << b)) {
                            const std::string r = fitPart(ped, weapon, kWmParts[o.first + k].hash, o.slot, nullptr);
                            if (r.empty()) have |= kWmParts[o.first + k].gives;
                            done = true;
                        }
                    }
                    if (done) break;
                }
            }
        }
    }
    const std::string r = fitPart(ped, weapon, hash, s->slot, how);
    if (r.empty()) redrawNow(ped, weapon);
    return r;
}

}  // namespace wmods
