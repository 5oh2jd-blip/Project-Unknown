// Project Unknown - BuckMe checking account.
// Add uses ViceHook moneyAdd(VH_MONEY_CHECKING) first (the game's own deposit), then falls back to the
// game's bank transaction as the old menu does. Both are checked against the game build and signatures.
// Remove changes the bank item's amount directly, the same way the old menu's wallet code does.
// All game calls run under SEH; a fault turns the fallback off for the session.
#include "bank.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "main.h"
#include "vh.h"

extern void logGame(const char* text);

namespace bank {
namespace {

constexpr uint32_t kGameBuild = 1794606036u;  // Xbox Series 1.0.2.1
constexpr uint32_t kMoneyItem = 0x7C407083u;  // joaat("currency_cash")
constexpr uint32_t kBankBucket = 0x545AA73Au; // the bank bucket (BuckMe and savings stacks)
constexpr uint32_t kWalletBucket = 0x96F2DE61u; // the wallet cash bucket
constexpr int64_t kBankCap = 999999999LL;
constexpr int64_t kWalletCap = 20000LL;

// VISE money natives (VISE 1.2.0 and later, hash from VISE's cash.hpp). They change the same inventory
// items and also update the game's money display (HUD, map, wheel). VISE::_BANK_DEBIT uses the game's
// own remove-items transaction, so BuckMe stays valid for spending and transfers.
constexpr uint64_t kViseAddCash = 0x5649534543415331ull;    // VISE::_ADD_CASH (u32 pathset, i64 delta -> i64 balance)
constexpr uint64_t kViseBankDebit = 0x56495345424B4442ull;  // VISE::_BANK_DEBIT (i64 amount -> i64 taken)

constexpr uint64_t kQtyOff = 0x18, kDefOff = 0x38, kDefHashOff = 0x08;
constexpr uint64_t kInfoRva = 0x0AB56E38;
constexpr uint64_t kPedHandleOff = 0x9C;
constexpr uint64_t kEntityFromHandleRva = 0x050AB0D0;
constexpr uint64_t kBankRva = 0x00B7C910;
constexpr uint64_t kStashRva = 0x00B7C990, kCashRva = 0x00B7C9E0, kTotalRva = 0x00B7CA30, kHudRva = 0x00B7CA60;
constexpr uint64_t kReadyRva = 0x00129270;
constexpr uint64_t kCurrencyDefRva = 0x03338D40;
constexpr uint64_t kForEachRva = 0x02EB7360;
constexpr uint64_t kItemLookupRva = 0x02EB6CA0;
constexpr uint64_t kCopy16Rva = 0x008D04C0, kNoopRva = 0x00004380;
constexpr uint64_t kPedEntityRva = 0x0526E340;
constexpr uint64_t kQueryOff = 0x198;

constexpr uint64_t kNewTransactionRva = 0x02EC2410;
constexpr uint64_t kFindSlotsRva = 0x008F8C70;
constexpr uint64_t kMakeChangeRva = 0x02EBA520;
constexpr uint64_t kAddChangeRva = 0x015A4F20;
constexpr uint64_t kFreeChangeRva = 0x00BFE920;
constexpr uint64_t kCommitRva = 0x00DAABA0;
constexpr uint64_t kFreeRva = 0x04D9C130;
constexpr uint64_t kNoItemIdRva = 0x0ABB6900;
constexpr uint64_t kNoTransactionRva = 0x0AB3CD80;
constexpr uint64_t kTxChangesOff = 0x16C;
constexpr uint32_t kPayReason = 0xBC9403C8u;
constexpr uint32_t kSlotSize = 0x38;

struct Sig { uint32_t rva; uint8_t b[12]; };
const Sig kSigs[] = {
    {uint32_t(kHudRva), {0x48, 0x83, 0xEC, 0x48, 0x48, 0x8D, 0x44, 0x24, 0x40, 0x4C, 0x8D, 0x5C}},
    {uint32_t(kBankRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x1D, 0xA5, 0xFD, 0x09, 0x48}},
    {uint32_t(kStashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x9D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kCashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x4D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kTotalRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0xFD, 0xA3, 0xFD, 0x09, 0x48}},
    {uint32_t(kReadyRva), {0x48, 0x89, 0xD0, 0x48, 0x85, 0xD2, 0x74, 0x0A, 0x89, 0xCA, 0x48, 0x89}},
    {uint32_t(kCurrencyDefRva), {0x56, 0x48, 0x8B, 0x05, 0x58, 0xE8, 0x87, 0x07, 0x48, 0x85, 0xC0, 0x74}},
    {uint32_t(kForEachRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x00, 0x00, 0x00}},
    {uint32_t(kItemLookupRva), {0x56, 0x57, 0x66, 0x85, 0xD2, 0x74, 0x6D, 0x0F, 0xB7, 0xD2, 0xC1, 0xE2}},
    {uint32_t(kCopy16Rva), {0x48, 0x85, 0xC9, 0x74, 0x08, 0xC5, 0xF8, 0x10, 0x02, 0xC5, 0xF8, 0x11}},
    {uint32_t(kNoopRva), {0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {uint32_t(kEntityFromHandleRva), {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0}},
    {0x00051993, {0x48, 0x8B, 0x05, 0x9E, 0x54, 0xB0, 0x0A, 0x48, 0x85, 0xC0, 0x74, 0x4A}},
};
const Sig kBankPaySigs[] = {
    {uint32_t(kNewTransactionRva), {0x48, 0x83, 0xEC, 0x28, 0x89, 0xD0, 0x48, 0x8D, 0x54, 0x24, 0x27, 0x44}},
    {uint32_t(kFindSlotsRva), {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81}},
    {uint32_t(kMakeChangeRva), {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x48}},
    {uint32_t(kAddChangeRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x18, 0x02, 0x00, 0x00}},
    {uint32_t(kFreeChangeRva), {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48}},
    {uint32_t(kCommitRva), {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xD6, 0x49, 0x8B}},
    {uint32_t(kFreeRva), {0xE9, 0x1B, 0x00, 0x00, 0x00, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {0x02EC48AE, {0xC5, 0xF8, 0x28, 0x05, 0x4A, 0x20, 0xCF, 0x07, 0x48, 0x8D, 0x4C, 0x24}},
};

struct alignas(16) SlotList {
    uint32_t capacity, count;
    uint8_t* data;
    uint8_t own[4 * kSlotSize];
};

struct alignas(16) Callback {
    void* payload[10];
    void* invoke;
    void* copy;
    void* destroy;
};

struct Scan {
    uint64_t (*lookup)(uint64_t, uint16_t, uint32_t, uint32_t);
    uint32_t count;
    uint64_t items[8];
};

struct Purse {
    uint64_t inventory = 0, storage = 0, query = 0;
    uint32_t id = 0;
};

using BalanceFn = int64_t(__fastcall*)();
using HudFn = void(__fastcall*)(int64_t, int64_t, int64_t, int64_t);
using ReadyFn = uint32_t(__fastcall*)(uint32_t, uint64_t);
using CurrencyDefFn = void*(__fastcall*)(uint32_t);
using ForEachFn = void(__fastcall*)(uint64_t, void*, void*);
using ItemLookupFn = uint64_t(__fastcall*)(uint64_t, uint16_t, uint32_t, uint32_t);
using EntityFn = uint64_t(__fastcall*)(uint32_t);
using PedEntityFn = uint64_t(__fastcall*)(const void*);
using NewTransactionFn = uint64_t(__fastcall*)(uint64_t, uint32_t, uint8_t, uint32_t);
using FindSlotsFn = uint8_t(__fastcall*)(uint64_t, uint32_t, int64_t, SlotList*, void*, void*);
using MakeChangeFn = void(__fastcall*)(void*, uint32_t, int64_t, const uint8_t*, uint32_t, uint8_t, uint32_t, const uint8_t*, uint64_t, uint8_t);
using AddChangeFn = void(__fastcall*)(uint64_t, void*, uint8_t);
using FreeChangeFn = void(__fastcall*)(void*);
using CommitFn = void(__fastcall*)(uint64_t, uint32_t*, uint64_t*);
using FreeFn = void(__fastcall*)(void*);
using DeleteTransactionFn = void(__fastcall*)(uint64_t, uint32_t);

uint64_t g_base = 0;
int g_state = 0;   // 0 not checked, 1 ok, -1 no
int g_payState = 0;
bool g_faulted = false;

bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
}

bool writable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
            !(mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
            return false;
    return true;
}

bool peek(uint64_t p, void* out, size_t n) {
    if (!readable(p, n)) return false;
    memcpy(out, reinterpret_cast<const void*>(p), n);
    return true;
}

bool check() {
    if (g_state) return g_state > 0;
    g_state = -1;
    if (g_faulted) return false;
    g_base = reinterpret_cast<uint64_t>(getGameBase());
    if (!g_base || getGameVersion() != kGameBuild) return false;
    uint32_t pe = 0, stamp = 0;
    if (!peek(g_base + 0x3C, &pe, 4) || pe < 0x40 || pe > 0x1000 || !peek(g_base + pe + 8, &stamp, 4) ||
        stamp != kGameBuild)
        return false;
    for (const Sig& s : kSigs) {
        uint8_t now[12] = {};
        if (!peek(g_base + s.rva, now, 12) || memcmp(now, s.b, 12) != 0) {
            logGame("bank: game code does not match this build; bank edits off");
            return false;
        }
    }
    g_state = 1;
    return true;
}

bool checkPay() {
    if (!check()) return false;
    if (g_payState) return g_payState > 0;
    g_payState = -1;
    for (const Sig& s : kBankPaySigs) {
        uint8_t now[12] = {};
        if (!peek(g_base + s.rva, now, 12) || memcmp(now, s.b, 12) != 0) return false;
    }
    g_payState = 1;
    return true;
}

bool guardedBalanceAt(uint64_t rva, int64_t* out) {
    __try {
        *out = reinterpret_cast<BalanceFn>(g_base + rva)();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool guardedBalance(int64_t* out) { return guardedBalanceAt(kBankRva, out); }

bool guardedHud(int64_t total, int64_t cash, int64_t stash, int64_t bank) {
    __try {
        reinterpret_cast<HudFn>(g_base + kHudRva)(total, cash, stash, bank);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool guardedPed(uint64_t* out) {
    *out = 0;
    __try {
        const uint64_t info = *reinterpret_cast<const uint64_t*>(g_base + kInfoRva);
        if (!info) return false;
        const uint32_t handle = *reinterpret_cast<const uint32_t*>(info + kPedHandleOff);
        if (!handle) return false;
        *out = reinterpret_cast<EntityFn>(g_base + kEntityFromHandleRva)(handle);
        return *out != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = 0;
        return false;
    }
}

uint32_t __fastcall collectItem(void* payload, uint64_t element, uint32_t variant) {
    Scan* scan = *static_cast<Scan**>(payload);
    const uint64_t list = *reinterpret_cast<const uint64_t*>(element + 0x08);
    const uint16_t count = *reinterpret_cast<const uint16_t*>(element + 0x10);
    const uint64_t item = scan->lookup(list, count, kMoneyItem, variant);
    if (item && scan->count < 8) scan->items[scan->count++] = item;
    return 1;
}

int guardedCollect(uint64_t ped, uint32_t bucketHash, Scan* scan) {
    __try {
        const uint32_t id = *reinterpret_cast<const uint32_t*>(ped + 0x0C);
        const uint64_t storage = *reinterpret_cast<const uint64_t*>(ped + 0x10);
        if (!reinterpret_cast<ReadyFn>(g_base + kReadyRva)(id, storage)) return 1;
        void* def = reinterpret_cast<CurrencyDefFn>(g_base + kCurrencyDefRva)(bucketHash);
        if (!def) return 2;
        Callback cb{};
        cb.payload[0] = scan;
        cb.invoke = reinterpret_cast<void*>(&collectItem);
        cb.copy = reinterpret_cast<void*>(g_base + kCopy16Rva);
        cb.destroy = reinterpret_cast<void*>(g_base + kNoopRva);
        reinterpret_cast<ForEachFn>(g_base + kForEachRva)(ped, def, &cb);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

bool guardedWrite64(uint64_t address, int64_t value) {
    __try {
        *reinterpret_cast<volatile int64_t*>(address) = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Returns false when the call faults; *out gets the native's answer otherwise. A VISE native that is
// not registered gives 0, so callers check the answer against the balance they expect.
bool viseCash(uint32_t pathset, int64_t delta, int64_t* out) {
    __try {
        *out = callNative<int64_t>(kViseAddCash, pathset, delta);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool viseBankDebit(int64_t amount, int64_t* out) {
    __try {
        *out = callNative<int64_t>(kViseBankDebit, amount);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Returns 0 when a deposit transaction was made; 1 not ready, 2 refused, 3 fault, 4 account full.
int guardedBankPay(const Purse& p, int64_t amount, int64_t* fits) {
    *fits = 0;
    __try {
        if (!reinterpret_cast<ReadyFn>(g_base + kReadyRva)(p.id, p.storage)) return 1;
        void* def = reinterpret_cast<CurrencyDefFn>(g_base + kCurrencyDefRva)(kBankBucket);
        if (!def) return 2;
        const uint32_t none = *reinterpret_cast<const uint32_t*>(g_base + kNoTransactionRva);
        uint32_t transaction = none;
        uint64_t tx = reinterpret_cast<NewTransactionFn>(g_base + kNewTransactionRva)(p.query, kPayReason, 0, 0);
        if (!tx) return 2;
        SlotList slots;
        slots.capacity = 4;
        slots.count = 0;
        slots.data = slots.own;
        const bool found = reinterpret_cast<FindSlotsFn>(g_base + kFindSlotsRva)(p.query, kMoneyItem, amount, &slots, def, nullptr) != 0;
        for (uint32_t k = 0; found && slots.data && k < slots.count && k < 64; ++k) {
            const uint8_t* slot = slots.data + k * kSlotSize;
            const uint32_t slotId = *reinterpret_cast<const uint32_t*>(slot + 0x30);
            const int64_t part = *reinterpret_cast<const int64_t*>(slot + 0x20);
            if (!slotId || !*reinterpret_cast<const uint64_t*>(slot) || !*reinterpret_cast<const uint64_t*>(slot + 8) || part <= 0) continue;
            alignas(16) uint8_t change[0x200] = {};
            alignas(16) uint8_t id[16];
            memcpy(id, reinterpret_cast<const void*>(g_base + kNoItemIdRva), 16);
            reinterpret_cast<MakeChangeFn>(g_base + kMakeChangeRva)(change, kMoneyItem, part, slot, slotId, 0, kPayReason, id, 0, 1);
            reinterpret_cast<AddChangeFn>(g_base + kAddChangeRva)(tx, change, 0);
            reinterpret_cast<FreeChangeFn>(g_base + kFreeChangeRva)(change);
            *fits += part;
        }
        if (*reinterpret_cast<const uint32_t*>(tx + kTxChangesOff))
            reinterpret_cast<CommitFn>(g_base + kCommitRva)(p.query, &transaction, &tx);
        else
            (*reinterpret_cast<DeleteTransactionFn**>(tx))[3](tx, 1);
        if (slots.data && slots.data != slots.own) reinterpret_cast<FreeFn>(g_base + kFreeRva)(slots.data);
        if (transaction != none) return 0;
        return found && slots.count && !*fits ? 4 : 2;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

int64_t balanceNow() {
    int64_t v = moneyGet(VH_MONEY_CHECKING);
    if (v >= 0) return v;
    if (check()) {
        int64_t b = 0;
        if (guardedBalance(&b)) return b;
    }
    return -1;
}

int storyPurse(Purse* out) {
    *out = Purse{};
    uint64_t inv = 0;
    if (!guardedPed(&inv)) return 1;
    out->inventory = inv;
    if (!peek(inv + 0x0C, &out->id, 4) || !peek(inv + 0x10, &out->storage, 8) ||
        !peek(inv + kQueryOff, &out->query, 8) || !readable(out->query, 8))
        return 2;
    return 0;
}

// Change the bank item amounts so the bank balance becomes target. Bank stacks keep at least $1 each.
// Returns 0 ok; 1 unavailable; 2 no player; 3 not ready; 4 no bank item; 5 fault; 6 bad item; 7 bad balance; 8 bad target.
int directSetBank(int64_t target, int64_t* afterOut) {
    if (g_faulted) return 5;
    if (!check()) return 1;
    uint64_t ped = 0;
    if (!guardedPed(&ped)) return 2;
    Scan scan{};
    scan.lookup = reinterpret_cast<ItemLookupFn>(g_base + kItemLookupRva);
    const int walked = guardedCollect(ped, kBankBucket, &scan);
    if (walked == 3) {
        g_faulted = true;
        return 5;
    }
    if (walked != 0) return 3;
    if (scan.count == 0) return 4;
    int64_t q[8] = {};
    for (uint32_t k = 0; k < scan.count && k < 8; ++k) {
        uint64_t def = 0;
        uint32_t type = 0;
        if (!peek(scan.items[k] + kDefOff, &def, 8) || !def || !peek(def + kDefHashOff, &type, 4) ||
            type != kMoneyItem || !peek(scan.items[k] + kQtyOff, &q[k], 8) || q[k] < 0 || q[k] > 1000000000000LL)
            return 6;
    }
    int64_t now = 0;
    if (!guardedBalance(&now)) return 7;
    int64_t nq[8] = {};
    for (uint32_t k = 0; k < scan.count; ++k) nq[k] = q[k];
    const int64_t delta = target - now;
    if (delta >= 0) {
        nq[0] = q[0] + delta;
        if (nq[0] < 1) return 8;
    } else {
        // Lower the bank stacks (first stack first) down to $0. The game's bank total can hold a
        // small extra amount outside the stacks; stop at that extra if it cannot be changed.
        int64_t sum = 0;
        for (uint32_t k = 0; k < scan.count; ++k) sum += q[k];
        const int64_t extra = now > sum ? now - sum : 0;
        int64_t goal = target;
        if (goal < extra) goal = extra;
        int64_t cut = now - goal;
        if (cut <= 0) return 8;
        for (uint32_t k = 0; k < scan.count && cut > 0; ++k) {
            const int64_t room = nq[k] > 0 ? nq[k] : 0;
            const int64_t take = room < cut ? room : cut;
            if (take > 0) {
                nq[k] -= take;
                cut -= take;
            }
        }
        if (cut > 0) return 8;
    }
    for (uint32_t k = 0; k < scan.count; ++k) {
        if (nq[k] == q[k]) continue;
        if (!writable(scan.items[k] + kQtyOff, 8) || !guardedWrite64(scan.items[k] + kQtyOff, nq[k])) {
            g_faulted = true;
            return 5;
        }
    }
    int64_t after = 0;
    if (!guardedBalance(&after)) after = balanceNow();
    if (afterOut) *afterOut = after;
    char dbg[320];
    int n = std::snprintf(dbg, sizeof(dbg), "bank: set %.0f -> %.0f, stacks=%u [", static_cast<double>(now),
                          static_cast<double>(target), scan.count);
    for (uint32_t k = 0; k < scan.count && k < 8 && n > 0 && n < static_cast<int>(sizeof(dbg)) - 40; ++k)
        n += std::snprintf(dbg + n, sizeof(dbg) - n, "%s%.0f->%.0f", k ? "," : "", static_cast<double>(q[k]),
                           static_cast<double>(nq[k]));
    if (n > 0 && n < static_cast<int>(sizeof(dbg)) - 32)
        std::snprintf(dbg + n, sizeof(dbg) - n, "], game now %.0f", static_cast<double>(after));
    logGame(dbg);
    return 0;
}

int directSetWallet(int64_t target, int64_t* beforeOut, int64_t* afterOut) {
    if (g_faulted) return 5;
    if (!check()) return 1;
    uint64_t ped = 0;
    if (!guardedPed(&ped)) return 2;
    Scan scan{};
    scan.lookup = reinterpret_cast<ItemLookupFn>(g_base + kItemLookupRva);
    const int walked = guardedCollect(ped, kWalletBucket, &scan);
    if (walked == 3) {
        g_faulted = true;
        return 5;
    }
    if (walked != 0) return 3;
    if (scan.count == 0) return 4;
    int64_t q[8] = {};
    for (uint32_t k = 0; k < scan.count && k < 8; ++k) {
        uint64_t def = 0;
        uint32_t type = 0;
        if (!peek(scan.items[k] + kDefOff, &def, 8) || !def || !peek(def + kDefHashOff, &type, 4) ||
            type != kMoneyItem || !peek(scan.items[k] + kQtyOff, &q[k], 8) || q[k] < 0 || q[k] > 1000000000000LL)
            return 6;
    }
    int64_t now = 0;
    if (!guardedBalanceAt(kCashRva, &now)) return 7;
    if (beforeOut) *beforeOut = now;
    if (target < 0) target = 0;
    if (target > kWalletCap) target = kWalletCap;
    int64_t nq[8] = {};
    for (uint32_t k = 0; k < scan.count; ++k) nq[k] = q[k];
    const int64_t delta = target - now;
    if (delta > 0) {
        nq[0] = q[0] + delta;
    } else if (delta < 0) {
        int64_t cut = -delta;
        for (uint32_t k = 0; k < scan.count && cut > 0; ++k) {
            const int64_t room = nq[k] > 0 ? nq[k] : 0;
            const int64_t take = room < cut ? room : cut;
            if (take > 0) {
                nq[k] -= take;
                cut -= take;
            }
        }
        if (cut > 0) return 8;
    }
    for (uint32_t k = 0; k < scan.count; ++k) {
        if (nq[k] == q[k]) continue;
        if (!writable(scan.items[k] + kQtyOff, 8) || !guardedWrite64(scan.items[k] + kQtyOff, nq[k])) {
            g_faulted = true;
            return 5;
        }
    }
    int64_t after = target;
    if (!guardedBalanceAt(kCashRva, &after)) after = target;
    int64_t cash = after, bank = 0, stash = 0, total = 0;
    bool hud = false;
    if (guardedBalanceAt(kCashRva, &cash) && guardedBalanceAt(kBankRva, &bank) &&
        guardedBalanceAt(kStashRva, &stash) && guardedBalanceAt(kTotalRva, &total))
        hud = guardedHud(total, cash, stash, bank);
    if (afterOut) *afterOut = after;
    char dbg[320];
    int n = std::snprintf(dbg, sizeof(dbg), "wallet: set %.0f -> %.0f, stacks=%u [", static_cast<double>(now),
                          static_cast<double>(target), scan.count);
    for (uint32_t k = 0; k < scan.count && k < 8 && n > 0 && n < static_cast<int>(sizeof(dbg)) - 48; ++k)
        n += std::snprintf(dbg + n, sizeof(dbg) - n, "%s%.0f->%.0f", k ? "," : "", static_cast<double>(q[k]),
                           static_cast<double>(nq[k]));
    if (n > 0 && n < static_cast<int>(sizeof(dbg)) - 40)
        std::snprintf(dbg + n, sizeof(dbg) - n, "], game now %.0f, hud=%d", static_cast<double>(after), hud ? 1 : 0);
    logGame(dbg);
    return 0;
}

int64_t walletNow() {
    if (check()) {
        int64_t w = 0;
        if (guardedBalanceAt(kCashRva, &w)) return w;
    }
    const int64_t v = moneyGet(VH_MONEY_WALLET);
    return v >= 0 ? v : -1;
}

}  // namespace

Result deposit(int64_t amount) {
    Result r;
    r.before = balanceNow();
    r.after = r.before;
    if (amount < 1) {
        r.msg = "Bad amount.";
        return r;
    }
    if (r.before >= kBankCap) {
        r.msg = "BuckMe is already at its limit.";
        return r;
    }
    if (r.before + amount > kBankCap) amount = kBankCap - r.before;

    // 1. ViceHook's own deposit (needs the save to have the account).
    if (moneyAdd(VH_MONEY_CHECKING, amount) != 0) {
        for (int i = 0; i < 30; ++i) {
            WAIT(100);
            const int64_t v = balanceNow();
            if (v > r.before) {
                r.ok = true;
                r.after = v;
                r.msg = "Added to BuckMe.";
                char dbg[160];
                std::snprintf(dbg, sizeof(dbg), "bank: deposit %.0f via ViceHook: %.0f -> %.0f", static_cast<double>(amount),
                              static_cast<double>(r.before), static_cast<double>(v));
                logGame(dbg);
                return r;
            }
        }
        r.after = balanceNow();
        r.msg = "BuckMe deposit sent, but the balance did not change.";
        logGame("bank: ViceHook deposit TRUE but balance unchanged");
        return r;
    }

    // 2. The game's bank transaction (the same way the old menu pays into BuckMe).
    if (!checkPay()) {
        r.msg = "Could not add to BuckMe (bank code mismatch or not ready).";
        logGame("bank: deposit fallback unavailable (signature check failed)");
        return r;
    }
    Purse p;
    if (storyPurse(&p) != 0) {
        r.msg = "Could not add to BuckMe (inventory not ready).";
        logGame("bank: storyPurse failed");
        return r;
    }
    int64_t fits = 0;
    const int paid = guardedBankPay(p, amount, &fits);
    char dbg[200];
    std::snprintf(dbg, sizeof(dbg), "bank: deposit %.0f: bank takes %.0f, code %d (0 taken, 1 not ready, 2 refused, 3 fault, 4 full)",
                  static_cast<double>(amount), static_cast<double>(fits), paid);
    logGame(dbg);
    if (paid == 3) g_faulted = true;
    if (paid == 1) {
        r.msg = "BuckMe is not ready yet. Try again in a moment.";
        return r;
    }
    if (paid == 4) {
        r.msg = "BuckMe is full for now (its limit grows with the story).";
        return r;
    }
    if (paid != 0) {
        r.msg = "Could not add to BuckMe (account not open yet or game refused).";
        return r;
    }
    for (int i = 0; i < 30; ++i) {
        WAIT(100);
        const int64_t v = balanceNow();
        if (v > r.before) {
            r.ok = true;
            r.after = v;
            r.msg = "Added to BuckMe.";
            std::snprintf(dbg, sizeof(dbg), "bank: deposit %.0f via game transaction: %.0f -> %.0f", static_cast<double>(amount),
                          static_cast<double>(r.before), static_cast<double>(v));
            logGame(dbg);
            return r;
        }
    }
    r.after = balanceNow();
    r.msg = "BuckMe deposit did not show up yet.";
    logGame("bank: deposit transaction made but balance stayed");
    return r;
}

Result withdraw(int64_t amount) {
    Result r;
    r.before = balanceNow();
    r.after = r.before;
    if (r.before < 0) {
        r.msg = "Could not read your BuckMe balance.";
        return r;
    }
    if (r.before <= 0) {
        r.msg = "BuckMe is empty.";
        return r;
    }
    if (amount < 1) {
        r.msg = "Bad amount.";
        return r;
    }
    int64_t take = amount;
    if (take > r.before) take = r.before;
    const int64_t target = r.before - take;

    // 1. VISE::_BANK_DEBIT: the game's own remove-items transaction on BuckMe's stacks. The game books
    // the new balance itself, so the bank screens and later bank transactions stay correct.
    int64_t taken = 0;
    bool called = false;
    for (int attempt = 0; attempt < 24; ++attempt) {
        if (!viseBankDebit(take, &taken)) {
            called = false;
            break;
        }
        called = true;
        if (taken != -1) break;  // -1: the previous debit is still being booked, or unavailable
        WAIT(100);
    }
    char dbg[200];
    std::snprintf(dbg, sizeof(dbg), "bank: withdraw %.0f via VISE _BANK_DEBIT: taken %.0f (called=%d, before %.0f, target %.0f)",
                  static_cast<double>(take), static_cast<double>(taken), called ? 1 : 0, static_cast<double>(r.before),
                  static_cast<double>(target));
    logGame(dbg);
    if (called && taken == take) {
        for (int i = 0; i < 40; ++i) {
            WAIT(100);
            const int64_t v = balanceNow();
            if (v >= 0 && v < r.before) {
                r.ok = true;
                r.after = v;
                r.msg = "Removed from BuckMe.";
                std::snprintf(dbg, sizeof(dbg), "bank: debit booked: %.0f -> %.0f after %d ms",
                              static_cast<double>(r.before), static_cast<double>(v), (i + 1) * 100);
                logGame(dbg);
                return r;
            }
        }
        r.ok = true;
        r.after = target;
        r.msg = "Removed from BuckMe.";
        logGame("bank: debit booked, balance still updating");
        return r;
    }
    if (called && taken < 0) {
        r.after = balanceNow();
        r.msg = "BuckMe is busy. Try again in a moment.";
        return r;
    }
    if (called && taken == 0 && nativeExists(kViseBankDebit)) {
        r.after = balanceNow();
        r.msg = "BuckMe holds less than that.";
        return r;
    }

    // 2. Older VISE without the debit native: change the bank item amounts directly.
    int64_t after = 0;
    const int code = directSetBank(target, &after);
    char dbg2[160];
    std::snprintf(dbg2, sizeof(dbg2), "bank: withdraw %.0f: %.0f -> target %.0f, code %d, after %.0f", static_cast<double>(take),
                  static_cast<double>(r.before), static_cast<double>(target), code, static_cast<double>(after));
    logGame(dbg2);
    if (code == 0 && after < r.before) {
        r.ok = true;
        r.after = after;
        r.msg = "Removed from BuckMe.";
        return r;
    }
    switch (code) {
        case 0: r.msg = "BuckMe balance did not change."; break;
        case 1: r.msg = "Bank edit is off (game build does not match)."; break;
        case 2: r.msg = "No player character right now."; break;
        case 3: r.msg = "Inventory not ready yet. Try again."; break;
        case 4: r.msg = "No BuckMe account in this save yet."; break;
        case 5: r.msg = "Bank edit stopped after a game error."; break;
        case 8: r.msg = "BuckMe balance did not change."; break;
        default: r.msg = "Could not remove from BuckMe."; break;
    }
    return r;
}

Result walletAdd(int64_t amount) {
    Result r;
    r.before = walletNow();
    r.after = r.before;
    if (amount < 1) {
        r.msg = "Bad amount.";
        return r;
    }
    if (r.before < 0) {
        r.msg = "Could not read your wallet balance.";
        return r;
    }
    if (r.before >= kWalletCap) {
        r.msg = "Wallet is full (max $20,000).";
        return r;
    }
    int64_t add = amount;
    if (add > kWalletCap - r.before) add = kWalletCap - r.before;
    const int64_t target = r.before + add;

    // 1. VISE::_ADD_CASH: changes the wallet item and refreshes the game's money display (HUD, map,
    // wheel). It also creates the cash item when the wallet is at $0.
    int64_t vbal = -1;
    if (viseCash(kWalletBucket, add, &vbal)) {
        char dbg[200];
        std::snprintf(dbg, sizeof(dbg), "wallet: add %.0f via VISE _ADD_CASH: returned %.0f (before %.0f, target %.0f)",
                      static_cast<double>(add), static_cast<double>(vbal), static_cast<double>(r.before),
                      static_cast<double>(target));
        logGame(dbg);
        if (vbal == target) {
            r.ok = true;
            r.after = vbal;
            r.msg = "Added to wallet.";
            return r;
        }
    }

    int64_t b2 = 0, after = 0;
    const int code = directSetWallet(target, &b2, &after);
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "wallet: add %.0f: %.0f -> %.0f, code %d, after %.0f", static_cast<double>(add),
                  static_cast<double>(r.before), static_cast<double>(target), code, static_cast<double>(after));
    logGame(dbg);
    if (code == 0 && after > r.before) {
        r.ok = true;
        r.after = after;
        r.msg = "Added to wallet.";
        return r;
    }
    // No cash item yet (wallet at $0): ViceHook can create it.
    if (moneyAdd(VH_MONEY_WALLET, add) != 0) {
        for (int i = 0; i < 30; ++i) {
            WAIT(100);
            const int64_t v = walletNow();
            if (v > r.before) {
                r.ok = true;
                r.after = v;
                r.msg = "Added to wallet.";
                logGame("wallet: add via ViceHook succeeded");
                return r;
            }
        }
        logGame("wallet: ViceHook add TRUE but balance unchanged");
    }
    r.after = walletNow();
    switch (code) {
        case 1: r.msg = "Cash edit is off (game build does not match)."; break;
        case 2: r.msg = "No player character right now."; break;
        case 3: r.msg = "Inventory not ready yet. Try again."; break;
        case 5: r.msg = "Cash edit stopped after a game error."; break;
        default: r.msg = "Could not add cash to wallet."; break;
    }
    return r;
}

Result walletRemove(int64_t amount) {
    Result r;
    r.before = walletNow();
    r.after = r.before;
    if (amount < 1) {
        r.msg = "Bad amount.";
        return r;
    }
    if (r.before < 0) {
        r.msg = "Could not read your wallet balance.";
        return r;
    }
    if (r.before <= 0) {
        r.msg = "Wallet is empty.";
        return r;
    }
    int64_t take = amount;
    if (take > r.before) take = r.before;
    const int64_t target = r.before - take;

    // 1. VISE::_ADD_CASH with a negative delta: changes the wallet item and refreshes the game's display.
    int64_t vbal = -1;
    if (viseCash(kWalletBucket, -take, &vbal)) {
        char dbg[200];
        std::snprintf(dbg, sizeof(dbg), "wallet: remove %.0f via VISE _ADD_CASH: returned %.0f (before %.0f, target %.0f)",
                      static_cast<double>(take), static_cast<double>(vbal), static_cast<double>(r.before),
                      static_cast<double>(target));
        logGame(dbg);
        int64_t readback = -1;
        const bool readOk = check() && guardedBalanceAt(kCashRva, &readback);
        if (vbal == target && readOk && readback == target) {
            r.ok = true;
            r.after = readback;
            r.msg = "Removed from wallet.";
            return r;
        }
    }

    int64_t b2 = 0, after = 0;
    const int code = directSetWallet(target, &b2, &after);
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "wallet: remove %.0f: %.0f -> %.0f, code %d, after %.0f", static_cast<double>(take),
                  static_cast<double>(r.before), static_cast<double>(target), code, static_cast<double>(after));
    logGame(dbg);
    if (code == 0 && after < r.before) {
        r.ok = true;
        r.after = after;
        r.msg = "Removed from wallet.";
        return r;
    }
    if (moneyAdd(VH_MONEY_WALLET, -take) != 0) {
        for (int i = 0; i < 30; ++i) {
            WAIT(100);
            const int64_t v = walletNow();
            if (v < r.before) {
                r.ok = true;
                r.after = v;
                r.msg = "Removed from wallet.";
                logGame("wallet: remove via ViceHook succeeded");
                return r;
            }
        }
        logGame("wallet: ViceHook remove TRUE but balance unchanged");
    }
    r.after = walletNow();
    switch (code) {
        case 1: r.msg = "Cash edit is off (game build does not match)."; break;
        case 2: r.msg = "No player character right now."; break;
        case 3: r.msg = "Inventory not ready yet. Try again."; break;
        case 5: r.msg = "Cash edit stopped after a game error."; break;
        case 8: r.msg = "Wallet balance did not change."; break;
        default: r.msg = "Could not remove cash from wallet."; break;
    }
    return r;
}

}  // namespace bank
