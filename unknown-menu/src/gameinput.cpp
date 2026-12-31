// Project Unknown - GameInput pad filter.
// larp reads PlayStation pads through its own GameInput HID host, which ViceHook
// does not block. This hooks IGameInputReading::GetGamepadState in the layer's
// reading table, as the old menu did. While the menu is open the game gets no
// face buttons, shoulders, d-pad, sticks or triggers.
#include "gameinput.h"

#include <windows.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

extern void logGame(const char* text);

namespace gi {
namespace {

// Stub: calls orig(self, out). If true and out != null and now < until,
// masks out buttons with keep; if now < zeroUntil zeroes triggers and left
// stick; if now < zeroRUntil zeroes right stick. Returns orig's result.
const unsigned char kStub[] = {
    0x56, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xD6, 0x49, 0xBA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x41,
    0xFF, 0x12, 0x89, 0xC3, 0x84, 0xDB, 0x74, 0x03, 0x48, 0x85, 0xF6, 0x0F, 0x84, 0x83, 0x00, 0x00, 0x00, 0x49, 0xBA, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x41, 0xFF, 0x52, 0x10, 0x49, 0xBA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x49, 0x3B, 0x42, 0x08, 0x73, 0x07, 0x45, 0x8B, 0x5A, 0x18, 0x44, 0x21, 0x1E, 0x49, 0x3B, 0x42, 0x50, 0x73, 0x14,
    0x45, 0x8B, 0x5A, 0x40, 0x44, 0x21, 0x1E, 0x49, 0x3B, 0x42, 0x48, 0x73, 0x07, 0x45, 0x8B, 0x5A, 0x44, 0x44, 0x09, 0x1E,
    0x49, 0x3B, 0x42, 0x20, 0x73, 0x20, 0xF3, 0x0F, 0x10, 0x46, 0x04, 0xF3, 0x41, 0x0F, 0x5F, 0x42, 0x28, 0xF3, 0x0F, 0x11,
    0x46, 0x04, 0xF3, 0x0F, 0x10, 0x46, 0x08, 0xF3, 0x41, 0x0F, 0x5F, 0x42, 0x2C, 0xF3, 0x0F, 0x11, 0x46, 0x08, 0x49, 0x3B,
    0x42, 0x30, 0x73, 0x0B, 0x45, 0x31, 0xDB, 0x4C, 0x89, 0x5E, 0x04, 0x4C, 0x89, 0x5E, 0x0C, 0x49, 0x3B, 0x42, 0x38, 0x73,
    0x07, 0x45, 0x31, 0xDB, 0x4C, 0x89, 0x5E, 0x14, 0x89, 0xD8, 0x48, 0x83, 0xC4, 0x28, 0x5B, 0x5E, 0xC3};
const size_t kStubImm[3] = {11, 39, 53};

struct StubData {
    void* orig;                     // +0
    volatile ULONGLONG until;       // +8
    void* now;                      // +16
    uint32_t keep;                  // +24
    uint32_t magic;                 // +28
    volatile ULONGLONG injUntil;    // +32
    volatile float injLT;           // +40
    volatile float injRT;           // +44
    volatile ULONGLONG zeroUntil;   // +48
    volatile ULONGLONG zeroRUntil;  // +56
    volatile uint32_t gkeep;        // +64
    volatile uint32_t orBits;       // +68
    volatile ULONGLONG orUntil;     // +72
    volatile ULONGLONG gUntil;      // +80
};
static_assert(offsetof(StubData, until) == 8 && offsetof(StubData, now) == 16 && offsetof(StubData, keep) == 24 &&
                  offsetof(StubData, zeroUntil) == 48 && offsetof(StubData, zeroRUntil) == 56 &&
                  offsetof(StubData, gUntil) == 80,
              "stub offsets");

constexpr uint32_t kMagic = 0x4E53524B;
// GameInputGamepadButtons: A, B, X, Y, d-pad, LB, RB. Menu/View stay.
constexpr uint32_t kGiNav = 0x4 | 0x8 | 0x10 | 0x20 | 0x40 | 0x80 | 0x100 | 0x200 | 0x400 | 0x800;
constexpr uint32_t kKindGamepad = 0x40000;
constexpr int kSlotGamepadState = 22;

std::vector<StubData*> g_stubs;
void* g_giInput = nullptr;
bool g_giUnreachable = false;
bool g_giPadDone = false;
ULONGLONG g_giNext = 0;
bool g_blocking = false;

bool readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    return static_cast<const BYTE*>(p) + n <= static_cast<const BYTE*>(mbi.BaseAddress) + mbi.RegionSize;
}

void* stubDataOf(const void* code) {
    if (!readable(code, sizeof(kStub))) return nullptr;
    const BYTE* c = static_cast<const BYTE*>(code);
    for (size_t i = 0; i < sizeof(kStub); ++i) {
        bool inImm = false;
        for (size_t k : kStubImm) inImm = inImm || (i >= k && i < k + 8);
        if (!inImm && c[i] != kStub[i]) return nullptr;
    }
    void* d = nullptr;
    std::memcpy(&d, c + kStubImm[0], sizeof(d));
    return d;
}

StubData* stubAt(void* code) {
    auto* d = static_cast<StubData*>(stubDataOf(code));
    return d && readable(d, sizeof(StubData)) && d->magic == kMagic ? d : nullptr;
}

void* makeCode(void* data) {
    auto* code = static_cast<BYTE*>(VirtualAlloc(nullptr, sizeof(kStub), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!code) return nullptr;
    std::memcpy(code, kStub, sizeof(kStub));
    for (size_t k : kStubImm) std::memcpy(code + k, &data, sizeof(data));
    DWORD old = 0;
    if (!VirtualProtect(code, sizeof(kStub), PAGE_EXECUTE_READ, &old)) {
        VirtualFree(code, 0, MEM_RELEASE);
        return nullptr;
    }
    FlushInstructionCache(GetCurrentProcess(), code, sizeof(kStub));
    return code;
}

void* tickCount64() { return reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetTickCount64")); }

StubData* makeStub(void* orig, void** codeOut) {
    auto* d = static_cast<StubData*>(VirtualAlloc(nullptr, sizeof(StubData), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!d) return nullptr;
    d->orig = orig;
    d->until = 0;
    d->now = tickCount64();
    d->keep = ~kGiNav;
    d->magic = kMagic;
    d->injUntil = 0;
    d->injLT = d->injRT = 0.0f;
    d->zeroUntil = d->zeroRUntil = 0;
    d->gkeep = ~0u;
    d->orBits = 0;
    d->orUntil = 0;
    d->gUntil = 0;
    void* code = d->now ? makeCode(d) : nullptr;
    if (!code) {
        VirtualFree(d, 0, MEM_RELEASE);
        return nullptr;
    }
    *codeOut = code;
    return d;
}

bool writeSlot(void** slot, void* value) {
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    InterlockedExchangePointer(slot, value);
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

void useStub(StubData* d) {
    for (StubData* s : g_stubs)
        if (s == d) return;
    g_stubs.push_back(d);
}

bool hookReadingTable(void** vtbl) {
    if (!vtbl || !readable(vtbl + kSlotGamepadState, sizeof(void*))) return false;
    void* cur = vtbl[kSlotGamepadState];
    if (StubData* d = stubAt(cur)) {
        d->gUntil = 0;
        d->gkeep = ~0u;
        d->orUntil = 0;
        useStub(d);
        return true;
    }
    if (!readable(cur, 1)) return false;
    void* code = nullptr;
    StubData* d = makeStub(cur, &code);
    if (!d) return false;
    if (!writeSlot(&vtbl[kSlotGamepadState], code)) return false;
    useStub(d);
    return true;
}

typedef HRESULT(WINAPI* GiCreateFn)(void** out);
typedef HRESULT(WINAPI* GiCurrentFn)(void* self, uint32_t kind, void* device, void** out);
typedef ULONG(WINAPI* GiReleaseFn)(void* self);

BYTE* getGameBase() {
    HMODULE h = GetModuleHandleW(nullptr);
    return reinterpret_cast<BYTE*>(h);
}

GiCreateFn findGameInputCreate(BYTE* base) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress || dir.VirtualAddress >= nt->OptionalHeader.SizeOfImage) return nullptr;
    int descriptors = 0;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name && descriptors < 512;
         ++d, ++descriptors) {
        if (d->Name >= nt->OptionalHeader.SizeOfImage) break;
        if (_stricmp(reinterpret_cast<const char*>(base + d->Name), "gameinput.dll") != 0) continue;
        auto* names = d->OriginalFirstThunk ? reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->OriginalFirstThunk) : nullptr;
        auto* iat = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
        for (size_t i = 0; iat[i].u1.Function; ++i) {
            bool match = !names;
            if (names) {
                if (IMAGE_SNAP_BY_ORDINAL64(names[i].u1.Ordinal)) {
                    match = IMAGE_ORDINAL64(names[i].u1.Ordinal) == 1;
                } else {
                    const auto* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names[i].u1.AddressOfData);
                    match = std::strcmp(reinterpret_cast<const char*>(ibn->Name), "GameInputCreate") == 0;
                }
            }
            if (match) return reinterpret_cast<GiCreateFn>(iat[i].u1.Function);
        }
        return nullptr;
    }
    return nullptr;
}

GiCreateFn findGameInputCreateByName(BYTE* base) {
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const DWORD imageSize = nt->OptionalHeader.SizeOfImage;
    const auto* sec = IMAGE_FIRST_SECTION(nt);
    static const char kName[] = "GameInput.dll";
    for (WORD si = 0; si < nt->FileHeader.NumberOfSections; ++si) {
        const DWORD ch = sec[si].Characteristics;
        if ((ch & IMAGE_SCN_MEM_EXECUTE) || !(ch & IMAGE_SCN_MEM_READ) || sec[si].VirtualAddress >= imageSize) continue;
        BYTE* lo = base + sec[si].VirtualAddress;
        const size_t len = std::min<size_t>(sec[si].Misc.VirtualSize, imageSize - sec[si].VirtualAddress);
        if (!readable(lo, len)) continue;
        for (size_t i = 0; i + sizeof(kName) <= len; ++i) {
            if (lo[i] != 'G' || std::memcmp(lo + i, kName, sizeof(kName)) != 0) continue;
            const DWORD nameRva = DWORD(lo + i - base);
            for (size_t j = 12; j + 8 <= len; j += 4) {
                DWORD v;
                std::memcpy(&v, lo + j, 4);
                if (v != nameRva) continue;
                IMAGE_IMPORT_DESCRIPTOR d;
                std::memcpy(&d, lo + j - 12, sizeof(d));
                if (!d.FirstThunk || d.FirstThunk >= imageSize || d.OriginalFirstThunk >= imageSize) continue;
                const auto* iat = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + d.FirstThunk);
                const uintptr_t fn = uintptr_t(iat[0].u1.Function);
                const uintptr_t b = uintptr_t(base);
                if (fn && (fn < b || fn >= b + imageSize) && !(fn >> 63)) return reinterpret_cast<GiCreateFn>(fn);
                return nullptr;
            }
        }
    }
    return nullptr;
}

int giCreate() {
    auto* base = getGameBase();
    if (!base) return 3;
    GiCreateFn create = findGameInputCreate(base);
    if (!create) create = findGameInputCreateByName(base);
    if (!create) return 1;
    void* input = nullptr;
    if (FAILED(create(&input)) || !input) return 2;
    g_giInput = input;
    return 0;
}

bool giHookKind(uint32_t kind) {
    void** ivt = *static_cast<void***>(g_giInput);
    void* reading = nullptr;
    if (FAILED(reinterpret_cast<GiCurrentFn>(ivt[4])(g_giInput, kind, nullptr, &reading)) || !reading) return false;
    void** vtbl = *static_cast<void***>(reading);
    hookReadingTable(vtbl);
    reinterpret_cast<GiReleaseFn>(vtbl[2])(reading);
    return true;
}

#ifdef _MSC_VER
int giCreateGuarded() { __try { return giCreate(); } __except (EXCEPTION_EXECUTE_HANDLER) { return 4; } }
int giHookGuarded() { __try { return giHookKind(kKindGamepad) ? 1 : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; } }
#else
int giCreateGuarded() { return giCreate(); }
int giHookGuarded() { return giHookKind(kKindGamepad) ? 1 : 0; }
#endif

}  // namespace

void tick(bool menuOpen) {
    const ULONGLONG now = GetTickCount64();
    if (menuOpen) {
        if (!g_giUnreachable && !g_giPadDone && now >= g_giNext) {
            g_giNext = now + 3000;
            if (!g_giInput) {
                const int r = giCreateGuarded();
                if (r == 3) return;
                if (r != 0) {
                    g_giUnreachable = true;
                    logGame("gameinput: GameInputCreate not reachable; PS pad may still reach the game");
                    return;
                }
            }
            const int r = giHookGuarded();
            if (r != 0) {
                g_giPadDone = true;
                logGame(r > 0 ? "gameinput: pad filter ready" : "gameinput: pad filter fault");
            }
        }
        if (!g_stubs.empty()) {
            const ULONGLONG until = now + 400;
            for (StubData* s : g_stubs) {
                s->until = until;
                s->zeroUntil = until;
                s->zeroRUntil = 0;  // right stick stays open so the camera can turn
            }
        }
        g_blocking = true;
    } else if (g_blocking) {
        for (StubData* s : g_stubs) {
            s->until = 0;
            s->zeroUntil = 0;
            s->zeroRUntil = 0;
        }
        g_blocking = false;
    }
}

}  // namespace gi
