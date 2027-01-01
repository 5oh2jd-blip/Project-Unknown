// Project Unknown - start-up self-test.
// Checks the ViceHook functions & the game native ids the menu uses, then writes a short
// report to menu.log. It only reads; it does not change game state.
#include "selftest.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include "main.h"
#include "game.h"
#include "input_block.h"

extern void logGame(const char* text);

namespace selftest {
namespace {

void logf(const char* fmt, ...) {
    char buf[360];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    logGame(buf);
}

struct NamedNative {
    const char* name;
    uint64_t id;
};

const NamedNative kNatives[] = {
#include "natives_check.inc"
};
constexpr int kNativeCount = static_cast<int>(sizeof(kNatives) / sizeof(kNatives[0]));

// ViceHook exports the menu imports (found from the built ASI import table).
const char* const kViceHookFns[] = {
#include "vh_check.inc"
};
constexpr int kVhFnCount = static_cast<int>(sizeof(kViceHookFns) / sizeof(kViceHookFns[0]));

// ViceHook features the menu needs (getHookFeature: 1 works here, 0 not usable on this build, -1 not an export).
const char* const kVhFeatures[] = {"pedBoneTransformSet", "pedWornKeys", "vehicleHandlingSet", "timecycleSet",
                                   "spawnVehicle",       "spawnPed",     "weaponStatSet",       "getMouseState",
                                   "getPadState",        "cameraViewModeSet", "vehicleSirenTraffic", "moneyAdd",
                                   "addStoryCash",       "outfitSave"};
constexpr int kVhFeatureCount = static_cast<int>(sizeof(kVhFeatures) / sizeof(kVhFeatures[0]));

using HookVerFn = uint32_t (*)();
using HookBuildFn = int (*)(char*, int);
using GameVerFn = uint32_t (*)();
using GameBuildFn = int (*)(char*, int);
using FeatureFn = int (*)(const char*);

}  // namespace

void run() {
    int fails = 0;
    logf("selftest: start");

    HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
    if (!vh) {
        logf("selftest: vicehook DLL not found");
        ++fails;
    } else {
        const auto hookVer = reinterpret_cast<HookVerFn>(reinterpret_cast<void*>(GetProcAddress(vh, "getHookVersion")));
        const auto hookBuild = reinterpret_cast<HookBuildFn>(reinterpret_cast<void*>(GetProcAddress(vh, "getHookBuild")));
        const auto gameVer = reinterpret_cast<GameVerFn>(reinterpret_cast<void*>(GetProcAddress(vh, "getGameVersion")));
        const auto gameBuild = reinterpret_cast<GameBuildFn>(reinterpret_cast<void*>(GetProcAddress(vh, "getGameBuildName")));
        const auto hookFeature = reinterpret_cast<FeatureFn>(reinterpret_cast<void*>(GetProcAddress(vh, "getHookFeature")));
        char build[64] = {};
        if (hookBuild) hookBuild(build, sizeof(build));
        if (hookVer) {
            const uint32_t v = hookVer();
            logf("selftest: vicehook %u.%u.%u build %s", (v >> 16) & 0xFFu, (v >> 8) & 0xFFu, v & 0xFFu,
                 build[0] ? build : "unknown");
        } else {
            logf("selftest: vicehook version export not found");
        }
        char game[64] = {};
        if (gameBuild) gameBuild(game, sizeof(game));
        logf("selftest: game build %s, version 0x%08X", game[0] ? game : "unknown", gameVer ? gameVer() : 0u);

        int missing = 0;
        for (int i = 0; i < kVhFnCount; ++i) {
            if (!GetProcAddress(vh, kViceHookFns[i])) {
                ++missing;
                logf("selftest: vicehook MISSING %s", kViceHookFns[i]);
            }
        }
        logf("selftest: vicehook functions %d/%d ok", kVhFnCount - missing, kVhFnCount);
        fails += missing;

        if (hookFeature) {
            int badFeatures = 0;
            for (int i = 0; i < kVhFeatureCount; ++i) {
                const int st = hookFeature(kVhFeatures[i]);
                if (st != 1) {
                    ++badFeatures;
                    logf("selftest: feature %s status %d", kVhFeatures[i], st);
                }
            }
            logf("selftest: vicehook features %d/%d ok", kVhFeatureCount - badFeatures, kVhFeatureCount);
        } else {
            logf("selftest: vicehook has no getHookFeature; feature check skipped");
        }
    }

    int nativeBad = 0;
    int listed = 0;
    for (int i = 0; i < kNativeCount; ++i) {
        if (!nativeExists(kNatives[i].id)) {
            ++nativeBad;
            if (listed < 25) {
                logf("selftest: native MISSING %s 0x%016llX", kNatives[i].name,
                     static_cast<unsigned long long>(kNatives[i].id));
                ++listed;
            }
        }
    }
    logf("selftest: game natives %d/%d found", kNativeCount - nativeBad, kNativeCount);
    if (nativeBad > listed) logf("selftest: %d more natives missing", nativeBad - listed);
    fails += nativeBad;

    Entity ped = game::playerPed();
    logf("selftest: player ped %s", game::exists(ped) ? "ok" : "not found");
    logf("selftest: input hooks %d", inblock::patchedCount());
    HMODULE core = GetModuleHandleW(L"vise_core.dll");
    const bool tuneExport = core && GetProcAddress(core, "vise_core_get_weapon_tuning_api_v1");
    logf("selftest: vise core %s, weapon tuning %s", core ? "loaded" : "not loaded",
         tuneExport ? "export found" : "export missing");

    if (fails == 0) logf("selftest: result all OK");
    else logf("selftest: result %d problems", fails);
}

}  // namespace selftest
