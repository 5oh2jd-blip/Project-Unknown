// Project Unknown - import hooks for keyboard and mouse button blocking. Mouse movement stays for the camera.
#include "input_block.h"

#include <windows.h>
#include <tlhelp32.h>
#include <atomic>
#include <cstring>
#include <string>
#include <vector>

namespace inblock {
namespace {

std::atomic<ULONGLONG> g_blockUntil{0};
std::vector<void**> g_patched;  // import slots we changed
HMODULE g_self = nullptr;

using AsyncFn = SHORT(WINAPI*)(int);
using StateFn = SHORT(WINAPI*)(int);
using KbsFn = BOOL(WINAPI*)(PBYTE);
using RawFn = UINT(WINAPI*)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);

AsyncFn g_origAsync = nullptr;
StateFn g_origState = nullptr;
KbsFn g_origKbs = nullptr;
RawFn g_origRaw = nullptr;

bool blocked() {
    const ULONGLONG until = g_blockUntil.load(std::memory_order_relaxed);
    return until != 0 && GetTickCount64() < until;
}

SHORT WINAPI hookAsync(int vk) {
    if (blocked()) return 0;
    return g_origAsync ? g_origAsync(vk) : 0;
}

SHORT WINAPI hookState(int vk) {
    if (blocked()) return 0;
    return g_origState ? g_origState(vk) : 0;
}

BOOL WINAPI hookKbs(PBYTE state) {
    const BOOL r = g_origKbs ? g_origKbs(state) : FALSE;
    if (blocked() && state) std::memset(state, 0, 256);
    return r;
}

UINT WINAPI hookRaw(HRAWINPUT h, UINT cmd, LPVOID data, PUINT size, UINT headerSize) {
    const UINT r = g_origRaw ? g_origRaw(h, cmd, data, size, headerSize) : 0;
    if (!data || cmd != RID_INPUT || r == UINT(-1)) return r;
    if (!blocked()) return r;
    auto* hdr = reinterpret_cast<RAWINPUTHEADER*>(data);
    if (hdr->dwType == RIM_TYPEKEYBOARD) {
        auto* kb = reinterpret_cast<RAWKEYBOARD*>(reinterpret_cast<BYTE*>(data) + (headerSize ? headerSize : sizeof(RAWINPUTHEADER)));
        kb->VKey = 0xFF;
        kb->MakeCode = 0;
        kb->Flags |= RI_KEY_BREAK;
    } else if (hdr->dwType == RIM_TYPEMOUSE) {
        auto* ms = reinterpret_cast<RAWMOUSE*>(reinterpret_cast<BYTE*>(data) + (headerSize ? headerSize : sizeof(RAWINPUTHEADER)));
        // Keep mouse movement so the camera can turn. Block clicks and the wheel.
        ms->usButtonFlags = 0;
        ms->usButtonData = 0;
        ms->ulRawButtons = 0;
    }
    return r;
}

bool writeSlot(void** slot, void* value) {
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    *slot = value;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

bool alreadyPatched(void** slot) {
    for (void** p : g_patched)
        if (p == slot) return true;
    return false;
}

void patchSlot(void** slot, const char* fn) {
    if (alreadyPatched(slot)) return;
    void* cur = *slot;
    if (!cur) return;
    void* hook = nullptr;
    if (std::strcmp(fn, "GetAsyncKeyState") == 0) {
        if (!g_origAsync) g_origAsync = reinterpret_cast<AsyncFn>(cur);
        hook = reinterpret_cast<void*>(&hookAsync);
    } else if (std::strcmp(fn, "GetKeyState") == 0) {
        if (!g_origState) g_origState = reinterpret_cast<StateFn>(cur);
        hook = reinterpret_cast<void*>(&hookState);
    } else if (std::strcmp(fn, "GetKeyboardState") == 0) {
        if (!g_origKbs) g_origKbs = reinterpret_cast<KbsFn>(cur);
        hook = reinterpret_cast<void*>(&hookKbs);
    } else if (std::strcmp(fn, "GetRawInputData") == 0) {
        if (!g_origRaw) g_origRaw = reinterpret_cast<RawFn>(cur);
        hook = reinterpret_cast<void*>(&hookRaw);
    }
    if (hook && writeSlot(slot, hook)) g_patched.push_back(slot);
}

std::wstring exeDir() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir(path);
    const size_t cut = dir.find_last_of(L"\\/");
    return cut == std::wstring::npos ? L"" : dir.substr(0, cut + 1);
}

bool patchable(const wchar_t* path, HMODULE mod, const std::wstring& dir) {
    if (mod == g_self) return false;
    if (_wcsnicmp(path, dir.c_str(), dir.size()) != 0) return false;
    const wchar_t* name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    if (_wcsnicmp(name, L"xinput", 6) == 0) return false;
    if (_wcsicmp(name, L"ViceHook.dll") == 0 || _wcsicmp(name, L"vise_core.dll") == 0) return false;
    return true;
}

void patchModule(HMODULE mod, const std::wstring& dir) {
    auto* base = reinterpret_cast<BYTE*>(mod);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return;
    const IMAGE_DATA_DIRECTORY& ddir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    const DWORD size = nt->OptionalHeader.SizeOfImage;
    if (!ddir.VirtualAddress || ddir.VirtualAddress >= size) return;
    int descs = 0;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + ddir.VirtualAddress);
         d->Name && d->Name < size && descs < 512; ++d, ++descs) {
        if (!d->FirstThunk || d->FirstThunk >= size) continue;
        auto* names = d->OriginalFirstThunk && d->OriginalFirstThunk < size
                          ? reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->OriginalFirstThunk)
                          : nullptr;
        if (!names) continue;
        auto* iat = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
        for (size_t i = 0; iat[i].u1.Function && i < 4096; ++i) {
            if (IMAGE_SNAP_BY_ORDINAL64(names[i].u1.Ordinal)) continue;
            if (names[i].u1.AddressOfData >= size) continue;
            const char* fn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names[i].u1.AddressOfData)->Name;
            if (std::strcmp(fn, "GetAsyncKeyState") != 0 && std::strcmp(fn, "GetKeyState") != 0 &&
                std::strcmp(fn, "GetKeyboardState") != 0 && std::strcmp(fn, "GetRawInputData") != 0)
                continue;
            patchSlot(reinterpret_cast<void**>(&iat[i].u1.Function), fn);
        }
    }
}

void scan() {
    const std::wstring dir = exeDir();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) return;
    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    for (BOOL ok = Module32FirstW(snap, &me); ok; ok = Module32NextW(snap, &me))
        if (patchable(me.szExePath, me.hModule, dir)) patchModule(me.hModule, dir);
    CloseHandle(snap);
}

}  // namespace

void init() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&scan), &self);
    g_self = self;
    scan();
}

void tick(bool menuOpen) {
    if (menuOpen) {
        const ULONGLONG until = GetTickCount64() + 400;
        g_blockUntil.store(until, std::memory_order_relaxed);
    } else if (g_blockUntil.load(std::memory_order_relaxed) != 0) {
        g_blockUntil.store(0, std::memory_order_relaxed);
    }
    static ULONGLONG lastScan = 0;
    const ULONGLONG now = GetTickCount64();
    if (lastScan == 0) lastScan = now;
    if (now - lastScan > 2000) {
        lastScan = now;
        scan();
    }
}

int patchedCount() { return static_cast<int>(g_patched.size()); }

}  // namespace inblock
