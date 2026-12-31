// Project Unknown - a new VISE / ViceHook menu for GTA VI 1.0.2.1.
// Menu key: F2.
#include <windows.h>

#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "main.h"
#include "game.h"
#include "gamepad.h"
#include "hash.h"
#include "input_block.h"
#include "menu.h"
#include "vehicle_data.inc"
#include "real_car_names.inc"
#include "vh.h"
#include "gameinput.h"
#include "bank.h"
#include "update.h"
#include "vise_api.h"

float g_uiOffX = 0.0f;
float g_uiOffY = 0.0f;
int g_uiSizeIndex = 1;
int g_uiThemeIndex = 0;
int g_uiTransparencyIndex = 0;
int g_uiCustomR = 229, g_uiCustomG = 57, g_uiCustomB = 53;
int g_inputKind = 0;  // 0 keyboard, 1 Xbox pad, 2 PlayStation pad
bool g_textMode = false;  // text entry popup
char g_textBuf[64] = {};
int g_textLen = 0;
int g_textKind = 1;  // 1 = model name, 2 = car name search

namespace {

// ---- Options --------------------------------------------------------------
bool g_god = false;
bool g_neverWanted = false;
bool g_infiniteAmmo = false;
bool g_noRagdoll = false;
bool g_stamina = false;
bool g_invisible = false;
bool g_policeIgnore = false;
bool g_lockWanted = false;
bool g_healthRegen = false;
bool g_noEject = false;
bool g_freezePlayer = false;
bool g_updateFound = false;  // set by Check for Updates; gates Download & Install Update
bool g_everyoneIgnore = false;
bool g_noclip = false;
bool g_superJump = false;
int g_wantedLevel = 0;
int g_runSpeedIndex = 0;
int g_jumpHeightIndex = 0;
int g_powerIndex = 0;
int g_topSpeedIndex = 0;
int g_brakeIndex = 0;
int g_gripIndex = 0;
int g_brakeForceIndex = 0;
int g_massIndex = 0;
int g_speedCapIndex = 0;
int g_steerIndex = 0;
int g_paintPrimaryIndex = 0;
int g_paintSecondaryIndex = 0;
int g_vjumpHeightIndex = 2;
bool g_vehicleGod = false;
bool g_autoRepair = false;
bool g_alwaysClean = false;
bool g_siren = false;
bool g_nitrous = false;
bool g_infiniteFuel = false;
bool g_showSpeedo = false;
bool g_spawnInside = true;
bool g_spawnDespawnPrev = false;
bool g_spawnUnlock = false;
bool g_spawnNoTracker = false;
Entity g_lastSpawn{};
std::vector<Entity> g_mySpawns;
bool g_freezeTime = false;
bool g_slowMotion = false;
bool g_noRandomPolice = false;
int g_weatherIndex = 0;
int g_timeIndex = 2;
int g_vehicleIndex = 0;
int g_vehicleClassIndex = 0;
bool g_focus = false;
int g_gravityIndex = 0;
int g_moneyIndex = 1;
int g_trafficIndex = 4;
int g_pedsIndex = 4;
int g_speedUnitIndex = 0;
bool g_jumpForward = false;
bool g_explosiveLanding = false;
int g_autoSpeedIndex = 1;
bool g_noRecoil = false;
bool g_firstPerson = false;
bool g_sirenTraffic = false;
bool g_rainbowPaint = false;
int g_screenEffectIndex = 0;
bool g_recoilWarned = false;
bool g_effectApplied = false;
bool g_firstPersonApplied = false;
ULONGLONG g_firstPersonNext = 0;
ULONGLONG g_effectNext = 0;
ULONGLONG g_effectCheckAt = 0;
int g_effectCheckIndex = 0;
float g_rbT = 0.0f;
int g_rbFrom = 0;
uint32_t g_rbLastRgb = 0;
uint32_t g_rbLastPart[3] = {};
Entity g_rbVeh{};
uint32_t g_recoilWeapons[16] = {};
int g_recoilCount = 0;
bool g_effectNightActive = false;
bool g_neverDrown = false;
bool g_noCriticalHits = false;
bool g_sprintIndoors = false;
bool g_sprintCapHeld = false;
bool g_noRestrictedAreas = false;
bool g_bulletproofTyres = false;
bool g_blackout = false;
bool g_bulletproof = false;
bool g_fireproof = false;
bool g_explosionproof = false;
bool g_meleeproof = false;
bool g_lockDoors = false;
bool g_autoFlip = false;
bool g_explosiveAmmo = false;
bool g_fireAmmo = false;
bool g_oneHitKill = false;
bool g_highBeams = false;
bool g_lightShow = false;
bool g_hornBoost = false;
int g_windIndex = 0;
int g_puddleIndex = 0;
int g_oceanIndex = 0;
bool g_explosivePunch = false;
bool g_airGlide = false;
bool g_vehicleInvisible = false;
bool g_explosionGun = false;
bool g_lightningGun = false;
bool g_teleportGun = false;
bool g_zeroGravity = false;
bool g_freezeWeather = false;
Entity g_trafficVeh{};
bool g_hasSavedPos = false;
float g_savedPosX = 0.0f, g_savedPosY = 0.0f, g_savedPosZ = 0.0f;
bool g_hasSavedPos2 = false;
float g_savedPosX2 = 0.0f, g_savedPosY2 = 0.0f, g_savedPosZ2 = 0.0f;

bool g_realCarLogos = false;
std::vector<std::vector<const char*>> g_vehicleDisplayNames;

const VehClass& currentVehicleClass() {
    if (g_vehicleClassIndex < 0 || g_vehicleClassIndex >= kVehicleClassCount) g_vehicleClassIndex = 0;
    return kVehicleClasses[g_vehicleClassIndex];
}

const char* realCarNameFor(const char* model) {
    if (!model) return nullptr;
    for (int i = 0; i < kRealCarNameCount; ++i) {
        if (std::strcmp(kRealCarNames[i].model, model) == 0) return kRealCarNames[i].name;
    }
    return nullptr;
}

void buildVehicleDisplayNames() {
    g_vehicleDisplayNames.assign(static_cast<size_t>(kVehicleClassCount), {});
    for (int ci = 0; ci < kVehicleClassCount; ++ci) {
        const VehClass& c = kVehicleClasses[ci];
        std::vector<const char*>& names = g_vehicleDisplayNames[ci];
        names.resize(static_cast<size_t>(c.count));
        for (int i = 0; i < c.count; ++i) {
            const char* real = g_realCarLogos ? realCarNameFor(c.models[i]) : nullptr;
            names[i] = real ? real : c.names[i];
        }
    }
}

const char* const* vehicleOptions(int* count) {
    const VehClass& c = currentVehicleClass();
    if (count) *count = c.count;
    if (g_vehicleClassIndex >= 0 && g_vehicleClassIndex < static_cast<int>(g_vehicleDisplayNames.size()) &&
        static_cast<int>(g_vehicleDisplayNames[g_vehicleClassIndex].size()) == c.count) {
        return g_vehicleDisplayNames[g_vehicleClassIndex].data();
    }
    return c.names;
}

// ---- Spawner extras: history, favorites, search, presets -------------------
struct CarRef {
    int cls = 0;
    std::string model;
};

constexpr int kHistoryMax = 8;
constexpr int kFavoriteMax = 20;
constexpr int kPresetCount = 3;
constexpr int kSearchMax = 50;
const char* const kPresetSlotNames[] = {"Preset 1", "Preset 2", "Preset 3"};

std::vector<CarRef> g_history;
std::vector<CarRef> g_favorites;
std::vector<CarRef> g_searchResults;
int g_historyIndex = 0;
int g_favoriteIndex = 0;
int g_searchIndex = 0;
int g_presetSlot = 0;
bool g_favoriteCurrent = false;

struct SpawnPreset {
    bool set = false;
    int cls = 0;
    std::string model;
    bool inside = true;
    bool despawn = false;
    bool unlock = false;
    bool noTracker = false;
};
SpawnPreset g_presets[kPresetCount];

std::vector<std::string> g_historyNames, g_favoriteNames, g_searchNames;
std::vector<const char*> g_historyPtrs, g_favoritePtrs, g_searchPtrs;

void saveSettings();
void setStatus(const char* text);

int findCarIndex(int cls, const char* model) {
    if (!model || cls < 0 || cls >= kVehicleClassCount) return -1;
    const VehClass& c = kVehicleClasses[cls];
    for (int i = 0; i < c.count; ++i) {
        if (std::strcmp(c.models[i], model) == 0) return i;
    }
    return -1;
}

const char* carDisplayName(int cls, int idx) {
    if (cls < 0 || cls >= kVehicleClassCount) return "";
    const VehClass& c = kVehicleClasses[cls];
    if (idx < 0 || idx >= c.count) return "";
    if (cls < static_cast<int>(g_vehicleDisplayNames.size()) &&
        idx < static_cast<int>(g_vehicleDisplayNames[cls].size()))
        return g_vehicleDisplayNames[cls][idx];
    return c.names[idx];
}

void fillCarOptions(const std::vector<CarRef>& list, const char* emptyText, std::vector<std::string>& names,
                    std::vector<const char*>& ptrs) {
    names.clear();
    if (list.empty()) {
        names.push_back(emptyText);
    } else {
        for (const CarRef& r : list) {
            const int idx = findCarIndex(r.cls, r.model.c_str());
            names.push_back(idx >= 0 ? carDisplayName(r.cls, idx) : r.model);
        }
    }
    ptrs.clear();
    ptrs.reserve(names.size());
    for (const std::string& s : names) ptrs.push_back(s.c_str());
}

void rebuildSpawnLists() {
    fillCarOptions(g_history, "(no spawn history yet)", g_historyNames, g_historyPtrs);
    fillCarOptions(g_favorites, "(no favorites yet)", g_favoriteNames, g_favoritePtrs);
    fillCarOptions(g_searchResults, "(no search results)", g_searchNames, g_searchPtrs);
    if (g_historyIndex < 0 || g_historyIndex >= static_cast<int>(g_historyPtrs.size())) g_historyIndex = 0;
    if (g_favoriteIndex < 0 || g_favoriteIndex >= static_cast<int>(g_favoritePtrs.size())) g_favoriteIndex = 0;
    if (g_searchIndex < 0 || g_searchIndex >= static_cast<int>(g_searchPtrs.size())) g_searchIndex = 0;
}

void syncCurrentFavorite() {
    g_favoriteCurrent = false;
    const VehClass& c = currentVehicleClass();
    if (g_vehicleIndex < 0 || g_vehicleIndex >= c.count) return;
    for (const CarRef& f : g_favorites) {
        if (f.cls == g_vehicleClassIndex && f.model == c.models[g_vehicleIndex]) {
            g_favoriteCurrent = true;
            break;
        }
    }
}

void selectCar(int cls, const char* model) {
    const int idx = findCarIndex(cls, model);
    if (idx < 0) return;
    g_vehicleClassIndex = cls;
    g_vehicleIndex = idx;
    syncCurrentFavorite();
}

void recordHistory(int cls, const char* model) {
    if (findCarIndex(cls, model) < 0) return;
    for (size_t i = 0; i < g_history.size(); ++i) {
        if (g_history[i].cls == cls && g_history[i].model == model) {
            g_history.erase(g_history.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    CarRef r;
    r.cls = cls;
    r.model = model;
    g_history.insert(g_history.begin(), r);
    if (static_cast<int>(g_history.size()) > kHistoryMax) g_history.resize(kHistoryMax);
    g_historyIndex = 0;
    rebuildSpawnLists();
    saveSettings();
}

void parseCarLine(const char* value, std::vector<CarRef>& out, int maxCount) {
    if (static_cast<int>(out.size()) >= maxCount) return;
    int cls = 0;
    char model[64] = {};
    if (std::sscanf(value, "%d|%63[^|\r\n]", &cls, model) != 2) return;
    if (findCarIndex(cls, model) < 0) return;
    for (const CarRef& r : out) {
        if (r.cls == cls && r.model == model) return;
    }
    CarRef r;
    r.cls = cls;
    r.model = model;
    out.push_back(r);
}

void parsePresetLine(const char* slotText, const char* value) {
    const int slot = std::atoi(slotText);
    if (slot < 0 || slot >= kPresetCount) return;
    int set = 0, cls = 0, ins = 1, desp = 0, unl = 0, nt = 0;
    char model[64] = {};
    if (std::sscanf(value, "%d|%d|%63[^|\r\n]|%d|%d|%d|%d", &set, &cls, model, &ins, &desp, &unl, &nt) == 7 && set &&
        findCarIndex(cls, model) >= 0) {
        SpawnPreset& p = g_presets[slot];
        p.set = true;
        p.cls = cls;
        p.model = model;
        p.inside = ins != 0;
        p.despawn = desp != 0;
        p.unlock = unl != 0;
        p.noTracker = nt != 0;
    }
}

const char* const* historyOptions(int* count) {
    if (count) *count = static_cast<int>(g_historyPtrs.size());
    return g_historyPtrs.data();
}

const char* const* favoriteOptions(int* count) {
    if (count) *count = static_cast<int>(g_favoritePtrs.size());
    return g_favoritePtrs.data();
}

const char* const* searchOptions(int* count) {
    if (count) *count = static_cast<int>(g_searchPtrs.size());
    return g_searchPtrs.data();
}

const char* const kMoneyNames[] = {"$10,000", "$50,000", "$100,000", "$250,000", "$500,000", "$1,000,000"};
const int64_t kMoneyVals[] = {10000, 50000, 100000, 250000, 500000, 1000000};
constexpr int kMoneyCount = static_cast<int>(sizeof(kMoneyNames) / sizeof(kMoneyNames[0]));

const char* const kUiSizeNames[] = {"Small", "Medium", "Large", "X Large"};
constexpr int kUiSizeCount = 4;
const char* const kUiThemeNames[] = {"Red", "Blue", "Green", "Purple", "Orange", "Cyan", "Gold",
                                     "Pink", "Teal", "Indigo", "Lime", "Magenta", "Sky", "Rose", "White", "Custom"};
constexpr int kUiThemeCount = 16;

const char* const* byteOptions(int* count) {
    static char bufs[256][4];
    static const char* ptrs[256];
    static bool ready = false;
    if (!ready) {
        for (int i = 0; i < 256; ++i) {
            std::snprintf(bufs[i], sizeof(bufs[i]), "%d", i);
            ptrs[i] = bufs[i];
        }
        ready = true;
    }
    if (count) *count = 256;
    return ptrs;
}

const char* const kWeatherNames[] = {"Extrasunny", "Clear", "Clouds", "Overcast", "Rain",
                                     "Thunder", "Foggy", "Smog", "Hurricane", "Blizzard"};
constexpr int kWeatherCount = static_cast<int>(sizeof(kWeatherNames) / sizeof(kWeatherNames[0]));

const char* const kTimeNames[] = {"05:00", "08:00", "12:00", "16:00", "19:00", "22:00", "01:00"};
const int kTimeHours[] = {5, 8, 12, 16, 19, 22, 1};
constexpr int kTimeCount = static_cast<int>(sizeof(kTimeNames) / sizeof(kTimeNames[0]));

const char* const kGravityNames[] = {"Normal", "Low", "Very Low", "None"};
constexpr int kGravityCount = 4;

const char* const kDensityNames[] = {"None", "x0.25", "x0.5", "x0.75", "Normal", "x1.5", "x2", "x3"};
const float kDensityVals[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f};
constexpr int kDensityCount = 8;

const char* const kSpeedUnitNames[] = {"KM/H", "MPH", "M/S"};
constexpr int kSpeedUnitCount = 3;

const char* const kAutoSpeedNames[] = {"60 km/h", "90 km/h", "120 km/h", "160 km/h"};
const float kAutoSpeedVals[] = {16.67f, 25.0f, 33.33f, 44.44f};

const char* const kWindNames[] = {"Natural", "Calm", "Light", "Strong", "Gale"};
const float kWindVals[] = {-1.0f, 0.0f, 3.0f, 9.0f, 20.0f};
constexpr int kWindCount = 5;

const char* const kPuddleNames[] = {"Natural", "Dry", "Damp", "Wet"};
const float kPuddleVals[] = {-1.0f, 0.0f, 0.35f, 0.85f};
constexpr int kPuddleCount = 4;

const char* const kOceanNames[] = {"Natural", "Calm", "Rough", "Storm"};
const int kOceanVals[] = {-1, 0, 6, 11};
constexpr int kOceanCount = 4;
constexpr int kAutoSpeedCount = 4;

const char* const kStarNames[] = {"0 Stars", "1 Star", "2 Stars", "3 Stars", "4 Stars", "5 Stars", "6 Stars"};
constexpr int kStarCount = static_cast<int>(sizeof(kStarNames) / sizeof(kStarNames[0]));

const char* const kRunNames[] = {"1x", "1.5x", "2x", "3x", "5x"};
const float kRunVals[] = {1.0f, 1.5f, 2.0f, 3.0f, 5.0f};
constexpr int kRunCount = 5;

const char* const kJumpNames[] = {"3 m", "5 m", "10 m", "20 m", "50 m"};
const float kJumpVals[] = {3.0f, 5.0f, 10.0f, 20.0f, 50.0f};
constexpr int kJumpCount = 5;

const char* const kPowerNames[] = {"Stock", "x1.5", "x2", "x3", "x5", "x10", "x25", "x50"};
const float kPowerVals[] = {1.0f, 1.5f, 2.0f, 3.0f, 5.0f, 10.0f, 25.0f, 50.0f};
constexpr int kPowerCount = 8;

const char* const kTopNames[] = {"Stock", "+10%", "+20%", "+30%", "+40%", "+50%"};
const int kTopPct[] = {0, 10, 20, 30, 40, 50};
constexpr int kTopCount = 6;

const char* const kBrakeNames[] = {"Stock", "2x", "3x", "5x", "10x", "Instant"};
constexpr int kBrakeCount = 6;

const char* const kGripNames[] = {"Stock", "125%", "150%", "200%", "300%", "500%"};
const float kGripVals[] = {1.0f, 1.25f, 1.5f, 2.0f, 3.0f, 5.0f};
constexpr int kGripCount = 6;

const char* const kBrakeForceNames[] = {"Stock", "1.5x", "2x", "3x", "5x"};
const float kBrakeForceVals[] = {1.0f, 1.5f, 2.0f, 3.0f, 5.0f};
constexpr int kBrakeForceCount = 5;

const char* const kMassNames[] = {"Stock", "750 kg", "1250 kg", "2000 kg", "3500 kg", "6000 kg"};
const float kMassVals[] = {0.0f, 750.0f, 1250.0f, 2000.0f, 3500.0f, 6000.0f};
constexpr int kMassCount = 6;

const char* const kSpeedCapNames[] = {"Stock", "100 km/h", "180 km/h", "250 km/h", "350 km/h", "500 km/h"};
const float kSpeedCapVals[] = {0.0f, 27.78f, 50.0f, 69.44f, 97.22f, 138.89f};
constexpr int kSpeedCapCount = 6;

const char* const kSteerNames[] = {"Stock", "0.7x", "0.85x", "1.15x", "1.3x"};
const float kSteerVals[] = {1.0f, 0.7f, 0.85f, 1.15f, 1.3f};
constexpr int kSteerCount = 5;

const char* const kPaintNames[] = {"Stock", "Red", "Blue", "Green", "Yellow", "White",
                                   "Black", "Orange", "Purple", "Pink", "Cyan", "Gold"};
const uint32_t kPaintRgb[] = {0, 0xFF2020, 0x2050FF, 0x20C040, 0xFFD020, 0xF2F2F2,
                              0x101010, 0xFF8000, 0x9020D0, 0xFF50A0, 0x20D0D0, 0xE0B030};
constexpr int kPaintCount = 12;
#include "rainbow_data.inc"

const char* const kVJumpNames[] = {"1 m", "2 m", "3 m", "5 m", "8 m", "10 m"};
const float kVJumpVals[] = {1.0f, 2.0f, 3.0f, 5.0f, 8.0f, 10.0f};
constexpr int kVJumpCount = 6;

const char* const kEffectNames[] = {"Off", "Night Vision", "Drunk", "Underwater"};
constexpr int kEffectCount = 4;

const char* const kUiTransparencyNames[] = {"0%", "10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%"};
constexpr int kUiTransparencyCount = 9;

// VISE core owner used by No Recoil, and 1.0.2.1 native ids used by the screen effects
// (same calls that VISE's own verified menu uses on this game build).
constexpr uint64_t kOwnerRecoil = 0x50552D5245434F49ULL;  // "PU-RECOI"
constexpr uint64_t N_SET_NIGHTVISION = 0x2F40D851A5AE175EULL;
constexpr uint64_t N_GET_USING_NIGHTVISION = 0x52ABE06D336CE110ULL;
constexpr uint64_t N_GET_TIMECYCLE_MODIFIER_INDEX = 0x6C1D4C2C58FAC6BDULL;
constexpr uint64_t N_CLEAR_TIMECYCLE_MODIFIER = 0x29CB6E04F1C0B50DULL;
constexpr uint64_t N_SET_TIMECYCLE_MODIFIER_STRENGTH = 0x3AB3C0C80248B363ULL;
constexpr uint64_t N_SET_TIMECYCLE_MODIFIER_BY_HASH = 0xDF6B189FEBC2F881ULL;
constexpr uint64_t N_ANIMPOSTFX_STOP_ALL = 0xB39B02DE99A9F5F2ULL;

// ---- Globals --------------------------------------------------------------
HMODULE g_module = nullptr;
std::wstring g_dataDir;
std::wstring g_settingsPath;
std::vector<MenuCategory> g_menu;
MenuState g_state;
char g_status[160] = {};
ULONGLONG g_statusTick = 0;
Entity g_lastPed{};
Entity g_guardedVeh{};
Entity g_noclipEnt{};
Vector3 g_noclipPos{};
Entity g_sirenVeh{};
Entity g_fuelVeh{};
float g_speedMps = 0.0f;

// ---- Key queue ------------------------------------------------------------
constexpr int kKeyCap = 64;
std::atomic<uint32_t> g_keyHead{0};
std::atomic<uint32_t> g_keyTail{0};
uint32_t g_keys[kKeyCap] = {};

void pushKey(uint32_t vk) {
    const uint32_t head = g_keyHead.load(std::memory_order_relaxed);
    const uint32_t next = (head + 1) % kKeyCap;
    if (next == g_keyTail.load(std::memory_order_acquire)) return;
    g_keys[head] = vk;
    g_keyHead.store(next, std::memory_order_release);
}

bool popKey(uint32_t& vk) {
    const uint32_t tail = g_keyTail.load(std::memory_order_relaxed);
    if (tail == g_keyHead.load(std::memory_order_acquire)) return false;
    vk = g_keys[tail];
    g_keyTail.store((tail + 1) % kKeyCap, std::memory_order_release);
    return true;
}

bool g_padSeen = false;  // getPadState gave a pad this frame

void onKey(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore,
           BOOL isUpNow) {
    (void)repeats;
    (void)scanCode;
    (void)isExtended;
    (void)isWithAlt;
    if (isUpNow || wasDownBefore) return;
    // Pad buttons arrive here too. Use them only as a fallback when getPadState
    // has no pad, so one press is never handled twice.
    if (key >= 0xC3 && key <= 0xD2) {
        if (g_padSeen) return;
        uint32_t mapped = 0;
        if (key == VK_GAMEPAD_A) mapped = VK_RETURN;
        else if (key == VK_GAMEPAD_B) mapped = VK_BACK;
        else if (key == VK_GAMEPAD_DPAD_UP) mapped = VK_UP;
        else if (key == VK_GAMEPAD_DPAD_DOWN) mapped = VK_DOWN;
        else if (key == VK_GAMEPAD_DPAD_LEFT) mapped = VK_LEFT;
        else if (key == VK_GAMEPAD_DPAD_RIGHT) mapped = VK_RIGHT;
        if (mapped) {
            g_inputKind = (getPadKind() == VH_PAD_PLAYSTATION) ? 2 : 1;
            pushKey(mapped);
        }
        return;
    }
    if (key > 0 && key < 256) {
        g_inputKind = 0;
        pushKey(key);
    }
}

// ---- Small helpers --------------------------------------------------------
std::string toUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], n, nullptr, nullptr);
    return out;
}

void appendLog(const char* text) {
    if (g_dataDir.empty()) return;
    const std::wstring path = g_dataDir + L"menu.log";
    FILE* f = _wfopen(path.c_str(), L"ab");
    if (!f) return;
    std::fprintf(f, "%s\n", text);
    std::fclose(f);
}

void setStatus(const char* text) {
    std::snprintf(g_status, sizeof(g_status), "%s", text);
    g_statusTick = GetTickCount64();
}

void saveSettings() {
    if (g_settingsPath.empty()) return;
    FILE* f = _wfopen(g_settingsPath.c_str(), L"wb");
    if (!f) return;
    std::fprintf(f,
                 "[menu]\n"
                 "god=%d\n"
                 "never_wanted=%d\n"
                 "infinite_ammo=%d\n"
                 "no_ragdoll=%d\n"
                 "stamina=%d\n"
                 "invisible=%d\n"
                 "police_ignore=%d\n"
                 "lock_wanted=%d\n"
                 "wanted_level=%d\n"
                 "health_regen=%d\n"
                 "no_eject=%d\n"
                 "freeze_player=%d\n"
                 "everyone_ignore=%d\n"
                 "noclip=%d\n"
                 "run_speed=%d\n"
                 "super_jump=%d\n"
                 "jump_height=%d\n"
                 "power=%d\n"
                 "top_speed=%d\n"
                 "brake=%d\n"
                 "grip=%d\n"
                 "brake_force=%d\n"
                 "mass=%d\n"
                 "speed_cap=%d\n"
                 "steering=%d\n"
                 "paint_primary=%d\n"
                 "paint_secondary=%d\n"
                 "nitrous=%d\n"
                 "siren=%d\n"
                 "infinite_fuel=%d\n"
                 "speedo=%d\n"
                 "vjump_height=%d\n"
                 "vehicle_god=%d\n"
                 "auto_repair=%d\n"
                 "always_clean=%d\n"
                 "spawn_inside=%d\n"
                 "spawn_despawn_prev=%d\n"
                 "spawn_unlock=%d\n"
                 "spawn_no_tracker=%d\n"
                 "freeze_time=%d\n"
                 "slow_motion=%d\n"
                 "no_random_police=%d\n"
                 "weather=%d\n"
                 "time=%d\n"
                 "vehicle=%d\n"
                 "vehicle_class=%d\n"
                 "focus=%d\n"
                 "gravity=%d\n"
                 "traffic=%d\n"
                 "peds=%d\n"
                 "speed_unit=%d\n"
                 "jump_forward=%d\n"
                 "explosive_landing=%d\n"
                 "auto_speed=%d\n"
                 "saved_pos=%d\n"
                 "saved_x=%d\n"
                 "saved_y=%d\n"
                 "saved_z=%d\n"
                 "money_amount=%d\n"
                 "no_recoil=%d\n"
                 "first_person=%d\n"
                 "siren_traffic=%d\n"
                 "rainbow_paint=%d\n"
                 "screen_effect=%d\n"
                 "never_drown=%d\n"
                 "no_critical_hits=%d\n"
                 "sprint_indoors=%d\n"
                 "no_restricted_areas=%d\n"
                 "bulletproof_tyres=%d\n"
                 "blackout=%d\n"
                 "bulletproof=%d\n"
                 "fireproof=%d\n"
                 "explosionproof=%d\n"
                 "meleeproof=%d\n"
                 "lock_doors=%d\n"
                 "auto_flip=%d\n"
                 "ui_x=%d\n"
                 "ui_y=%d\n"
                 "ui_size=%d\n"
                 "ui_theme=%d\n"
                 "ui_r=%d\n"
                 "ui_g=%d\n"
                 "ui_b=%d\n"
                 "ui_transparency=%d\n"
                 "explosive_ammo=%d\n"
                 "fire_ammo=%d\n"
                 "one_hit_kill=%d\n"
                 "high_beams=%d\n"
                 "light_show=%d\n"
                 "horn_boost=%d\n"
                 "wind=%d\n"
                 "puddle=%d\n"
                 "ocean=%d\n"
                 "explosive_punch=%d\n"
                 "air_glide=%d\n"
                 "vehicle_invisible=%d\n"
                 "explosion_gun=%d\n"
                 "lightning_gun=%d\n"
                 "teleport_gun=%d\n"
                 "zero_gravity=%d\n"
                 "freeze_weather=%d\n"
                 "saved_pos_2=%d\n"
                 "saved_x_2=%d\n"
                 "saved_y_2=%d\n"
                 "saved_z_2=%d\n",
                 g_god ? 1 : 0, g_neverWanted ? 1 : 0, g_infiniteAmmo ? 1 : 0, g_noRagdoll ? 1 : 0,
                 g_stamina ? 1 : 0, g_invisible ? 1 : 0, g_policeIgnore ? 1 : 0, g_lockWanted ? 1 : 0,
                 g_wantedLevel, g_healthRegen ? 1 : 0, g_noEject ? 1 : 0, g_freezePlayer ? 1 : 0,
                 g_everyoneIgnore ? 1 : 0, g_noclip ? 1 : 0, g_runSpeedIndex, g_superJump ? 1 : 0,
                 g_jumpHeightIndex, g_powerIndex, g_topSpeedIndex, g_brakeIndex, g_gripIndex, g_brakeForceIndex, g_massIndex,
                 g_speedCapIndex, g_steerIndex, g_paintPrimaryIndex, g_paintSecondaryIndex, g_nitrous ? 1 : 0,
                 g_siren ? 1 : 0, g_infiniteFuel ? 1 : 0, g_showSpeedo ? 1 : 0, g_vjumpHeightIndex,
                 g_vehicleGod ? 1 : 0, g_autoRepair ? 1 : 0, g_alwaysClean ? 1 : 0, g_spawnInside ? 1 : 0,
                 g_spawnDespawnPrev ? 1 : 0, g_spawnUnlock ? 1 : 0, g_spawnNoTracker ? 1 : 0,
                 g_freezeTime ? 1 : 0, g_slowMotion ? 1 : 0, g_noRandomPolice ? 1 : 0, g_weatherIndex, g_timeIndex, g_vehicleIndex,
                 g_vehicleClassIndex, g_focus ? 1 : 0, g_gravityIndex, g_trafficIndex, g_pedsIndex, g_speedUnitIndex,
                 g_jumpForward ? 1 : 0, g_explosiveLanding ? 1 : 0, g_autoSpeedIndex,
                 g_hasSavedPos ? 1 : 0, static_cast<int>(g_savedPosX * 100.0f), static_cast<int>(g_savedPosY * 100.0f),
                 static_cast<int>(g_savedPosZ * 100.0f), g_moneyIndex,
                 g_noRecoil ? 1 : 0, g_firstPerson ? 1 : 0, g_sirenTraffic ? 1 : 0, g_rainbowPaint ? 1 : 0,
                 g_screenEffectIndex, g_neverDrown ? 1 : 0, g_noCriticalHits ? 1 : 0, g_sprintIndoors ? 1 : 0,
                 g_noRestrictedAreas ? 1 : 0, g_bulletproofTyres ? 1 : 0, g_blackout ? 1 : 0,
                 g_bulletproof ? 1 : 0, g_fireproof ? 1 : 0, g_explosionproof ? 1 : 0, g_meleeproof ? 1 : 0,
                 g_lockDoors ? 1 : 0, g_autoFlip ? 1 : 0,
                 static_cast<int>(g_uiOffX * 1000.0f), static_cast<int>(g_uiOffY * 1000.0f), g_uiSizeIndex, g_uiThemeIndex,
                 g_uiCustomR, g_uiCustomG, g_uiCustomB, g_uiTransparencyIndex,
                 g_explosiveAmmo ? 1 : 0, g_fireAmmo ? 1 : 0, g_oneHitKill ? 1 : 0, g_highBeams ? 1 : 0,
                 g_lightShow ? 1 : 0, g_hornBoost ? 1 : 0, g_windIndex, g_puddleIndex, g_oceanIndex,
                 g_explosivePunch ? 1 : 0, g_airGlide ? 1 : 0, g_vehicleInvisible ? 1 : 0,
                 g_explosionGun ? 1 : 0, g_lightningGun ? 1 : 0, g_teleportGun ? 1 : 0,
                 g_zeroGravity ? 1 : 0, g_freezeWeather ? 1 : 0,
                 g_hasSavedPos2 ? 1 : 0, static_cast<int>(g_savedPosX2 * 100.0f),
                 static_cast<int>(g_savedPosY2 * 100.0f), static_cast<int>(g_savedPosZ2 * 100.0f));
    for (size_t i = 0; i < g_history.size(); ++i)
        std::fprintf(f, "history_%d=%d|%s\n", static_cast<int>(i), g_history[i].cls, g_history[i].model.c_str());
    for (size_t i = 0; i < g_favorites.size(); ++i)
        std::fprintf(f, "favorite_%d=%d|%s\n", static_cast<int>(i), g_favorites[i].cls, g_favorites[i].model.c_str());
    for (int i = 0; i < kPresetCount; ++i) {
        const SpawnPreset& p = g_presets[i];
        if (p.set)
            std::fprintf(f, "preset_%d=1|%d|%s|%d|%d|%d|%d\n", i, p.cls, p.model.c_str(), p.inside ? 1 : 0,
                         p.despawn ? 1 : 0, p.unlock ? 1 : 0, p.noTracker ? 1 : 0);
        else
            std::fprintf(f, "preset_%d=0\n", i);
    }
    std::fclose(f);
}

void loadSettings() {
    if (g_settingsPath.empty()) return;
    FILE* f = _wfopen(g_settingsPath.c_str(), L"rb");
    if (!f) return;
    g_history.clear();
    g_favorites.clear();
    g_searchResults.clear();
    for (int i = 0; i < kPresetCount; ++i) g_presets[i] = SpawnPreset{};
    char line[160];
    while (std::fgets(line, sizeof(line), f)) {
        char* eq = std::strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char* key = line;
        while (*key == ' ' || *key == '\t') ++key;
        char* end = key + std::strlen(key);
        while (end > key && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) --end;
        *end = '\0';
        const int value = std::atoi(eq + 1);
        if (std::strcmp(key, "god") == 0) g_god = value != 0;
        else if (std::strcmp(key, "never_wanted") == 0) g_neverWanted = value != 0;
        else if (std::strcmp(key, "infinite_ammo") == 0) g_infiniteAmmo = value != 0;
        else if (std::strcmp(key, "no_ragdoll") == 0) g_noRagdoll = value != 0;
        else if (std::strcmp(key, "stamina") == 0) g_stamina = value != 0;
        else if (std::strcmp(key, "invisible") == 0) g_invisible = value != 0;
        else if (std::strcmp(key, "police_ignore") == 0) g_policeIgnore = value != 0;
        else if (std::strcmp(key, "lock_wanted") == 0) g_lockWanted = value != 0;
        else if (std::strcmp(key, "wanted_level") == 0) g_wantedLevel = value;
        else if (std::strcmp(key, "health_regen") == 0) g_healthRegen = value != 0;
        else if (std::strcmp(key, "no_eject") == 0) g_noEject = value != 0;
        else if (std::strcmp(key, "freeze_player") == 0) g_freezePlayer = value != 0;
        else if (std::strcmp(key, "everyone_ignore") == 0) g_everyoneIgnore = value != 0;
        else if (std::strcmp(key, "noclip") == 0) g_noclip = value != 0;
        else if (std::strcmp(key, "run_speed") == 0) g_runSpeedIndex = value;
        else if (std::strcmp(key, "super_jump") == 0) g_superJump = value != 0;
        else if (std::strcmp(key, "jump_height") == 0) g_jumpHeightIndex = value;
        else if (std::strcmp(key, "power") == 0) g_powerIndex = value;
        else if (std::strcmp(key, "top_speed") == 0) g_topSpeedIndex = value;
        else if (std::strcmp(key, "brake") == 0) g_brakeIndex = value;
        else if (std::strcmp(key, "grip") == 0) g_gripIndex = value;
        else if (std::strcmp(key, "brake_force") == 0) g_brakeForceIndex = value;
        else if (std::strcmp(key, "mass") == 0) g_massIndex = value;
        else if (std::strcmp(key, "speed_cap") == 0) g_speedCapIndex = value;
        else if (std::strcmp(key, "steering") == 0) g_steerIndex = value;
        else if (std::strcmp(key, "paint_primary") == 0) g_paintPrimaryIndex = value;
        else if (std::strcmp(key, "paint_secondary") == 0) g_paintSecondaryIndex = value;
        else if (std::strcmp(key, "nitrous") == 0) g_nitrous = value != 0;
        else if (std::strcmp(key, "siren") == 0) g_siren = value != 0;
        else if (std::strcmp(key, "infinite_fuel") == 0) g_infiniteFuel = value != 0;
        else if (std::strcmp(key, "speedo") == 0) g_showSpeedo = value != 0;
        else if (std::strcmp(key, "vjump_height") == 0) g_vjumpHeightIndex = value;
        else if (std::strcmp(key, "vehicle_god") == 0) g_vehicleGod = value != 0;
        else if (std::strcmp(key, "auto_repair") == 0) g_autoRepair = value != 0;
        else if (std::strcmp(key, "always_clean") == 0) g_alwaysClean = value != 0;
        else if (std::strcmp(key, "spawn_inside") == 0) g_spawnInside = value != 0;
        else if (std::strcmp(key, "spawn_despawn_prev") == 0) g_spawnDespawnPrev = value != 0;
        else if (std::strcmp(key, "spawn_unlock") == 0) g_spawnUnlock = value != 0;
        else if (std::strcmp(key, "spawn_no_tracker") == 0) g_spawnNoTracker = value != 0;
        else if (std::strcmp(key, "freeze_time") == 0) g_freezeTime = value != 0;
        else if (std::strcmp(key, "slow_motion") == 0) g_slowMotion = value != 0;
        else if (std::strcmp(key, "no_random_police") == 0) g_noRandomPolice = value != 0;
        else if (std::strcmp(key, "weather") == 0) g_weatherIndex = value;
        else if (std::strcmp(key, "time") == 0) g_timeIndex = value;
        else if (std::strcmp(key, "vehicle") == 0) g_vehicleIndex = value;
        else if (std::strcmp(key, "vehicle_class") == 0) g_vehicleClassIndex = value;
        else if (std::strcmp(key, "ui_x") == 0) g_uiOffX = static_cast<float>(value) / 1000.0f;
        else if (std::strcmp(key, "ui_y") == 0) g_uiOffY = static_cast<float>(value) / 1000.0f;
        else if (std::strcmp(key, "ui_size") == 0) g_uiSizeIndex = value;
        else if (std::strcmp(key, "ui_theme") == 0) g_uiThemeIndex = value;
        else if (std::strcmp(key, "ui_r") == 0) g_uiCustomR = value;
        else if (std::strcmp(key, "ui_g") == 0) g_uiCustomG = value;
        else if (std::strcmp(key, "ui_b") == 0) g_uiCustomB = value;
        else if (std::strcmp(key, "ui_transparency") == 0) g_uiTransparencyIndex = value;
        else if (std::strcmp(key, "focus") == 0) g_focus = value != 0;
        else if (std::strcmp(key, "gravity") == 0) g_gravityIndex = value;
        else if (std::strcmp(key, "traffic") == 0) g_trafficIndex = value;
        else if (std::strcmp(key, "peds") == 0) g_pedsIndex = value;
        else if (std::strcmp(key, "speed_unit") == 0) g_speedUnitIndex = value;
        else if (std::strcmp(key, "jump_forward") == 0) g_jumpForward = value != 0;
        else if (std::strcmp(key, "explosive_landing") == 0) g_explosiveLanding = value != 0;
        else if (std::strcmp(key, "auto_speed") == 0) g_autoSpeedIndex = value;
        else if (std::strcmp(key, "saved_pos") == 0) g_hasSavedPos = value != 0;
        else if (std::strcmp(key, "saved_x") == 0) g_savedPosX = static_cast<float>(value) / 100.0f;
        else if (std::strcmp(key, "saved_y") == 0) g_savedPosY = static_cast<float>(value) / 100.0f;
        else if (std::strcmp(key, "saved_z") == 0) g_savedPosZ = static_cast<float>(value) / 100.0f;
        else if (std::strcmp(key, "saved_pos_2") == 0) g_hasSavedPos2 = value != 0;
        else if (std::strcmp(key, "saved_x_2") == 0) g_savedPosX2 = static_cast<float>(value) / 100.0f;
        else if (std::strcmp(key, "saved_y_2") == 0) g_savedPosY2 = static_cast<float>(value) / 100.0f;
        else if (std::strcmp(key, "saved_z_2") == 0) g_savedPosZ2 = static_cast<float>(value) / 100.0f;
        else if (std::strcmp(key, "money_amount") == 0) g_moneyIndex = value;
        else if (std::strcmp(key, "no_recoil") == 0) g_noRecoil = value != 0;
        else if (std::strcmp(key, "first_person") == 0) g_firstPerson = value != 0;
        else if (std::strcmp(key, "siren_traffic") == 0) g_sirenTraffic = value != 0;
        else if (std::strcmp(key, "rainbow_paint") == 0) g_rainbowPaint = value != 0;
        else if (std::strcmp(key, "screen_effect") == 0) g_screenEffectIndex = value;
        else if (std::strcmp(key, "never_drown") == 0) g_neverDrown = value != 0;
        else if (std::strcmp(key, "no_critical_hits") == 0) g_noCriticalHits = value != 0;
        else if (std::strcmp(key, "sprint_indoors") == 0) g_sprintIndoors = value != 0;
        else if (std::strcmp(key, "no_restricted_areas") == 0) g_noRestrictedAreas = value != 0;
        else if (std::strcmp(key, "bulletproof_tyres") == 0) g_bulletproofTyres = value != 0;
        else if (std::strcmp(key, "blackout") == 0) g_blackout = value != 0;
        else if (std::strcmp(key, "bulletproof") == 0) g_bulletproof = value != 0;
        else if (std::strcmp(key, "fireproof") == 0) g_fireproof = value != 0;
        else if (std::strcmp(key, "explosionproof") == 0) g_explosionproof = value != 0;
        else if (std::strcmp(key, "meleeproof") == 0) g_meleeproof = value != 0;
        else if (std::strcmp(key, "lock_doors") == 0) g_lockDoors = value != 0;
        else if (std::strcmp(key, "auto_flip") == 0) g_autoFlip = value != 0;
        else if (std::strcmp(key, "explosive_ammo") == 0) g_explosiveAmmo = value != 0;
        else if (std::strcmp(key, "fire_ammo") == 0) g_fireAmmo = value != 0;
        else if (std::strcmp(key, "one_hit_kill") == 0) g_oneHitKill = value != 0;
        else if (std::strcmp(key, "high_beams") == 0) g_highBeams = value != 0;
        else if (std::strcmp(key, "light_show") == 0) g_lightShow = value != 0;
        else if (std::strcmp(key, "horn_boost") == 0) g_hornBoost = value != 0;
        else if (std::strcmp(key, "wind") == 0) g_windIndex = value;
        else if (std::strcmp(key, "puddle") == 0) g_puddleIndex = value;
        else if (std::strcmp(key, "ocean") == 0) g_oceanIndex = value;
        else if (std::strcmp(key, "explosive_punch") == 0) g_explosivePunch = value != 0;
        else if (std::strcmp(key, "air_glide") == 0) g_airGlide = value != 0;
        else if (std::strcmp(key, "vehicle_invisible") == 0) g_vehicleInvisible = value != 0;
        else if (std::strcmp(key, "explosion_gun") == 0) g_explosionGun = value != 0;
        else if (std::strcmp(key, "lightning_gun") == 0) g_lightningGun = value != 0;
        else if (std::strcmp(key, "teleport_gun") == 0) g_teleportGun = value != 0;
        else if (std::strcmp(key, "zero_gravity") == 0) g_zeroGravity = value != 0;
        else if (std::strcmp(key, "freeze_weather") == 0) g_freezeWeather = value != 0;
        if (std::strncmp(key, "history_", 8) == 0) parseCarLine(eq + 1, g_history, kHistoryMax);
        else if (std::strncmp(key, "favorite_", 9) == 0) parseCarLine(eq + 1, g_favorites, kFavoriteMax);
        else if (std::strncmp(key, "preset_", 7) == 0) parsePresetLine(key + 7, eq + 1);
    }
    std::fclose(f);
    if (g_weatherIndex < 0 || g_weatherIndex >= kWeatherCount) g_weatherIndex = 0;
    if (g_timeIndex < 0 || g_timeIndex >= kTimeCount) g_timeIndex = 0;
    if (g_vehicleClassIndex < 0 || g_vehicleClassIndex >= kVehicleClassCount) g_vehicleClassIndex = 0;
    if (g_vehicleIndex < 0 || g_vehicleIndex >= kVehicleClasses[g_vehicleClassIndex].count) g_vehicleIndex = 0;
    if (g_wantedLevel < 0 || g_wantedLevel >= kStarCount) g_wantedLevel = 0;
    if (g_runSpeedIndex < 0 || g_runSpeedIndex >= kRunCount) g_runSpeedIndex = 0;
    if (g_jumpHeightIndex < 0 || g_jumpHeightIndex >= kJumpCount) g_jumpHeightIndex = 0;
    if (g_powerIndex < 0 || g_powerIndex >= kPowerCount) g_powerIndex = 0;
    if (g_topSpeedIndex < 0 || g_topSpeedIndex >= kTopCount) g_topSpeedIndex = 0;
    if (g_brakeIndex < 0 || g_brakeIndex >= kBrakeCount) g_brakeIndex = 0;
    if (g_gripIndex < 0 || g_gripIndex >= kGripCount) g_gripIndex = 0;
    if (g_brakeForceIndex < 0 || g_brakeForceIndex >= kBrakeForceCount) g_brakeForceIndex = 0;
    if (g_massIndex < 0 || g_massIndex >= kMassCount) g_massIndex = 0;
    if (g_speedCapIndex < 0 || g_speedCapIndex >= kSpeedCapCount) g_speedCapIndex = 0;
    if (g_steerIndex < 0 || g_steerIndex >= kSteerCount) g_steerIndex = 0;
    if (g_paintPrimaryIndex < 0 || g_paintPrimaryIndex >= kPaintCount) g_paintPrimaryIndex = 0;
    if (g_paintSecondaryIndex < 0 || g_paintSecondaryIndex >= kPaintCount) g_paintSecondaryIndex = 0;
    if (g_moneyIndex < 0 || g_moneyIndex >= kMoneyCount) g_moneyIndex = 1;
    if (g_uiSizeIndex < 0 || g_uiSizeIndex >= kUiSizeCount) g_uiSizeIndex = 1;
    if (g_uiThemeIndex < 0 || g_uiThemeIndex >= kUiThemeCount) g_uiThemeIndex = 0;
    if (g_uiTransparencyIndex < 0 || g_uiTransparencyIndex >= kUiTransparencyCount) g_uiTransparencyIndex = 0;
    if (g_screenEffectIndex < 0 || g_screenEffectIndex >= kEffectCount) g_screenEffectIndex = 0;
    if (g_uiCustomR < 0) g_uiCustomR = 0;
    if (g_uiCustomR > 255) g_uiCustomR = 255;
    if (g_uiCustomG < 0) g_uiCustomG = 0;
    if (g_uiCustomG > 255) g_uiCustomG = 255;
    if (g_uiCustomB < 0) g_uiCustomB = 0;
    if (g_uiCustomB > 255) g_uiCustomB = 255;
    if (g_uiOffX < -0.30f) g_uiOffX = -0.30f;
    if (g_uiOffX > 0.30f) g_uiOffX = 0.30f;
    if (g_uiOffY < -0.30f) g_uiOffY = -0.30f;
    if (g_uiOffY > 0.30f) g_uiOffY = 0.30f;
    if (g_vjumpHeightIndex < 0 || g_vjumpHeightIndex >= kVJumpCount) g_vjumpHeightIndex = 2;
    if (g_gravityIndex < 0 || g_gravityIndex >= kGravityCount) g_gravityIndex = 0;
    if (g_trafficIndex < 0 || g_trafficIndex >= kDensityCount) g_trafficIndex = 4;
    if (g_pedsIndex < 0 || g_pedsIndex >= kDensityCount) g_pedsIndex = 4;
    if (g_speedUnitIndex < 0 || g_speedUnitIndex >= kSpeedUnitCount) g_speedUnitIndex = 0;
    if (g_autoSpeedIndex < 0 || g_autoSpeedIndex >= kAutoSpeedCount) g_autoSpeedIndex = 1;
    if (g_windIndex < 0 || g_windIndex >= kWindCount) g_windIndex = 0;
    if (g_puddleIndex < 0 || g_puddleIndex >= kPuddleCount) g_puddleIndex = 0;
    if (g_oceanIndex < 0 || g_oceanIndex >= kOceanCount) g_oceanIndex = 0;
    if (g_screenEffectIndex < 0 || g_screenEffectIndex >= kEffectCount) g_screenEffectIndex = 0;
    if (g_presetSlot < 0 || g_presetSlot >= kPresetCount) g_presetSlot = 0;
    g_searchResults.clear();
    g_historyIndex = 0;
    g_favoriteIndex = 0;
    g_searchIndex = 0;
    rebuildSpawnLists();
    syncCurrentFavorite();
}

// ---- Actions --------------------------------------------------------------
void actHeal() { setStatus(game::healPlayer() ? "Player healed." : "No player ped."); }

void actCleanUp() { setStatus(game::clearPedMarks() ? "Blood and wetness cleaned." : "No player ped."); }

void actClearWanted() { setStatus(game::clearWanted() ? "Wanted level cleared." : "No player ped."); }

void actRepair() { setStatus(game::repairVehicle() ? "Vehicle repaired." : "You are not in a vehicle."); }

void actSmashWindows() {
    setStatus(game::smashVehicleWindows() ? "Window glass smashed." : "You are not in a vehicle.");
}

void actBoost() { setStatus(game::boostVehicle() ? "Vehicle boosted." : "You are not in a vehicle."); }

void actFlip() { setStatus(game::flipVehicle() ? "Vehicle flipped upright." : "You are not in a vehicle."); }

void actEngineOn() { setStatus(game::vehicleEngineOn() ? "Engine started." : "You are not in a vehicle."); }

void actEngineOff() { setStatus(game::vehicleEngineOff() ? "Engine stopped." : "You are not in a vehicle."); }

void actOpenDoors() { setStatus(game::openAllVehicleDoors() ? "All doors opened." : "You are not in a vehicle."); }

void actCloseDoors() { setStatus(game::closeAllVehicleDoors() ? "All doors closed." : "You are not in a vehicle."); }

void actFixTyres() { setStatus(game::fixTyres() ? "Tyres fixed." : "You are not in a vehicle."); }

void actStop() { setStatus(game::stopVehicle() ? "Vehicle stopped." : "You are not in a vehicle."); }

void actVJump() {
    setStatus(game::vehicleJump(kVJumpVals[g_vjumpHeightIndex]) ? "Vehicle jumped." : "You are not in a vehicle.");
}

void actDeleteVehicle() {
    setStatus(game::deleteVehicle() ? "Vehicle deleted." : "You are not in a vehicle.");
}

void actRemoveTracker() {
    setStatus(game::removeTracker() ? "Tracker removed." : "No tracker found or no vehicle.");
}

void actMoney() {
    setStatus(game::addMoney(50000) ? "Added $50,000 to wallet." : "Could not add money.");
}

void actAddMoney() {
    const bank::Result r = bank::walletAdd(kMoneyVals[g_moneyIndex]);
    char buf[140];
    if (r.ok && r.after > r.before) {
        std::snprintf(buf, sizeof(buf), "Added cash. Wallet now $%lld.", static_cast<long long>(r.after));
    } else {
        std::snprintf(buf, sizeof(buf), "%s", r.msg && r.msg[0] ? r.msg : "Could not add cash to wallet.");
    }
    setStatus(buf);
}

void actAddBank() {
    const bank::Result r = bank::deposit(kMoneyVals[g_moneyIndex]);
    char buf[140];
    if (r.ok && r.after > r.before) {
        std::snprintf(buf, sizeof(buf), "Added to BuckMe. Balance now $%lld.", static_cast<long long>(r.after));
    } else {
        std::snprintf(buf, sizeof(buf), "%s", r.msg ? r.msg : "Could not add to BuckMe.");
    }
    setStatus(buf);
}

void actRemoveMoney() {
    const bank::Result r = bank::walletRemove(kMoneyVals[g_moneyIndex]);
    char buf[140];
    if (r.ok && r.after < r.before) {
        std::snprintf(buf, sizeof(buf), "Removed from wallet. Balance now $%lld.", static_cast<long long>(r.after));
    } else {
        std::snprintf(buf, sizeof(buf), "%s", r.msg && r.msg[0] ? r.msg : "Could not remove cash from wallet.");
    }
    setStatus(buf);
}

void actRemoveBank() {
    const bank::Result r = bank::withdraw(kMoneyVals[g_moneyIndex]);
    char buf[140];
    if (r.ok) {
        std::snprintf(buf, sizeof(buf), "Removed from BuckMe. Balance now $%lld.", static_cast<long long>(r.after));
    } else {
        std::snprintf(buf, sizeof(buf), "%s", r.msg ? r.msg : "Could not remove from BuckMe.");
    }
    setStatus(buf);
}

void actStoryCash() {
    setStatus(addStoryCash() ? "Cash cheat added $250,000." : "Could not run the cash cheat.");
}

void actCheckUpdate() {
    if (update::busy() || !update::checkAsync()) {
        setStatus("An update task is already running.");
        return;
    }
    setStatus("Checking GitHub for updates...");
}

bool updateInstallReady() { return g_updateFound && !update::busy(); }

void actInstallUpdate() {
    if (!g_updateFound) {
        setStatus("Check for updates first.");
        return;
    }
    if (update::busy() || !update::installAsync()) {
        setStatus("An update task is already running.");
        return;
    }
    setStatus("Downloading and installing update...");
}

void actRefillAmmo() {
    char buf[96];
    const int n = game::refillAmmo(game::playerPed());
    if (n > 0) std::snprintf(buf, sizeof(buf), "Ammo refilled for %d weapon(s).", n);
    else std::snprintf(buf, sizeof(buf), "No weapons with ammo found.");
    setStatus(buf);
}

void actRefuel() { setStatus(game::refuelVehicle() ? "Vehicle refuelled." : "You are not in a vehicle."); }

void actUnlock() {
    setStatus(game::unlockVehicle() ? "Vehicle unlocked (no key needed)." : "You are not in a vehicle.");
}

void actAutoDrive() {
    setStatus(game::autoDriveToWaypoint(kAutoSpeedVals[g_autoSpeedIndex]) ? "Auto Drive started."
                                                                        : "Get in a car and set a waypoint.");
}

void actCruise() {
    setStatus(game::autoDriveCruise(kAutoSpeedVals[g_autoSpeedIndex]) ? "Cruising around." : "You are not in a vehicle.");
}

void actStopDrive() { setStatus(game::stopAutoDrive() ? "Auto Drive stopped." : "No player."); }

void actRefillFocus() {
    setStatus(game::refillFocus() ? "Focus refilled." : "Focus is not available for this character.");
}

void actSavePos() {
    Entity e = game::playerVehicle();
    if (!game::exists(e)) e = game::playerPed();
    if (!game::exists(e)) {
        setStatus("No player.");
        return;
    }
    const Vector3 p = game::coords(e);
    g_savedPosX = p.x;
    g_savedPosY = p.y;
    g_savedPosZ = p.z;
    g_hasSavedPos = true;
    saveSettings();
    setStatus("Position saved.");
}

void actGoSavedPos() {
    if (!g_hasSavedPos) {
        setStatus("No saved position yet.");
        return;
    }
    const Vector3 p{g_savedPosX, g_savedPosY, g_savedPosZ, 0.0f};
    setStatus(game::teleportToPos(p) ? "Teleported to saved position." : "No player.");
}

void actSavePos2() {
    Entity e = game::playerVehicle();
    if (!game::exists(e)) e = game::playerPed();
    if (!game::exists(e)) {
        setStatus("No player.");
        return;
    }
    const Vector3 p = game::coords(e);
    g_savedPosX2 = p.x;
    g_savedPosY2 = p.y;
    g_savedPosZ2 = p.z;
    g_hasSavedPos2 = true;
    saveSettings();
    setStatus("Position 2 saved.");
}

void actGoSavedPos2() {
    if (!g_hasSavedPos2) {
        setStatus("No saved position 2 yet.");
        return;
    }
    const Vector3 p{g_savedPosX2, g_savedPosY2, g_savedPosZ2, 0.0f};
    setStatus(game::teleportToPos(p) ? "Teleported to saved position 2." : "No player.");
}

void moveUi(float dx, float dy) {
    g_uiOffX += dx;
    g_uiOffY += dy;
    if (g_uiOffX < -0.30f) g_uiOffX = -0.30f;
    if (g_uiOffX > 0.30f) g_uiOffX = 0.30f;
    if (g_uiOffY < -0.30f) g_uiOffY = -0.30f;
    if (g_uiOffY > 0.30f) g_uiOffY = 0.30f;
    saveSettings();
    setStatus("Menu moved.");
}

void actUiUp() { moveUi(0.0f, -0.02f); }
void actUiDown() { moveUi(0.0f, 0.02f); }
void actUiLeft() { moveUi(-0.02f, 0.0f); }
void actUiRight() { moveUi(0.02f, 0.0f); }
void actUiResetPos() {
    g_uiOffX = 0.0f;
    g_uiOffY = 0.0f;
    saveSettings();
    setStatus("Menu position reset.");
}

void noclipStart() {
    Entity e = game::playerVehicle();
    if (!game::exists(e)) e = game::playerPed();
    if (!game::exists(e)) return;
    g_noclipEnt = e;
    g_noclipPos = game::coords(e);
    game::setFreezePosition(e, true);
    game::setEntityCollision(e, false);
}

void noclipStop() {
    if (game::exists(g_noclipEnt)) {
        game::setEntityCollision(g_noclipEnt, true);
        game::setFreezePosition(g_noclipEnt, false);
    }
    g_noclipEnt = {};
}

void noclipTick(float dt) {
    if (!g_noclip) return;
    if (!game::exists(g_noclipEnt)) noclipStart();
    if (!game::exists(g_noclipEnt)) return;
    game::setFreezePosition(g_noclipEnt, true);
    game::setEntityCollision(g_noclipEnt, false);
    if (g_state.open) return;
    const Vector3 gr = game::camRot();
    // In this game the camera angles come in radians.
    const float yaw = gr.z, pitch = gr.x;
    float fwd = (keyIsDown('W') ? 1.0f : 0.0f) - (keyIsDown('S') ? 1.0f : 0.0f);
    float side = (keyIsDown('D') ? 1.0f : 0.0f) - (keyIsDown('A') ? 1.0f : 0.0f);
    float up = ((keyIsDown(VK_SPACE) || keyIsDown('E')) ? 1.0f : 0.0f) -
               ((keyIsDown(VK_CONTROL) || keyIsDown('Q')) ? 1.0f : 0.0f);
    const float mult = (keyIsDown(VK_SHIFT) ? 4.0f : 1.0f) * (keyIsDown(VK_MENU) ? 0.25f : 1.0f);
    const float speed = 10.0f * mult * dt;
    const float fx = -std::sin(yaw) * std::cos(pitch), fy = std::cos(yaw) * std::cos(pitch), fz = std::sin(pitch);
    const float rx = std::cos(yaw), ry = std::sin(yaw);
    g_noclipPos.x += (fx * fwd + rx * side) * speed;
    g_noclipPos.y += (fy * fwd + ry * side) * speed;
    g_noclipPos.z += (fz * fwd + up) * speed;
    game::moveEntityCoords(g_noclipEnt, g_noclipPos);
    game::setEntityHeading(g_noclipEnt, yaw);
}

void actArmour() {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    game::giveArmour(ped, 100);
    setStatus("Armour given.");
}

void actLightning() {
    game::lightningFlash();
    setStatus("Lightning strike.");
}

void openUrl(const wchar_t* url) {
    ShellExecuteW(nullptr, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

void actLinkVise() {
    openUrl(L"https://github.com/letilav0/VISE");
    setStatus("Opening VISE on GitHub.");
}

void actLinkViceHook() {
    openUrl(L"https://github.com/0x000NULL/vicehook");
    setStatus("Opening ViceHook on GitHub.");
}

void actLinkLarp() {
    openUrl(L"https://github.com/larp-more-better/larp-more-better");
    setStatus("Opening Larp More Better on GitHub.");
}

void actLinkKerosene() {
    openUrl(L"https://github.com/ACDevkit/Kerosene");
    setStatus("Opening Kerosene on GitHub.");
}

void actLinkRealCarLogos() {
    openUrl(L"https://github.com/robin00795/gta6-real-car-logos");
    setStatus("Opening Real Car Logos on GitHub.");
}

void actLinkCraze() {
    openUrl(L"https://www.1001fonts.com/craze-font.html");
    setStatus("Opening Craze font page.");
}

void actLinkValty() {
    openUrl(L"https://www.1001fonts.com/valty-demo-font.html");
    setStatus("Opening Valty font page.");
}

void pruneMySpawns() {
    for (size_t i = 0; i < g_mySpawns.size();) {
        if (!game::exists(g_mySpawns[i])) {
            g_mySpawns[i] = g_mySpawns.back();
            g_mySpawns.pop_back();
        } else {
            ++i;
        }
    }
    if (g_lastSpawn.valid() && !game::exists(g_lastSpawn)) g_lastSpawn = {};
}

// Deletes every vehicle this menu spawned, except the one the player sits in. Two passes with a frame between.
void deleteOldSpawnsNow() {
    pruneMySpawns();
    for (size_t i = 0; i < g_mySpawns.size();) {
        const Entity e = g_mySpawns[i];
        if (!game::exists(e) || e == game::playerVehicle()) {
            ++i;
            continue;
        }
        Entity d = e;
        if (game::deleteEntitySafe(d)) {
            if (g_lastSpawn == e) g_lastSpawn = {};
            g_mySpawns[i] = g_mySpawns.back();
            g_mySpawns.pop_back();
        } else {
            ++i;
        }
    }
    WAIT(0);
    for (size_t i = 0; i < g_mySpawns.size();) {
        const Entity e = g_mySpawns[i];
        if (!game::exists(e) || e == game::playerVehicle()) {
            ++i;
            continue;
        }
        Entity d = e;
        if (game::deleteEntitySafe(d)) {
            if (g_lastSpawn == e) g_lastSpawn = {};
            g_mySpawns[i] = g_mySpawns.back();
            g_mySpawns.pop_back();
        } else {
            ++i;
        }
    }
    pruneMySpawns();
}

void spawnModelNow(const char* model, const char* display) {
    char buf[160];
    pruneMySpawns();
    {
        char dbg[200];
        std::snprintf(dbg, sizeof(dbg), "spawn %s: despawn_prev=%d last=%d exists=%d tracked=%d cur=%d", model,
                      g_spawnDespawnPrev ? 1 : 0, g_lastSpawn.valid() ? 1 : 0,
                      g_lastSpawn.valid() && game::exists(g_lastSpawn) ? 1 : 0, static_cast<int>(g_mySpawns.size()),
                      game::playerVehicle().valid() ? 1 : 0);
        appendLog(dbg);
    }
    // Despawn Previous: remove every earlier spawned car (not the one you sit in) before the new one is made.
    if (g_spawnDespawnPrev) {
        if (!game::isVehicleModelName(model)) {
            setStatus("Not a vehicle model in this game build.");
            return;
        }
        deleteOldSpawnsNow();
    }
    Entity veh{};
    if (game::spawnVehicleModel(model, g_spawnInside, &veh)) {
        if (g_spawnUnlock && veh.valid()) game::unlockVehicleEntity(veh);
        if (g_spawnNoTracker && veh.valid()) game::removeTrackerFrom(veh);
        // You sat in an old spawned car: remove it now that you are in the new one.
        if (g_spawnDespawnPrev) deleteOldSpawnsNow();
        if (veh.valid()) g_mySpawns.push_back(veh);
        g_lastSpawn = veh;
        {
            int hcls = -1;
            const VehClass& cur = currentVehicleClass();
            if (g_vehicleIndex >= 0 && g_vehicleIndex < cur.count &&
                std::strcmp(cur.models[g_vehicleIndex], model) == 0) {
                hcls = g_vehicleClassIndex;
            } else {
                for (int ci = 0; ci < kVehicleClassCount && hcls < 0; ++ci)
                    if (findCarIndex(ci, model) >= 0) hcls = ci;
            }
            if (hcls >= 0) recordHistory(hcls, model);
        }
        std::snprintf(buf, sizeof(buf), "Spawned %s.", display);
    } else {
        std::snprintf(buf, sizeof(buf), "Could not spawn %s.", display);
    }
    setStatus(buf);
}

void actDeleteLastSpawn() {
    pruneMySpawns();
    if (!g_lastSpawn.valid() || !game::exists(g_lastSpawn)) {
        setStatus("No spawned vehicle to delete.");
        return;
    }
    if (g_lastSpawn == game::playerVehicle()) {
        setStatus("You are in the last spawned vehicle.");
        return;
    }
    Entity d = g_lastSpawn;
    const bool ok = game::deleteEntitySafe(d);
    if (ok) g_lastSpawn = {};
    pruneMySpawns();
    setStatus(ok ? "Last spawned vehicle deleted." : "Could not delete the vehicle.");
}

void actDeleteAllSpawns() {
    pruneMySpawns();
    const int before = static_cast<int>(g_mySpawns.size());
    if (before == 0) {
        setStatus("No spawned vehicle to delete.");
        return;
    }
    // If you sit in a spawned vehicle, step out first so it can be deleted too.
    const Entity cur = game::playerVehicle();
    bool curTracked = false;
    for (const Entity& e : g_mySpawns) {
        if (e == cur) {
            curTracked = true;
            break;
        }
    }
    if (curTracked && !game::leaveVehicle(cur)) {
        setStatus("Could not get you out of the spawned vehicle.");
        return;
    }
    deleteOldSpawnsNow();
    pruneMySpawns();
    const int after = static_cast<int>(g_mySpawns.size());
    const int deleted = before - after;
    char dbuf[128];
    if (after == 0) {
        std::snprintf(dbuf, sizeof(dbuf), "Deleted %d spawned vehicle(s).", deleted);
    } else {
        std::snprintf(dbuf, sizeof(dbuf), "Deleted %d. %d spawned vehicle(s) are still in the world.", deleted, after);
    }
    setStatus(dbuf);
}

void actSpawn() {
    const VehClass& vc = currentVehicleClass();
    if (g_vehicleIndex < 0 || g_vehicleIndex >= vc.count) g_vehicleIndex = 0;
    const char* const* names = vehicleOptions(nullptr);
    const char* display = (names && names[g_vehicleIndex]) ? names[g_vehicleIndex] : vc.names[g_vehicleIndex];
    spawnModelNow(vc.models[g_vehicleIndex], display);
}

void actSpawnByName() {
    g_textKind = 1;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type a model name, then press Enter.");
}

void actSearchCar() {
    g_textKind = 2;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of a car name, then press Enter.");
}

void applyCarSearch(const char* query) {
    g_searchResults.clear();
    std::string q;
    if (query) {
        for (const char* p = query; *p; ++p) q.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(*p))));
    }
    if (q.empty()) {
        rebuildSpawnLists();
        setStatus("Type part of a car name first.");
        return;
    }
    auto contains = [&q](const char* text) {
        if (!text) return false;
        std::string low;
        for (const char* p = text; *p; ++p) low.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(*p))));
        return low.find(q) != std::string::npos;
    };
    for (int ci = 0; ci < kVehicleClassCount && static_cast<int>(g_searchResults.size()) < kSearchMax; ++ci) {
        const VehClass& c = kVehicleClasses[ci];
        for (int i = 0; i < c.count && static_cast<int>(g_searchResults.size()) < kSearchMax; ++i) {
            if (contains(carDisplayName(ci, i)) || contains(c.models[i])) {
                CarRef r;
                r.cls = ci;
                r.model = c.models[i];
                g_searchResults.push_back(r);
            }
        }
    }
    g_searchIndex = 0;
    rebuildSpawnLists();
    char buf[160];
    if (g_searchResults.empty()) {
        std::snprintf(buf, sizeof(buf), "No car matches \"%s\".", query);
    } else if (static_cast<int>(g_searchResults.size()) >= kSearchMax) {
        std::snprintf(buf, sizeof(buf), "First %d cars match \"%s\". Pick one in Search Result.", kSearchMax, query);
    } else {
        std::snprintf(buf, sizeof(buf), "%d car(s) match \"%s\". Pick one in Search Result.",
                      static_cast<int>(g_searchResults.size()), query);
    }
    setStatus(buf);
}

void spawnCarRef(int cls, const char* model) {
    const int idx = findCarIndex(cls, model);
    if (idx < 0) {
        setStatus("That car is not in this game build.");
        return;
    }
    selectCar(cls, model);
    spawnModelNow(model, carDisplayName(cls, g_vehicleIndex));
    saveSettings();
}

void actSpawnHistory() {
    if (g_history.empty()) {
        setStatus("No spawn history yet.");
        return;
    }
    const CarRef r = g_history[g_historyIndex % static_cast<int>(g_history.size())];
    spawnCarRef(r.cls, r.model.c_str());
}

void actSpawnFavorite() {
    if (g_favorites.empty()) {
        setStatus("No favorite cars yet. Turn on Favorite Current Car.");
        return;
    }
    const CarRef r = g_favorites[g_favoriteIndex % static_cast<int>(g_favorites.size())];
    spawnCarRef(r.cls, r.model.c_str());
}

void actSpawnSearch() {
    if (g_searchResults.empty()) {
        setStatus("Run Search Car by Name first.");
        return;
    }
    const CarRef r = g_searchResults[g_searchIndex % static_cast<int>(g_searchResults.size())];
    spawnCarRef(r.cls, r.model.c_str());
}

void actSpawnRandom() {
    int total = 0;
    for (int ci = 0; ci < kVehicleClassCount; ++ci) total += kVehicleClasses[ci].count;
    if (total <= 0) return;
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned>(GetTickCount64() & 0xffffffffu));
        seeded = true;
    }
    int pick = std::rand() % total;
    for (int ci = 0; ci < kVehicleClassCount; ++ci) {
        const VehClass& c = kVehicleClasses[ci];
        if (pick < c.count) {
            selectCar(ci, c.models[pick]);
            spawnModelNow(c.models[pick], carDisplayName(ci, pick));
            return;
        }
        pick -= c.count;
    }
}

void actSavePreset() {
    if (g_presetSlot < 0 || g_presetSlot >= kPresetCount) g_presetSlot = 0;
    const VehClass& c = currentVehicleClass();
    if (g_vehicleIndex < 0 || g_vehicleIndex >= c.count) {
        setStatus("Select a car first.");
        return;
    }
    SpawnPreset& p = g_presets[g_presetSlot];
    p.set = true;
    p.cls = g_vehicleClassIndex;
    p.model = c.models[g_vehicleIndex];
    p.inside = g_spawnInside;
    p.despawn = g_spawnDespawnPrev;
    p.unlock = g_spawnUnlock;
    p.noTracker = g_spawnNoTracker;
    saveSettings();
    char buf[160];
    std::snprintf(buf, sizeof(buf), "%s saved: %s.", kPresetSlotNames[g_presetSlot],
                  carDisplayName(g_vehicleClassIndex, g_vehicleIndex));
    setStatus(buf);
}

void actSpawnPreset() {
    if (g_presetSlot < 0 || g_presetSlot >= kPresetCount) g_presetSlot = 0;
    const SpawnPreset& p = g_presets[g_presetSlot];
    if (!p.set || findCarIndex(p.cls, p.model.c_str()) < 0) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "%s is empty. Save a car to it first.", kPresetSlotNames[g_presetSlot]);
        setStatus(buf);
        return;
    }
    g_spawnInside = p.inside;
    g_spawnDespawnPrev = p.despawn;
    g_spawnUnlock = p.unlock;
    g_spawnNoTracker = p.noTracker;
    spawnCarRef(p.cls, p.model.c_str());
}


void actTeleport() { setStatus(game::teleportToWaypoint() ? "Teleported to waypoint." : "No active waypoint."); }

void actNudge() { setStatus(game::nudgeUp(3.0f) ? "Moved up 3 m." : "No player."); }

void actTeleportForward() {
    setStatus(game::teleportForward() ? "Moved forward 6 m." : "No player.");
}

void actTeleportRoad() {
    setStatus(game::teleportToNearestRoad() ? "Teleported to nearest road." : "No road found nearby.");
}

void actBringVehicle() {
    setStatus(game::bringLastVehicle() ? "Brought last vehicle to you." : "No last vehicle found.");
}

void actDash() {
    Entity ped = game::playerPed();
    if (game::velocityDash(ped)) setStatus("Velocity Dash.");
    else setStatus("Stand on foot and wait for the dash to recharge.");
}

void actSkyLeap() {
    Entity ped = game::playerPed();
    setStatus(game::launchUp(ped, 28.0f) ? "Sky Leap." : "Stand on foot to use Sky Leap.");
}

void actAimTeleport() {
    setStatus(game::teleportToAimPoint() ? "Teleported to aim point (40 m)." : "No player or camera.");
}

void actUp25() {
    Entity target = game::playerVehicle();
    if (!game::exists(target)) target = game::playerPed();
    if (!game::exists(target)) {
        setStatus("No player.");
        return;
    }
    Vector3 p = game::coords(target);
    p.z += 25.0f;
    setStatus(game::teleportToPos(p) ? "Moved up 25 m." : "No player.");
}

void actDeleteTrains() {
    setStatus(game::deleteAllTrains() ? "All trains removed." : "Delete All Trains is not available.");
}

void actGravityWell() {
    setStatus(game::spawnGravityWell() ? "Gravity well placed 14 m ahead." : "Gravity well is not available.");
}

void actFillPopulation() {
    setStatus(game::fillPopulation() ? "Filled traffic and peds around you."
                                     : "Population fill is not available.");
}

void actTeleportSpace() {
    Entity target = game::playerVehicle();
    if (!game::exists(target)) target = game::playerPed();
    if (!game::exists(target)) {
        setStatus("No player.");
        return;
    }
    Vector3 p = game::coords(target);
    p.z = 4000.0f;
    setStatus(game::teleportToPos(p) ? "Teleported to 4000 m." : "No player.");
}

void actClearArea() {
    setStatus(game::clearAreaNearPlayer(100.0f) ? "Cleared traffic and peds within 100 m." : "No player.");
}

void actClearPeds() {
    setStatus(game::clearPedsNearPlayer(100.0f) ? "Cleared peds within 100 m." : "No player.");
}

void recoilApply(Entity ped);
void recoilClear();
void applyEffect(bool announce);
void sirenTrafficRelease();

void actResetToggles() {
    g_god = g_neverWanted = g_infiniteAmmo = g_noRagdoll = g_stamina = g_invisible = false;
    g_policeIgnore = g_lockWanted = g_healthRegen = g_noEject = g_freezePlayer = false;
    g_everyoneIgnore = false;
    g_superJump = false;
    game::resetSuperJump();
    if (g_noRecoil) recoilClear();
    g_noRecoil = false;
    if (g_firstPerson) cameraViewModeSet(-1);
    g_firstPerson = false;
    g_firstPersonApplied = false;
    if (g_sirenTraffic) sirenTrafficRelease();
    g_sirenTraffic = false;
    g_rainbowPaint = false;
    if (g_screenEffectIndex != 0) {
        g_screenEffectIndex = 0;
        applyEffect(false);
    }
    if (g_noclip) noclipStop();
    g_noclip = false;
    g_powerIndex = g_topSpeedIndex = g_brakeIndex = g_gripIndex = 0;
    g_brakeForceIndex = g_massIndex = g_speedCapIndex = g_steerIndex = 0;
    g_nitrous = false;
    g_infiniteFuel = false;
    g_showSpeedo = false;
    g_focus = false;
    g_gravityIndex = 0;
    game::setGravityLevel(0);
    game::gravityTick(game::playerPed(), 0, 0.0f);
    g_noRandomPolice = false;
    game::setRandomPolice(false);
    g_trafficIndex = 4;
    g_pedsIndex = 4;
    g_speedUnitIndex = 0;
    g_jumpForward = false;
    g_explosiveLanding = false;
    if (g_fuelVeh.valid() && game::exists(g_fuelVeh)) game::setFuelMinimum(g_fuelVeh, 0.0f);
    g_fuelVeh = {};
    if (g_siren) {
        Entity sv = game::playerVehicle();
        if (!game::exists(sv)) sv = g_sirenVeh;
        if (game::exists(sv)) game::setSiren(sv, false);
    }
    g_siren = false;
    g_sirenVeh = {};
    g_vehicleGod = g_autoRepair = g_alwaysClean = g_freezeTime = g_slowMotion = false;
    game::setClockPaused(false);
    game::setTimeScale(1.0f);
    Entity ped = game::playerPed();
    if (game::exists(ped)) {
        game::setEntityInvincible(ped, false);
        game::setNeverWanted(ped, false);
        game::setInfiniteAmmo(ped, false);
        game::setNoRagdoll(ped, false);
        game::setEntityVisible(ped, true);
        game::setPoliceIgnore(ped, false);
        game::setCanBeKnockedOff(ped, false);
        game::setFreezePosition(ped, false);
        game::setEveryoneIgnore(ped, false);
    }
    Entity veh = game::playerVehicle();
    if (game::exists(veh)) game::setVehicleProtected(veh, false);
    if (g_guardedVeh.valid() && game::exists(g_guardedVeh)) game::setVehicleProtected(g_guardedVeh, false);
    g_guardedVeh = {};
    g_neverDrown = g_noCriticalHits = g_sprintIndoors = g_sprintCapHeld = false;
    g_noRestrictedAreas = g_bulletproofTyres = g_blackout = false;
    g_bulletproof = g_fireproof = g_explosionproof = g_meleeproof = false;
    g_lockDoors = g_autoFlip = false;
    if (g_explosiveAmmo) game::setExplosiveAmmo(false);
    g_explosiveAmmo = false;
    if (g_fireAmmo) game::setFireAmmo(false);
    g_fireAmmo = false;
    if (g_oneHitKill && game::exists(ped)) game::setOutgoingDamage(ped, 1.0f);
    g_oneHitKill = false;
    if (g_highBeams) game::highBeamTick(veh, false);
    g_highBeams = false;
    if (g_lightShow) game::lightShowTick(veh, false, 0.0f);
    g_lightShow = false;
    g_hornBoost = false;
    g_explosivePunch = false;
    g_airGlide = false;
    if (g_vehicleInvisible) game::vehicleInvisibleTick(veh, false);
    g_vehicleInvisible = false;
    g_explosionGun = g_lightningGun = g_teleportGun = false;
    if (g_zeroGravity) game::zeroGravityTick(ped, false, 0.0f);
    g_zeroGravity = false;
    game::clearGravityWell();
    if (g_freezeWeather) game::setWeatherFrozen(false);
    g_freezeWeather = false;
    g_windIndex = 0;
    game::setWindSpeed(-1.0f);
    g_puddleIndex = 0;
    game::setPuddleOverride(-1.0f);
    g_oceanIndex = 0;
    game::setOceanBeaufort(-1, true);
    if (game::exists(ped)) {
        game::setPedConfigFlag(ped, 211, true);
        game::setPedConfigFlag(ped, 209, false);
        game::clearPedMaxMoveBlendRatio(ped);
        game::setEntityProofs(ped, 0);
    }
    if (game::exists(veh)) game::setVehicleTyresCanBurst(veh, true);
    game::disableFarArtificialLights(false);
    game::setBlackoutTimecycle(false);
    g_rbVeh = {};
    g_rbLastRgb = 0;
    g_rbFrom = 0;
    g_rbT = 0.0f;
    for (int i = 0; i < 3; ++i) g_rbLastPart[i] = 0;
    saveSettings();
    setStatus("All toggles reset.");
}

// ---- Menu model -----------------------------------------------------------
void buildMenu() {
    g_menu.clear();

    MenuCategory player;
    player.name = "PLAYER";
    {
        MenuPage page;
        page.name = "MAIN";
        page.items.push_back(MenuItem::makeToggle("God Mode", &g_god));
        page.items.push_back(MenuItem::makeToggle("No Ragdoll", &g_noRagdoll));
        page.items.push_back(MenuItem::makeToggle("No Vehicle Ejection", &g_noEject));
        page.items.push_back(MenuItem::makeToggle("Unlimited Stamina", &g_stamina));
        page.items.push_back(MenuItem::makeToggle("Never Drown", &g_neverDrown));
        page.items.push_back(MenuItem::makeToggle("Fast Health Regen", &g_healthRegen));
        page.items.push_back(MenuItem::makeToggle("Unlimited Focus", &g_focus));
        page.items.push_back(MenuItem::makeAction("Refill Focus", actRefillFocus));
        page.items.push_back(MenuItem::makeToggle("Invisible", &g_invisible));
        page.items.push_back(MenuItem::makeToggle("Freeze Player", &g_freezePlayer));
        page.items.push_back(MenuItem::makeAction("Heal Player", actHeal));
        page.items.push_back(MenuItem::makeAction("Clean Up", actCleanUp));
        page.items.push_back(MenuItem::makeAction("Armour Vest", actArmour));
        player.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "BANK/CASH";
        page.items.push_back(MenuItem::makeChoice("Money Amount", &g_moneyIndex, kMoneyNames, kMoneyCount));
        page.items.push_back(MenuItem::makeAction("Add Money", actAddMoney));
        page.items.push_back(MenuItem::makeAction("Remove Money", actRemoveMoney));
        page.items.push_back(MenuItem::makeAction("Add to BuckMe", actAddBank));
        page.items.push_back(MenuItem::makeAction("Remove from BuckMe", actRemoveBank));
        page.items.push_back(MenuItem::makeAction("Cash Cheat +$250,000", actStoryCash));
        player.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "WANTED";
        page.items.push_back(MenuItem::makeToggle("Never Wanted", &g_neverWanted));
        page.items.push_back(MenuItem::makeToggle("Police Ignore You", &g_policeIgnore));
        page.items.push_back(MenuItem::makeToggle("Lock Wanted Level", &g_lockWanted));
        page.items.push_back(MenuItem::makeChoice("Wanted Level", &g_wantedLevel, kStarNames, kStarCount));
        page.items.push_back(MenuItem::makeAction("Clear Wanted", actClearWanted));
        page.items.push_back(MenuItem::makeToggle("Everyone Ignores You", &g_everyoneIgnore));
        page.items.push_back(MenuItem::makeToggle("No Restricted Areas", &g_noRestrictedAreas));
        player.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "MOVEMENT";
        page.items.push_back(MenuItem::makeToggle("Noclip", &g_noclip));
        page.items.push_back(MenuItem::makeToggle("First Person View", &g_firstPerson));
        page.items.push_back(MenuItem::makeToggle("Sprint Indoors", &g_sprintIndoors));
        page.items.push_back(MenuItem::makeChoice("Run Speed", &g_runSpeedIndex, kRunNames, kRunCount));
        page.items.push_back(MenuItem::makeToggle("Super Jump", &g_superJump));
        page.items.push_back(MenuItem::makeChoice("Jump Height", &g_jumpHeightIndex, kJumpNames, kJumpCount));
        page.items.push_back(MenuItem::makeToggle("Jump Forward (45 deg)", &g_jumpForward));
        page.items.push_back(MenuItem::makeToggle("Explosive Landing", &g_explosiveLanding));
        player.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "POWERS";
        page.items.push_back(MenuItem::makeToggle("Air Glide (Hold Space)", &g_airGlide));
        page.items.push_back(MenuItem::makeAction("Velocity Dash", actDash));
        page.items.push_back(MenuItem::makeAction("Sky Leap", actSkyLeap));
        page.items.push_back(MenuItem::makeToggle("Zero Gravity (Hold Space)", &g_zeroGravity));
        page.items.push_back(MenuItem::makeAction("Gravity Well", actGravityWell));
        player.pages.push_back(page);
    }
    g_menu.push_back(player);

    MenuCategory combat;
    combat.name = "WEAPON & COMBAT";
    combat.items.push_back(MenuItem::makeToggle("Infinite Ammo", &g_infiniteAmmo));
    combat.items.push_back(MenuItem::makeAction("Refill Ammo", actRefillAmmo));
    combat.items.push_back(MenuItem::makeToggle("No Recoil", &g_noRecoil));
    combat.items.push_back(MenuItem::makeToggle("No Critical Hits", &g_noCriticalHits));
    combat.items.push_back(MenuItem::makeToggle("Explosive Ammo", &g_explosiveAmmo));
    combat.items.push_back(MenuItem::makeToggle("Fire Ammo", &g_fireAmmo));
    combat.items.push_back(MenuItem::makeToggle("One-Hit Kill", &g_oneHitKill));
    combat.items.push_back(MenuItem::makeToggle("Explosive Punch", &g_explosivePunch));
    combat.items.push_back(MenuItem::makeToggle("Explosion Gun", &g_explosionGun));
    combat.items.push_back(MenuItem::makeToggle("Lightning Gun", &g_lightningGun));
    combat.items.push_back(MenuItem::makeToggle("Teleport Gun", &g_teleportGun));
    combat.items.push_back(MenuItem::makeToggle("Bulletproof", &g_bulletproof));
    combat.items.push_back(MenuItem::makeToggle("Fireproof", &g_fireproof));
    combat.items.push_back(MenuItem::makeToggle("Explosionproof", &g_explosionproof));
    combat.items.push_back(MenuItem::makeToggle("Meleeproof", &g_meleeproof));
    g_menu.push_back(combat);

    MenuCategory vehicle;
    vehicle.name = "VEHICLE";
    {
        MenuPage page;
        page.name = "MAIN";
        page.items.push_back(MenuItem::makeToggle("Vehicle God Mode", &g_vehicleGod));
        page.items.push_back(MenuItem::makeToggle("Auto Repair", &g_autoRepair));
        page.items.push_back(MenuItem::makeToggle("Always Clean", &g_alwaysClean));
        page.items.push_back(MenuItem::makeToggle("Vehicle Invisible", &g_vehicleInvisible));
        page.items.push_back(MenuItem::makeToggle("Bulletproof Tyres", &g_bulletproofTyres));
        page.items.push_back(MenuItem::makeAction("Repair Vehicle", actRepair));
        page.items.push_back(MenuItem::makeAction("Flip Upright", actFlip));
        page.items.push_back(MenuItem::makeAction("Fix Tyres", actFixTyres));
        page.items.push_back(MenuItem::makeAction("Smash All Windows", actSmashWindows));
        page.items.push_back(MenuItem::makeAction("Delete Vehicle", actDeleteVehicle));
        page.items.push_back(MenuItem::makeAction("Remove Tracker", actRemoveTracker));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "CONTROLS";
        page.items.push_back(MenuItem::makeToggle("Auto Flip Upright", &g_autoFlip));
        page.items.push_back(MenuItem::makeToggle("Lock Doors", &g_lockDoors));
        page.items.push_back(MenuItem::makeAction("Start Engine", actEngineOn));
        page.items.push_back(MenuItem::makeAction("Stop Engine", actEngineOff));
        page.items.push_back(MenuItem::makeAction("Open All Doors", actOpenDoors));
        page.items.push_back(MenuItem::makeAction("Close All Doors", actCloseDoors));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "SPAWN";
        page.items.push_back(MenuItem::makeToggle("Spawn in Vehicle", &g_spawnInside));
        page.items.push_back(MenuItem::makeToggle("Despawn Previous Spawn", &g_spawnDespawnPrev));
        page.items.push_back(MenuItem::makeToggle("Auto Unlock Spawned", &g_spawnUnlock));
        page.items.push_back(MenuItem::makeToggle("No Tracker on Spawn", &g_spawnNoTracker));
        page.items.push_back(MenuItem::makeChoice("Car Class", &g_vehicleClassIndex, kVehicleClassNames, kVehicleClassCount));
        page.items.push_back(MenuItem::makeDynamicChoice("Car", &g_vehicleIndex, vehicleOptions));
        page.items.push_back(MenuItem::makeAction("Spawn Random Car", actSpawnRandom));
        page.items.push_back(MenuItem::makeAction("Search Car by Name", actSearchCar));
        page.items.push_back(MenuItem::makeDynamicChoice("Search Result", &g_searchIndex, searchOptions));
        page.items.push_back(MenuItem::makeToggle("Favorite Current Car", &g_favoriteCurrent));
        page.items.push_back(MenuItem::makeDynamicChoice("Favorite Car", &g_favoriteIndex, favoriteOptions));
        page.items.push_back(MenuItem::makeChoice("Preset Slot", &g_presetSlot, kPresetSlotNames, kPresetCount));
        page.items.push_back(MenuItem::makeAction("Save Spawn Preset", actSavePreset));
        page.items.push_back(MenuItem::makeAction("Spawn Preset", actSpawnPreset));
        page.items.push_back(MenuItem::makeDynamicChoice("Recent Car", &g_historyIndex, historyOptions));
        page.items.push_back(MenuItem::makeAction("Spawn by Model Name", actSpawnByName));
        page.items.push_back(MenuItem::makeAction("Delete Last Spawned", actDeleteLastSpawn));
        page.items.push_back(MenuItem::makeAction("Delete All Spawned", actDeleteAllSpawns));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "HANDLING";
        page.items.push_back(MenuItem::makeChoice("Engine Power", &g_powerIndex, kPowerNames, kPowerCount));
        page.items.push_back(MenuItem::makeChoice("Top Speed", &g_topSpeedIndex, kTopNames, kTopCount));
        page.items.push_back(MenuItem::makeChoice("Brake Power", &g_brakeIndex, kBrakeNames, kBrakeCount));
        page.items.push_back(MenuItem::makeChoice("Grip", &g_gripIndex, kGripNames, kGripCount));
        page.items.push_back(MenuItem::makeChoice("Brake Force", &g_brakeForceIndex, kBrakeForceNames, kBrakeForceCount));
        page.items.push_back(MenuItem::makeChoice("Vehicle Mass", &g_massIndex, kMassNames, kMassCount));
        page.items.push_back(MenuItem::makeChoice("Speed Cap", &g_speedCapIndex, kSpeedCapNames, kSpeedCapCount));
        page.items.push_back(MenuItem::makeChoice("Steering", &g_steerIndex, kSteerNames, kSteerCount));
        page.items.push_back(MenuItem::makeAction("Boost Forward", actBoost));
        page.items.push_back(MenuItem::makeAction("Stop Vehicle", actStop));
        page.items.push_back(MenuItem::makeAction("Vehicle Jump", actVJump));
        page.items.push_back(MenuItem::makeChoice("Jump Height", &g_vjumpHeightIndex, kVJumpNames, kVJumpCount));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "MODS";
        page.items.push_back(MenuItem::makeChoice("Paint Primary", &g_paintPrimaryIndex, kPaintNames, kPaintCount));
        page.items.push_back(MenuItem::makeChoice("Paint Secondary", &g_paintSecondaryIndex, kPaintNames, kPaintCount));
        page.items.push_back(MenuItem::makeToggle("Police Siren", &g_siren));
        page.items.push_back(MenuItem::makeToggle("Siren Stops Traffic", &g_sirenTraffic));
        page.items.push_back(MenuItem::makeToggle("Unlimited Nitrous", &g_nitrous));
        page.items.push_back(MenuItem::makeToggle("Rainbow Paint", &g_rainbowPaint));
        page.items.push_back(MenuItem::makeToggle("High Beams", &g_highBeams));
        page.items.push_back(MenuItem::makeToggle("Light Show", &g_lightShow));
        page.items.push_back(MenuItem::makeToggle("Horn Boost (Hold E)", &g_hornBoost));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "FUEL & KEYS";
        page.items.push_back(MenuItem::makeAction("Refuel", actRefuel));
        page.items.push_back(MenuItem::makeToggle("Infinite Fuel", &g_infiniteFuel));
        page.items.push_back(MenuItem::makeAction("Unlock (No Key)", actUnlock));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "DRIVE";
        page.items.push_back(MenuItem::makeAction("Auto Drive to Waypoint", actAutoDrive));
        page.items.push_back(MenuItem::makeAction("Cruise Around", actCruise));
        page.items.push_back(MenuItem::makeAction("Stop Auto Drive", actStopDrive));
        page.items.push_back(MenuItem::makeToggle("Speedometer", &g_showSpeedo));
        page.items.push_back(MenuItem::makeChoice("Speed Units", &g_speedUnitIndex, kSpeedUnitNames, kSpeedUnitCount));
        page.items.push_back(MenuItem::makeChoice("Auto Drive Speed", &g_autoSpeedIndex, kAutoSpeedNames, kAutoSpeedCount));
        vehicle.pages.push_back(page);
    }
    g_menu.push_back(vehicle);

    MenuCategory move;
    move.name = "TELEPORT";
    move.items.push_back(MenuItem::makeAction("Teleport to Waypoint", actTeleport));
    move.items.push_back(MenuItem::makeAction("Move Up 3 m", actNudge));
    move.items.push_back(MenuItem::makeAction("Move Forward 6 m", actTeleportForward));
    move.items.push_back(MenuItem::makeAction("Teleport to 4000 m", actTeleportSpace));
    move.items.push_back(MenuItem::makeAction("Save Current Position", actSavePos));
    move.items.push_back(MenuItem::makeAction("Go to Saved Position", actGoSavedPos));
    move.items.push_back(MenuItem::makeAction("Teleport to Nearest Road", actTeleportRoad));
    move.items.push_back(MenuItem::makeAction("Bring Last Vehicle", actBringVehicle));
    move.items.push_back(MenuItem::makeAction("Teleport to Aim Point (40 m)", actAimTeleport));
    move.items.push_back(MenuItem::makeAction("Move Up 25 m", actUp25));
    move.items.push_back(MenuItem::makeAction("Save Position 2", actSavePos2));
    move.items.push_back(MenuItem::makeAction("Go to Position 2", actGoSavedPos2));
    g_menu.push_back(move);

    MenuCategory world;
    world.name = "WORLD";
    world.items.push_back(MenuItem::makeChoice("Weather", &g_weatherIndex, kWeatherNames, kWeatherCount));
    world.items.push_back(MenuItem::makeChoice("Time", &g_timeIndex, kTimeNames, kTimeCount));
    world.items.push_back(MenuItem::makeToggle("Freeze Time", &g_freezeTime));
    world.items.push_back(MenuItem::makeToggle("Freeze Weather", &g_freezeWeather));
    world.items.push_back(MenuItem::makeToggle("Slow Motion", &g_slowMotion));
    world.items.push_back(MenuItem::makeToggle("No Random Police", &g_noRandomPolice));
    world.items.push_back(MenuItem::makeToggle("Blackout (No City Lights)", &g_blackout));
    world.items.push_back(MenuItem::makeChoice("Gravity", &g_gravityIndex, kGravityNames, kGravityCount));
    world.items.push_back(MenuItem::makeChoice("Traffic Density", &g_trafficIndex, kDensityNames, kDensityCount));
    world.items.push_back(MenuItem::makeChoice("Pedestrians", &g_pedsIndex, kDensityNames, kDensityCount));
    world.items.push_back(MenuItem::makeChoice("Wind", &g_windIndex, kWindNames, kWindCount));
    world.items.push_back(MenuItem::makeChoice("Puddles (Wet Roads)", &g_puddleIndex, kPuddleNames, kPuddleCount));
    world.items.push_back(MenuItem::makeChoice("Ocean Waves", &g_oceanIndex, kOceanNames, kOceanCount));
    world.items.push_back(MenuItem::makeAction("Clear Area (100 m)", actClearArea));
    world.items.push_back(MenuItem::makeAction("Clear Nearby Peds", actClearPeds));
    world.items.push_back(MenuItem::makeAction("Fill Traffic & Peds", actFillPopulation));
    world.items.push_back(MenuItem::makeAction("Delete All Trains", actDeleteTrains));
    world.items.push_back(MenuItem::makeAction("Lightning Strike", actLightning));
    world.items.push_back(MenuItem::makeChoice("Screen Effect", &g_screenEffectIndex, kEffectNames, kEffectCount));
    g_menu.push_back(world);

    MenuCategory system;
    system.name = "SYSTEM";
    {
        MenuPage page;
        page.name = "MAIN";
        page.items.push_back(MenuItem::makeAction("Reset All Toggles", actResetToggles));
        page.items.push_back(MenuItem::makeAction("Move Up", actUiUp));
        page.items.push_back(MenuItem::makeAction("Move Down", actUiDown));
        page.items.push_back(MenuItem::makeAction("Move Left", actUiLeft));
        page.items.push_back(MenuItem::makeAction("Move Right", actUiRight));
        page.items.push_back(MenuItem::makeAction("Reset Position", actUiResetPos));
        page.items.push_back(MenuItem::makeChoice("Menu Size", &g_uiSizeIndex, kUiSizeNames, kUiSizeCount));
        page.items.push_back(MenuItem::makeChoice("Theme", &g_uiThemeIndex, kUiThemeNames, kUiThemeCount));
        page.items.push_back(MenuItem::makeChoice("Transparency", &g_uiTransparencyIndex, kUiTransparencyNames,
                                                  kUiTransparencyCount));
        page.items.push_back(MenuItem::makeDynamicChoice("Custom R", &g_uiCustomR, byteOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Custom G", &g_uiCustomG, byteOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Custom B", &g_uiCustomB, byteOptions));
        system.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "UPDATE";
        page.items.push_back(MenuItem::makeAction("Check for Updates", actCheckUpdate));
        page.items.push_back(MenuItem::makeActionWhen("Download & Install Update", actInstallUpdate, updateInstallReady));
        system.pages.push_back(page);
    }
    g_menu.push_back(system);

    MenuCategory credits;
    credits.name = "CREDITS";
    credits.items.push_back(MenuItem::makeAction("VISE (letilav0)", actLinkVise));
    credits.items.push_back(MenuItem::makeAction("ViceHook (0x000NULL)", actLinkViceHook));
    credits.items.push_back(MenuItem::makeAction("Larp More Better", actLinkLarp));
    credits.items.push_back(MenuItem::makeAction("Kerosene (ACDevkit)", actLinkKerosene));
    credits.items.push_back(MenuItem::makeAction("Real Car Logos (robin00795)", actLinkRealCarLogos));
    credits.items.push_back(MenuItem::makeAction("Pian45 Studio (Craze font)", actLinkCraze));
    credits.items.push_back(MenuItem::makeAction("Pandeka Foundry (Valty font)", actLinkValty));
    g_menu.push_back(credits);
}

void recoilApply(Entity ped) {
    VhAmmo ammo[8];
    int n = pedAmmo(ped, ammo, 8);
    if (n <= 0) return;
    if (n > 8) n = 8;
    if (!puapi::tuningReady()) {
        if (!g_recoilWarned) {
            g_recoilWarned = true;
            appendLog("recoil: VISE weapon tuning API not available");
        }
        return;
    }
    static const char* const kAimNames[] = {"accuracy_spread",          "batch_spread",
                                            "run_and_gun_accuracy_modifier", "accuracy_falloff_min",
                                            "recoil_accuracy_min",    "recoil_accuracy_max",
                                            "recoil_error_time",      "recoil_recovery_rate"};
    static const float kAimVals[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f};
    constexpr int kAimCount = static_cast<int>(sizeof(kAimVals) / sizeof(kAimVals[0]));
    bool changed = false;
    for (int i = 0; i < n; ++i) {
        const uint32_t w = ammo[i].weapon;
        if (!w) continue;
        bool known = false;
        for (int j = 0; j < g_recoilCount; ++j) {
            if (g_recoilWeapons[j] == w) {
                known = true;
                break;
            }
        }
        if (known) continue;
        int setCount = 0;
        for (int k = 0; k < kAimCount; ++k) {
            uint32_t fieldId = 0, scalarType = 0;
            if (!puapi::findTuningField(kAimNames[k], &fieldId, &scalarType)) continue;
            if (puapi::setTuningF32(kOwnerRecoil, w, fieldId, scalarType, kAimVals[k])) ++setCount;
        }
        if (setCount > 0) {
            if (g_recoilCount < 16) g_recoilWeapons[g_recoilCount++] = w;
            changed = true;
            char msg[128];
            std::snprintf(msg, sizeof(msg), "recoil: weapon 0x%08X aim fields set (%d/%d)", w, setCount, kAimCount);
            appendLog(msg);
        } else if (!g_recoilWarned) {
            g_recoilWarned = true;
            char msg[96];
            std::snprintf(msg, sizeof(msg), "recoil: VISE refused aim fields for weapon 0x%08X", w);
            appendLog(msg);
        }
    }
    if (changed) {
        char msg[128];
        std::snprintf(msg, sizeof(msg), "recoil: aim stats set on current weapons (%d tracked)", g_recoilCount);
        appendLog(msg);
    }
}

void recoilClear() {
    const uint32_t removed = puapi::clearTuningOwner(kOwnerRecoil);
    char msg[96];
    std::snprintf(msg, sizeof(msg), "recoil: VISE aim fields restored (%u)", removed);
    appendLog(msg);
    g_recoilCount = 0;
}

void clearEffectState() {
    if (nativeExists(N_CLEAR_TIMECYCLE_MODIFIER)) callNative<void>(N_CLEAR_TIMECYCLE_MODIFIER);
    if (nativeExists(N_SET_TIMECYCLE_MODIFIER_STRENGTH)) callNative<void>(N_SET_TIMECYCLE_MODIFIER_STRENGTH, 1.0f);
    if (g_effectNightActive) {
        if (nativeExists(N_SET_NIGHTVISION)) callNative<void>(N_SET_NIGHTVISION, FALSE);
        // Also stop any old post effect stack so the screen returns to normal.
        if (nativeExists(N_ANIMPOSTFX_STOP_ALL)) callNative<void>(N_ANIMPOSTFX_STOP_ALL);
        g_effectNightActive = false;
    }
}

void applyEffect(bool announce) {
    clearEffectState();
    g_effectApplied = false;
    const int idx = g_screenEffectIndex;
    if (idx <= 0) {
        appendLog("effect: cleared");
        if (announce) setStatus("Screen effect: Off.");
        return;
    }
    bool okAny = false;
    char path[96] = "none";
    if (idx == 1) {
        // Only the game's own night vision. The extra post effect stack from
        // 0.9.24 doubled the filter, so it is not used any more.
        if (nativeExists(N_SET_NIGHTVISION)) {
            callNative<void>(N_SET_NIGHTVISION, TRUE);
            g_effectNightActive = true;
            okAny = true;
            std::snprintf(path, sizeof(path), "SET_NIGHTVISION");
        }
    } else if (idx == 2 || idx == 3) {
        const char* modName = (idx == 2) ? "drunk" : "underwater";
        if (nativeExists(N_SET_TIMECYCLE_MODIFIER_BY_HASH) && nativeExists(N_SET_TIMECYCLE_MODIFIER_STRENGTH)) {
            callNative<void>(N_SET_TIMECYCLE_MODIFIER_BY_HASH, pu::joaatHash(modName));
            callNative<void>(N_SET_TIMECYCLE_MODIFIER_STRENGTH, 1.0f);
            okAny = true;
            std::snprintf(path, sizeof(path), "timecycle modifier %s", modName);
        }
    }
    g_effectApplied = okAny;
    g_effectCheckIndex = idx;
    g_effectCheckAt = GetTickCount64() + 900;
    char msg[160];
    std::snprintf(msg, sizeof(msg), "effect: %s via %s %s", kEffectNames[idx], path, okAny ? "ok" : "failed");
    appendLog(msg);
    if (announce) {
        if (okAny) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "Screen effect: %s.", kEffectNames[idx]);
            setStatus(buf);
        } else {
            setStatus("Screen effect is not available on this game build.");
        }
    }
}

void sirenTrafficRelease() {
    if (game::exists(g_trafficVeh)) vehicleSirenTraffic(g_trafficVeh, FALSE);
    g_trafficVeh = {};
}

void onToggleChanged(const MenuItem& it, bool on) {
    Entity ped = game::playerPed();
    const bool hasPed = game::exists(ped);
    if (it.toggle == &g_god) {
        if (hasPed) game::setEntityInvincible(ped, on);
        setStatus(on ? "God Mode on." : "God Mode off.");
    } else if (it.toggle == &g_neverWanted) {
        if (hasPed) game::setNeverWanted(ped, on);
        setStatus(on ? "Never Wanted on." : "Never Wanted off.");
    } else if (it.toggle == &g_infiniteAmmo) {
        if (hasPed) game::setInfiniteAmmo(ped, on);
        setStatus(on ? "Infinite Ammo on." : "Infinite Ammo off.");
    } else if (it.toggle == &g_noRecoil) {
        if (on) {
            g_recoilWarned = false;
            if (!puapi::tuningReady()) {
                g_noRecoil = false;
                appendLog("recoil: on failed: VISE weapon tuning API not available");
                setStatus("No Recoil needs VISE 1.2.1 or later.");
            } else {
                if (hasPed) recoilApply(ped);
                appendLog("recoil: on");
                setStatus("No Recoil on. The weapon in your hands gets less spread and recoil.");
            }
        } else {
            recoilClear();
            appendLog("recoil: off");
            setStatus("No Recoil off.");
        }
    } else if (it.toggle == &g_firstPerson) {
        if (on) {
            const BOOL ok = cameraViewModeSet(2);
            if (!ok) {
                g_firstPerson = false;
                g_firstPersonApplied = false;
                appendLog("first_person: cameraViewModeSet(2) refused");
                setStatus("First Person View is not available on this game build.");
            } else {
                g_firstPersonApplied = true;
                appendLog("first_person: on");
                setStatus("First Person View on.");
            }
        } else {
            cameraViewModeSet(-1);
            g_firstPersonApplied = false;
            appendLog("first_person: off");
            setStatus("First Person View off.");
        }
    } else if (it.toggle == &g_noRagdoll) {
        if (hasPed) game::setNoRagdoll(ped, on);
        setStatus(on ? "No Ragdoll on." : "No Ragdoll off.");
    } else if (it.toggle == &g_stamina) {
        if (hasPed && on) game::restoreStamina(ped);
        setStatus(on ? "Unlimited Stamina on." : "Unlimited Stamina off.");
    } else if (it.toggle == &g_invisible) {
        if (hasPed) game::setEntityVisible(ped, !on);
        setStatus(on ? "Invisible on." : "Invisible off.");
    } else if (it.toggle == &g_policeIgnore) {
        if (hasPed) game::setPoliceIgnore(ped, on);
        setStatus(on ? "Police Ignore You on." : "Police Ignore You off.");
    } else if (it.toggle == &g_lockWanted) {
        if (on) game::setWantedLevel(ped, g_wantedLevel);
        setStatus(on ? "Wanted level locked." : "Wanted level unlocked.");
    } else if (it.toggle == &g_healthRegen) {
        setStatus(on ? "Fast Health Regen on." : "Fast Health Regen off.");
    } else if (it.toggle == &g_noEject) {
        if (hasPed) game::setCanBeKnockedOff(ped, on);
        setStatus(on ? "No Vehicle Ejection on." : "No Vehicle Ejection off.");
    } else if (it.toggle == &g_freezePlayer) {
        if (hasPed) game::setFreezePosition(ped, on);
        setStatus(on ? "Player frozen." : "Player unfrozen.");
    } else if (it.toggle == &g_everyoneIgnore) {
        if (hasPed) game::setEveryoneIgnore(ped, on);
        setStatus(on ? "Everyone Ignores You on." : "Everyone Ignores You off.");
    } else if (it.toggle == &g_noclip) {
        if (on) noclipStart();
        else noclipStop();
        setStatus(on ? "Noclip on. WASD move, Space/Ctrl up/down, Shift fast." : "Noclip off.");
    } else if (it.toggle == &g_superJump) {
        if (!on) game::resetSuperJump();
        setStatus(on ? "Super Jump on." : "Super Jump off.");
    } else if (it.toggle == &g_vehicleGod) {
        Entity veh = game::playerVehicle();
        if (on) {
            if (game::exists(veh)) {
                game::setVehicleProtected(veh, true);
                g_guardedVeh = veh;
            }
        } else {
            if (game::exists(veh)) game::setVehicleProtected(veh, false);
            if (g_guardedVeh.valid() && game::exists(g_guardedVeh)) game::setVehicleProtected(g_guardedVeh, false);
            g_guardedVeh = {};
        }
        setStatus(on ? "Vehicle God Mode on." : "Vehicle God Mode off.");
    } else if (it.toggle == &g_spawnInside) {
        setStatus(on ? "Spawn inside vehicle on." : "Spawn inside vehicle off.");
    } else if (it.toggle == &g_spawnDespawnPrev) {
        setStatus(on ? "Despawn previous spawn on." : "Despawn previous spawn off.");
    } else if (it.toggle == &g_spawnUnlock) {
        setStatus(on ? "Auto unlock spawned on." : "Auto unlock spawned off.");
    } else if (it.toggle == &g_spawnNoTracker) {
        setStatus(on ? "No tracker on spawn on." : "No tracker on spawn off.");
    } else if (it.toggle == &g_autoRepair) {
        setStatus(on ? "Auto Repair on." : "Auto Repair off.");
    } else if (it.toggle == &g_alwaysClean) {
        setStatus(on ? "Always Clean on." : "Always Clean off.");
    } else if (it.toggle == &g_nitrous) {
        setStatus(on ? "Unlimited Nitrous on." : "Unlimited Nitrous off.");
    } else if (it.toggle == &g_sirenTraffic) {
        if (on) {
            appendLog("traffic_stops: on");
            setStatus("Siren Stops Traffic on. Cars ahead will give way and stop.");
        } else {
            sirenTrafficRelease();
            appendLog("traffic_stops: off");
            setStatus("Siren Stops Traffic off.");
        }
    } else if (it.toggle == &g_rainbowPaint) {
        if (on) {
            g_rbT = 0.0f;
            g_rbFrom = 0;
            g_rbLastRgb = 0;
            g_rbVeh = {};
            for (int i = 0; i < 3; ++i) g_rbLastPart[i] = 0;
        }
        appendLog(on ? "rainbow: on" : "rainbow: off");
        setStatus(on ? "Rainbow Paint on." : "Rainbow Paint off.");
    } else if (it.toggle == &g_neverDrown) {
        if (hasPed) game::setPedConfigFlag(ped, 211, !on);
        setStatus(on ? "Never Drown on." : "Never Drown off.");
    } else if (it.toggle == &g_noCriticalHits) {
        if (hasPed) game::setPedConfigFlag(ped, 209, on);
        setStatus(on ? "No Critical Hits on." : "No Critical Hits off.");
    } else if (it.toggle == &g_bulletproof) {
        setStatus(on ? "Bulletproof on." : "Bulletproof off.");
    } else if (it.toggle == &g_fireproof) {
        setStatus(on ? "Fireproof on." : "Fireproof off.");
    } else if (it.toggle == &g_explosionproof) {
        setStatus(on ? "Explosionproof on." : "Explosionproof off.");
    } else if (it.toggle == &g_meleeproof) {
        setStatus(on ? "Meleeproof on." : "Meleeproof off.");
    } else if (it.toggle == &g_lockDoors) {
        setStatus(on ? "Doors locked." : "Doors unlocked.");
    } else if (it.toggle == &g_autoFlip) {
        setStatus(on ? "Auto Flip Upright on." : "Auto Flip Upright off.");
    } else if (it.toggle == &g_sprintIndoors) {
        if (!on && g_sprintCapHeld) {
            if (hasPed) game::clearPedMaxMoveBlendRatio(ped);
            g_sprintCapHeld = false;
        }
        setStatus(on ? "Sprint Indoors on." : "Sprint Indoors off.");
    } else if (it.toggle == &g_noRestrictedAreas) {
        setStatus(on ? "No Restricted Areas on." : "No Restricted Areas off.");
    } else if (it.toggle == &g_bulletproofTyres) {
        Entity v = game::playerVehicle();
        if (game::exists(v)) game::setVehicleTyresCanBurst(v, !on);
        setStatus(on ? "Bulletproof Tyres on." : "Bulletproof Tyres off.");
    } else if (it.toggle == &g_blackout) {
        game::disableFarArtificialLights(on);
        game::setBlackoutTimecycle(on);
        setStatus(on ? "Blackout on. City lights are off." : "Blackout off. City lights are on.");
    } else if (it.toggle == &g_siren) {
        Entity veh = game::playerVehicle();
        if (on) {
            g_sirenVeh = veh;
            if (game::exists(veh)) game::setSiren(veh, true);
            setStatus("Police Siren on.");
        } else {
            if (game::exists(veh)) game::setSiren(veh, false);
            if (game::exists(g_sirenVeh)) game::setSiren(g_sirenVeh, false);
            g_sirenVeh = {};
            setStatus("Police Siren off.");
        }
    } else if (it.toggle == &g_infiniteFuel) {
        if (!on && g_fuelVeh.valid() && game::exists(g_fuelVeh)) game::setFuelMinimum(g_fuelVeh, 0.0f);
        if (!on) g_fuelVeh = {};
        setStatus(on ? "Infinite Fuel on." : "Infinite Fuel off.");
    } else if (it.toggle == &g_showSpeedo) {
        setStatus(on ? "Speedometer on." : "Speedometer off.");
    } else if (it.toggle == &g_focus) {
        if (on) game::refillFocus();
        setStatus(on ? "Unlimited Focus on." : "Unlimited Focus off.");
    } else if (it.toggle == &g_jumpForward) {
        setStatus(on ? "Jump Forward on." : "Jump Forward off.");
    } else if (it.toggle == &g_explosiveLanding) {
        setStatus(on ? "Explosive Landing on." : "Explosive Landing off.");
    } else if (it.toggle == &g_freezeTime) {
        game::setClockPaused(on);
        setStatus(on ? "Time frozen." : "Time running.");
    } else if (it.toggle == &g_slowMotion) {
        game::setTimeScale(on ? 0.3f : 1.0f);
        setStatus(on ? "Slow motion on." : "Slow motion off.");
    } else if (it.toggle == &g_noRandomPolice) {
        game::setRandomPolice(on);
        setStatus(on ? "No random police on." : "No random police off.");
    } else if (it.toggle == &g_explosiveAmmo) {
        game::setExplosiveAmmo(on);
        appendLog(on ? "ammo: explosive on" : "ammo: explosive off");
        setStatus(on ? "Explosive Ammo on." : "Explosive Ammo off.");
    } else if (it.toggle == &g_fireAmmo) {
        game::setFireAmmo(on);
        appendLog(on ? "ammo: fire on" : "ammo: fire off");
        setStatus(on ? "Fire Ammo on." : "Fire Ammo off.");
    } else if (it.toggle == &g_oneHitKill) {
        Entity p = game::playerPed();
        if (game::exists(p)) game::setOutgoingDamage(p, on ? 100.0f : 1.0f);
        setStatus(on ? "One-Hit Kill on." : "One-Hit Kill off.");
    } else if (it.toggle == &g_highBeams) {
        if (!on) game::highBeamTick(game::playerVehicle(), false);
        setStatus(on ? "High Beams on." : "High Beams off.");
    } else if (it.toggle == &g_lightShow) {
        if (!on) game::lightShowTick(game::playerVehicle(), false, 0.0f);
        setStatus(on ? "Light Show on." : "Light Show off.");
    } else if (it.toggle == &g_hornBoost) {
        setStatus(on ? "Horn Boost on. Hold E (horn) to boost." : "Horn Boost off.");
    } else if (it.toggle == &g_explosivePunch) {
        if (!on) game::explosivePunchTick(game::playerPed(), false, 0.0f);
        setStatus(on ? "Explosive Punch on. Hit to blast." : "Explosive Punch off.");
    } else if (it.toggle == &g_airGlide) {
        appendLog(on ? "power: air glide on" : "power: air glide off");
        setStatus(on ? "Air Glide on. Hold Space while falling." : "Air Glide off.");
    } else if (it.toggle == &g_vehicleInvisible) {
        game::vehicleInvisibleTick(game::playerVehicle(), on);
        setStatus(on ? "Vehicle Invisible on." : "Vehicle Invisible off.");
    } else if (it.toggle == &g_explosionGun) {
        if (on) {
            g_lightningGun = false;
            g_teleportGun = false;
            setStatus("Explosion Gun on. Shots blast at the aim point (35 m).");
        } else {
            setStatus("Explosion Gun off.");
        }
    } else if (it.toggle == &g_lightningGun) {
        if (on) {
            g_explosionGun = false;
            g_teleportGun = false;
            setStatus("Lightning Gun on. Shots call lightning at the aim point (35 m).");
        } else {
            setStatus("Lightning Gun off.");
        }
    } else if (it.toggle == &g_teleportGun) {
        if (on) {
            g_explosionGun = false;
            g_lightningGun = false;
            setStatus("Teleport Gun on. Shots move you to the aim point (35 m).");
        } else {
            setStatus("Teleport Gun off.");
        }
    } else if (it.toggle == &g_zeroGravity) {
        if (!on) game::zeroGravityTick(game::playerPed(), false, 0.0f);
        appendLog(on ? "power: zero gravity on" : "power: zero gravity off");
        setStatus(on ? "Zero Gravity on. Hold Space on foot to float up." : "Zero Gravity off.");
    } else if (it.toggle == &g_freezeWeather) {
        game::setWeatherFrozen(on);
        setStatus(on ? "Weather frozen." : "Weather can change again.");
    } else if (it.toggle == &g_favoriteCurrent) {
        const VehClass& c = currentVehicleClass();
        if (g_vehicleIndex < 0 || g_vehicleIndex >= c.count) {
            g_favoriteCurrent = false;
            setStatus("Select a car first.");
            return;
        }
        const char* model = c.models[g_vehicleIndex];
        const char* disp = carDisplayName(g_vehicleClassIndex, g_vehicleIndex);
        if (on) {
            bool exists = false;
            for (const CarRef& f : g_favorites)
                if (f.cls == g_vehicleClassIndex && f.model == model) exists = true;
            if (!exists && static_cast<int>(g_favorites.size()) >= kFavoriteMax) {
                g_favoriteCurrent = false;
                setStatus("Favorites list is full (20).");
                return;
            }
            if (!exists) {
                CarRef r;
                r.cls = g_vehicleClassIndex;
                r.model = model;
                g_favorites.push_back(r);
            }
            char buf[128];
            std::snprintf(buf, sizeof(buf), "Added to favorites: %s.", disp);
            setStatus(buf);
        } else {
            for (size_t i = 0; i < g_favorites.size();) {
                if (g_favorites[i].cls == g_vehicleClassIndex && g_favorites[i].model == model)
                    g_favorites.erase(g_favorites.begin() + static_cast<std::ptrdiff_t>(i));
                else
                    ++i;
            }
            char buf[128];
            std::snprintf(buf, sizeof(buf), "Removed from favorites: %s.", disp);
            setStatus(buf);
        }
        rebuildSpawnLists();
    }
}

void onChoiceChanged(const MenuItem& it) {
    if (it.choice == &g_weatherIndex) {
        const char* name = kWeatherNames[g_weatherIndex];
        game::setWeather(name);
        if (g_freezeWeather) game::setWeatherFrozen(true);
        char buf[96];
        std::snprintf(buf, sizeof(buf), "Weather: %s.", name);
        setStatus(buf);
    } else if (it.choice == &g_windIndex) {
        game::setWindSpeed(kWindVals[g_windIndex]);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Wind: %s.", kWindNames[g_windIndex]);
        setStatus(buf);
    } else if (it.choice == &g_puddleIndex) {
        game::setPuddleOverride(kPuddleVals[g_puddleIndex]);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Puddles: %s.", kPuddleNames[g_puddleIndex]);
        setStatus(buf);
    } else if (it.choice == &g_oceanIndex) {
        game::setOceanBeaufort(kOceanVals[g_oceanIndex], true);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Ocean waves: %s.", kOceanNames[g_oceanIndex]);
        setStatus(buf);
    } else if (it.choice == &g_timeIndex) {
        game::setClock(kTimeHours[g_timeIndex], 0);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Time: %s.", kTimeNames[g_timeIndex]);
        setStatus(buf);
    } else if (it.choice == &g_vehicleClassIndex) {
        g_vehicleIndex = 0;
        syncCurrentFavorite();
        const VehClass& c = currentVehicleClass();
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Car class: %s (%d).", c.name, c.count);
        setStatus(buf);
    } else if (it.choice == &g_vehicleIndex) {
        const VehClass& c = currentVehicleClass();
        if (g_vehicleIndex < 0 || g_vehicleIndex >= c.count) g_vehicleIndex = 0;
        syncCurrentFavorite();
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Selected vehicle: %s.", carDisplayName(g_vehicleClassIndex, g_vehicleIndex));
        setStatus(buf);
    } else if (it.choice == &g_historyIndex) {
        if (!g_history.empty()) {
            const CarRef& r = g_history[g_historyIndex % static_cast<int>(g_history.size())];
            char buf[128];
            std::snprintf(buf, sizeof(buf), "Recent: %s.", carDisplayName(r.cls, findCarIndex(r.cls, r.model.c_str())));
            setStatus(buf);
        }
    } else if (it.choice == &g_favoriteIndex) {
        if (!g_favorites.empty()) {
            const CarRef& r = g_favorites[g_favoriteIndex % static_cast<int>(g_favorites.size())];
            char buf[128];
            std::snprintf(buf, sizeof(buf), "Favorite: %s.",
                          carDisplayName(r.cls, findCarIndex(r.cls, r.model.c_str())));
            setStatus(buf);
        }
    } else if (it.choice == &g_searchIndex) {
        if (!g_searchResults.empty()) {
            const CarRef& r = g_searchResults[g_searchIndex % static_cast<int>(g_searchResults.size())];
            char buf[128];
            std::snprintf(buf, sizeof(buf), "Search match: %s.",
                          carDisplayName(r.cls, findCarIndex(r.cls, r.model.c_str())));
            setStatus(buf);
        }
    } else if (it.choice == &g_presetSlot) {
        if (g_presetSlot < 0 || g_presetSlot >= kPresetCount) g_presetSlot = 0;
        char buf[96];
        std::snprintf(buf, sizeof(buf), "Preset slot: %s.", kPresetSlotNames[g_presetSlot]);
        setStatus(buf);
    } else if (it.choice == &g_wantedLevel) {
        Entity ped = game::playerPed();
        game::setWantedLevel(ped, g_wantedLevel);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Wanted level: %d.", g_wantedLevel);
        setStatus(buf);
    } else if (it.choice == &g_paintPrimaryIndex) {
        if (g_paintPrimaryIndex <= 0) setStatus("Paint Primary: Stock (no change).");
        else {
            const uint32_t rgb = kPaintRgb[g_paintPrimaryIndex];
            bool ok = game::paintVehicle(1, rgb);
            ok = game::paintVehicle(2, rgb) || ok;
            ok = game::paintVehicle(3, rgb) || ok;
            setStatus(ok ? "Primary paint changed." : "No vehicle.");
        }
    } else if (it.choice == &g_paintSecondaryIndex) {
        if (g_paintSecondaryIndex <= 0) setStatus("Paint Secondary: Stock (no change).");
        else {
            const uint32_t rgb = kPaintRgb[g_paintSecondaryIndex];
            bool ok = game::paintVehicle(2, rgb);
            ok = game::paintVehicle(3, rgb) || ok;
            setStatus(ok ? "Secondary paint changed." : "No vehicle.");
        }
    } else if (it.choice == &g_gravityIndex) {
        const bool ok = game::setGravityLevel(g_gravityIndex);
        char buf[96];
        if (ok) std::snprintf(buf, sizeof(buf), "Gravity: %s.", kGravityNames[g_gravityIndex]);
        else std::snprintf(buf, sizeof(buf), "Gravity native not found on this game build.");
        setStatus(buf);
    } else if (it.choice == &g_trafficIndex || it.choice == &g_pedsIndex) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "%s: %s.", it.name,
                      kDensityNames[it.choice == &g_trafficIndex ? g_trafficIndex : g_pedsIndex]);
        setStatus(buf);
    } else if (it.choice == &g_speedUnitIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Speed units: %s.", kSpeedUnitNames[g_speedUnitIndex]);
        setStatus(buf);
    } else if (it.choice == &g_autoSpeedIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Auto Drive speed: %s.", kAutoSpeedNames[g_autoSpeedIndex]);
        setStatus(buf);
    } else if (it.choice == &g_moneyIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Money amount: %s.", kMoneyNames[g_moneyIndex]);
        setStatus(buf);
    } else if (it.choice == &g_uiSizeIndex) {
        char buf[128];
        const int oc = it.optionCountNow();
        std::snprintf(buf, sizeof(buf), "%s: %s", it.name, (oc > 0 && it.choice) ? it.optionAt(*it.choice % oc) : "");
        setStatus(buf);
    } else if (it.choice == &g_uiThemeIndex) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "Theme: %s.", kUiThemeNames[g_uiThemeIndex]);
        setStatus(buf);
    } else if (it.choice == &g_uiTransparencyIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Menu transparency: %s.", kUiTransparencyNames[g_uiTransparencyIndex]);
        setStatus(buf);
    } else if (it.choice == &g_uiCustomR || it.choice == &g_uiCustomG || it.choice == &g_uiCustomB) {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "Custom color: R %d, G %d, B %d.", g_uiCustomR, g_uiCustomG, g_uiCustomB);
        setStatus(buf);
    } else if (it.choice == &g_screenEffectIndex) {
        applyEffect(true);
    }
}

// ---- Input ----------------------------------------------------------------
// Pad bits (XINPUT_GAMEPAD_*).
constexpr uint16_t PAD_DPAD_UP = 0x0001;
constexpr uint16_t PAD_DPAD_DOWN = 0x0002;
constexpr uint16_t PAD_DPAD_LEFT = 0x0004;
constexpr uint16_t PAD_DPAD_RIGHT = 0x0008;
constexpr uint16_t PAD_LB = 0x0100;
constexpr uint16_t PAD_RB = 0x0200;
constexpr uint16_t PAD_A = 0x1000;
constexpr uint16_t PAD_B = 0x2000;
constexpr short kStickDead = 16000;

struct PadNav {
    bool up = false, down = false, left = false, right = false;
    bool a = false, b = false, combo = false;
    ULONGLONG nextUp = 0, nextDown = 0, nextLeft = 0, nextRight = 0;
};
PadNav g_pad;

void padDir(bool cur, bool& prev, ULONGLONG& next, uint32_t vk, ULONGLONG now) {
    if (cur) {
        if (!prev) {
            pushKey(vk);
            next = now + 380;
        } else if (now >= next) {
            pushKey(vk);
            next = now + 120;
        }
    }
    prev = cur;
}

void pollPad() {
    VhPad pad{};
    bool hidPad = false;
    bool ok = getPadState(&pad) != 0;
    if (!ok) {
        hidPad = padhid::read(&pad);  // PlayStation pads read directly with HID
        ok = hidPad;
    }
    g_padSeen = ok;
    if (!g_padSeen) {
        g_pad = PadNav{};
        return;
    }
    const uint16_t b = pad.buttons;
    const int kind = hidPad ? 2 : (getPadKind() == VH_PAD_PLAYSTATION ? 2 : 1);
    if (b != 0 || std::abs(static_cast<int>(pad.thumbLX)) > kStickDead ||
        std::abs(static_cast<int>(pad.thumbLY)) > kStickDead)
        g_inputKind = kind;
    const ULONGLONG now = GetTickCount64();
    const bool combo = (b & PAD_LB) && (b & PAD_RB);
    if (combo && !g_pad.combo) pushKey(VK_F2);  // LB + RB opens or closes the F2 menu
    g_pad.combo = combo;

    if (!g_state.open) {
        g_pad.up = g_pad.down = g_pad.left = g_pad.right = false;
        g_pad.a = g_pad.b = false;
        return;
    }

    const bool up = (b & PAD_DPAD_UP) || pad.thumbLY > kStickDead;
    const bool down = (b & PAD_DPAD_DOWN) || pad.thumbLY < -kStickDead;
    const bool left = (b & PAD_DPAD_LEFT) || pad.thumbLX < -kStickDead;
    const bool right = (b & PAD_DPAD_RIGHT) || pad.thumbLX > kStickDead;
    padDir(up, g_pad.up, g_pad.nextUp, VK_UP, now);
    padDir(down, g_pad.down, g_pad.nextDown, VK_DOWN, now);
    padDir(left, g_pad.left, g_pad.nextLeft, VK_LEFT, now);
    padDir(right, g_pad.right, g_pad.nextRight, VK_RIGHT, now);

    const bool a = (b & PAD_A) != 0;
    const bool bp = (b & PAD_B) != 0;
    if (a && !g_pad.a) pushKey(VK_RETURN);
    if (bp && !g_pad.b) pushKey(VK_BACK);
    g_pad.a = a;
    g_pad.b = bp;
}

void useItem(MenuItem& it, int adjust) {
    if (!it.enabled()) {
        if (adjust == 0 && it.action == actInstallUpdate) setStatus("Check for updates first.");
        return;
    }
    if (it.kind == MenuItem::Kind::Toggle) {
        if (adjust != 0 || !it.toggle) return;
        *it.toggle = !*it.toggle;
        onToggleChanged(it, *it.toggle);
        saveSettings();
    } else if (it.kind == MenuItem::Kind::Choice) {
        if (!it.choice) return;
        const int oc = it.optionCountNow();
        if (oc <= 0) return;
        if (adjust == 0 && it.choice == &g_vehicleIndex) {
            actSpawn();  // Enter / A on Car spawns the shown car
            return;
        }
        if (adjust == 0 && it.choice == &g_historyIndex) {
            actSpawnHistory();
            return;
        }
        if (adjust == 0 && it.choice == &g_favoriteIndex) {
            actSpawnFavorite();
            return;
        }
        if (adjust == 0 && it.choice == &g_searchIndex) {
            actSpawnSearch();
            return;
        }
        *it.choice = (*it.choice + (adjust < 0 ? oc - 1 : 1)) % oc;
        onChoiceChanged(it);
        saveSettings();
    } else if (adjust == 0 && it.action) {
        it.action();
    }
}

void processKeys() {
    uint32_t vk = 0;
    while (popKey(vk)) {
        if (vk == VK_F2) {
            g_state.open = !g_state.open;
            g_textMode = false;
            if (g_state.open) {
                g_state.page = 0;
                setStatus("Project Unknown ready.");
            }
            continue;
        }
        if (!g_state.open) continue;
        if (g_textMode) {
            if (vk == VK_ESCAPE) {
                g_textMode = false;
                setStatus("Name entry cancelled.");
                continue;
            }
            if (vk == VK_BACK) {
                if (g_textLen > 0) g_textBuf[--g_textLen] = '\0';
                else {
                    g_textMode = false;
                    setStatus("Name entry cancelled.");
                }
                continue;
            }
            if (vk == VK_RETURN) {
                if (g_textLen > 0) {
                    g_textMode = false;
                    char typed[64];
                    std::snprintf(typed, sizeof(typed), "%s", g_textBuf);
                    if (g_textKind == 2)
                        applyCarSearch(typed);
                    else
                        spawnModelNow(typed, typed);
                }
                continue;
            }
            char c = 0;
            if (vk >= 'A' && vk <= 'Z') c = static_cast<char>(vk - 'A' + 'a');
            else if (vk >= '0' && vk <= '9') c = static_cast<char>(vk);
            else if (vk == '_') c = '_';
            else if (vk == VK_SPACE && g_textKind == 2) c = ' ';
            if (c && g_textLen < 47) {
                g_textBuf[g_textLen++] = c;
                g_textBuf[g_textLen] = '\0';
            }
            continue;
        }
        auto closeActiveUi = [&]() { g_state.open = false; };
        auto backPage = [&]() {
            if (g_state.page == 2) {
                const int c = g_state.cat;
                g_state.page = (c >= 0 && c < static_cast<int>(g_menu.size()) && !g_menu[c].pages.empty()) ? 1 : 0;
            } else if (g_state.page == 1) {
                g_state.page = 0;
            } else {
                closeActiveUi();
            }
        };
        if (vk == VK_ESCAPE) {
            closeActiveUi();
            continue;
        }
        if (vk == VK_BACK) {
            backPage();
            continue;
        }
        const int n = static_cast<int>(g_menu.size());
        const bool goDown = (vk == VK_DOWN || vk == 'S');
        const bool goUp = (vk == VK_UP || vk == 'W');
        if (g_state.page == 0) {
            if (n <= 0) continue;
            if (goUp || goDown) {
                g_state.cat = (g_state.cat + (goDown ? 1 : n - 1)) % n;
                continue;
            }
            if (vk == VK_RETURN || vk == VK_RIGHT || vk == 'D') {
                if (g_state.cat < 0 || g_state.cat >= n) g_state.cat = 0;
                const MenuCategory& cat = g_menu[g_state.cat];
                if (!cat.pages.empty()) {
                    g_state.page = 1;
                    int& sub = g_state.subSel[g_state.cat];
                    if (sub < 0 || sub >= static_cast<int>(cat.pages.size())) sub = 0;
                } else {
                    g_state.page = 2;
                    const int count = static_cast<int>(cat.items.size());
                    if (count > 0 && g_state.item[g_state.cat] >= count) g_state.item[g_state.cat] = count - 1;
                }
            }
            continue;
        }
        if (g_state.cat < 0 || g_state.cat >= n) {
            g_state.page = 0;
            continue;
        }
        MenuCategory& cat = g_menu[g_state.cat];
        if (g_state.page == 1) {
            if (cat.pages.empty()) {
                g_state.page = 2;
                continue;
            }
            const int pc = static_cast<int>(cat.pages.size());
            int& sub = g_state.subSel[g_state.cat];
            if (sub < 0 || sub >= pc) sub = 0;
            if (goUp || goDown) {
                sub = (sub + (goDown ? 1 : pc - 1)) % pc;
                continue;
            }
            if (vk == VK_LEFT || vk == 'A') {
                g_state.page = 0;
                continue;
            }
            if (vk == VK_RETURN || vk == VK_RIGHT || vk == 'D') {
                g_state.page = 2;
                const int count = static_cast<int>(cat.pages[sub].items.size());
                if (count > 0 && g_state.subItem[g_state.cat][sub] >= count)
                    g_state.subItem[g_state.cat][sub] = count - 1;
            }
            continue;
        }
        // Items page.
        std::vector<MenuItem>* items = nullptr;
        int* sel = nullptr;
        if (!cat.pages.empty()) {
            int& sub = g_state.subSel[g_state.cat];
            if (sub < 0 || sub >= static_cast<int>(cat.pages.size())) sub = 0;
            items = &cat.pages[sub].items;
            sel = &g_state.subItem[g_state.cat][sub];
        } else {
            items = &cat.items;
            sel = &g_state.item[g_state.cat];
        }
        const int count = static_cast<int>(items->size());
        if (count <= 0) continue;
        if (*sel < 0 || *sel >= count) *sel = 0;
        if (goUp || goDown) {
            *sel = (*sel + (goDown ? 1 : count - 1)) % count;
            continue;
        }
        const bool goRight = (vk == VK_RIGHT || vk == 'D');
        const bool goLeft = (vk == VK_LEFT || vk == 'A');
        if (goLeft || goRight) {
            useItem((*items)[*sel], goRight ? 1 : -1);
            continue;
        }
        if (vk == VK_RETURN) useItem((*items)[*sel], 0);
    }
}

// ---- Per-frame game state -------------------------------------------------
void tickApply() {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        g_lastPed = {};
        return;
    }
    if (g_god) game::setEntityInvincible(ped, true);
    if (g_neverWanted) game::holdNeverWanted(ped);
    if (g_infiniteAmmo && ped != g_lastPed) game::setInfiniteAmmo(ped, true);
    if (g_noRagdoll) game::setNoRagdoll(ped, true);
    if (g_neverDrown) game::setPedConfigFlag(ped, 211, false);
    if (g_noCriticalHits) game::setPedConfigFlag(ped, 209, true);
    {
        const uint32_t proofMask = (g_bulletproof ? 0x01u : 0u) | (g_fireproof ? 0x02u : 0u) |
                                   (g_explosionproof ? 0x04u : 0u) | (g_meleeproof ? 0x10u : 0u);
        static Entity s_proofPed{};
        static uint32_t s_proofMask = 0;
        if (proofMask != 0) {
            if (s_proofPed.valid() && s_proofPed != ped && game::exists(s_proofPed))
                game::setEntityProofs(s_proofPed, 0);
            if (proofMask != s_proofMask || s_proofPed != ped) {
                game::setEntityProofs(ped, proofMask);
                s_proofPed = ped;
                s_proofMask = proofMask;
            }
        } else if (s_proofMask != 0) {
            if (game::exists(s_proofPed)) game::setEntityProofs(s_proofPed, 0);
            s_proofPed = {};
            s_proofMask = 0;
        }
    }
    if (g_stamina) game::restoreStamina(ped);
    if (g_invisible) game::setEntityVisible(ped, false);
    if (g_policeIgnore) game::setPoliceIgnore(ped, true);
    if (g_noEject) game::setCanBeKnockedOff(ped, true);
    if (g_freezePlayer) game::setFreezePosition(ped, true);
    static ULONGLONG prevFrame = 0;
    const ULONGLONG frameNow = GetTickCount64();
    float dt = prevFrame ? static_cast<float>(frameNow - prevFrame) / 1000.0f : 0.0f;
    prevFrame = frameNow;
    if (dt > 0.1f) dt = 0.1f;
    if (g_everyoneIgnore) {
        game::setEveryoneIgnore(ped, true);
        game::blockReactions();
    }
    noclipTick(dt);
    if (!g_noclip) {
        if (g_runSpeedIndex > 0) game::runSpeedTick(ped, kRunVals[g_runSpeedIndex], dt);
        if (g_superJump) game::superJumpTick(ped, kJumpVals[g_jumpHeightIndex], g_jumpForward, g_explosiveLanding);
    }
    Entity tuneVeh = game::playerVehicle();
    g_speedMps = game::vehicleSpeed(tuneVeh);
    if (g_sprintIndoors || g_sprintCapHeld) {
        const bool walking = !game::exists(tuneVeh) && !g_noclip;
        if (g_sprintIndoors && walking && game::inInterior(ped)) {
            game::setPedMaxMoveBlendRatio(ped, 3.0f);
            g_sprintCapHeld = true;
        } else if (g_sprintCapHeld) {
            game::clearPedMaxMoveBlendRatio(ped);
            g_sprintCapHeld = false;
        }
    }
    if (g_bulletproofTyres && game::exists(tuneVeh)) game::setVehicleTyresCanBurst(tuneVeh, false);
    if (g_blackout) {
        game::disableFarArtificialLights(true);  // hold it every frame; the game fades it back
        game::setBlackoutTimecycle(true);        // holds light timecycle values at zero (once)
    }
    game::autoFlipTick(tuneVeh, g_autoFlip);
    game::highBeamTick(tuneVeh, g_highBeams && !g_lightShow);
    game::lightShowTick(tuneVeh, g_lightShow, dt);
    game::hornBoostTick(tuneVeh, g_hornBoost, dt);
    if (!g_state.open && g_explosivePunch) game::explosivePunchTick(ped, true, dt);
    if (!g_state.open) game::airGlideTick(ped, g_airGlide, dt);
    game::vehicleInvisibleTick(tuneVeh, g_vehicleInvisible);
    if (!g_state.open) game::gunModesTick(ped, g_explosionGun, g_lightningGun, g_teleportGun);
    game::zeroGravityTick(ped, g_zeroGravity, dt);
    {
        static Entity s_lockVeh{};
        if (g_lockDoors) {
            if (game::exists(tuneVeh) && tuneVeh != s_lockVeh) {
                if (game::exists(s_lockVeh)) game::setVehicleDoorsLocked(s_lockVeh, 1);
                game::setVehicleDoorsLocked(tuneVeh, 2);
                s_lockVeh = tuneVeh;
            }
        } else if (s_lockVeh.valid()) {
            if (game::exists(s_lockVeh)) game::setVehicleDoorsLocked(s_lockVeh, 1);
            s_lockVeh = {};
        }
    }
    if (g_trafficIndex != 4 || g_pedsIndex != 4) {
        game::applyDensity(g_trafficIndex == 4 ? -1.0f : kDensityVals[g_trafficIndex],
                           g_pedsIndex == 4 ? -1.0f : kDensityVals[g_pedsIndex]);
    }
    if (g_gravityIndex != 0) game::setGravityLevel(g_gravityIndex);  // hold it every frame in case the game resets it
    if (!g_superJump) game::gravityTick(ped, g_gravityIndex, dt);
    const float powerInc = g_powerIndex > 0 ? kPowerVals[g_powerIndex] - 1.0f : 0.0f;
    game::applyPerformance(tuneVeh, powerInc, kTopPct[g_topSpeedIndex]);
    game::brakeTick(tuneVeh, g_brakeIndex);
    game::applyHandling(tuneVeh, kGripVals[g_gripIndex], kBrakeForceVals[g_brakeForceIndex], kMassVals[g_massIndex],
                        kSpeedCapVals[g_speedCapIndex], kSteerVals[g_steerIndex]);
    game::nitrousTick(tuneVeh, g_nitrous);
    if (g_siren && game::exists(tuneVeh)) {
        g_sirenVeh = tuneVeh;
        game::setSiren(tuneVeh, true);
    }
    static ULONGLONG nextSlowTick = 0;
    const ULONGLONG now = GetTickCount64();
    if (g_sirenTraffic) {
        Entity cur = game::exists(tuneVeh) ? tuneVeh : Entity{};
        if (g_trafficVeh.valid() && g_trafficVeh != cur) sirenTrafficRelease();
        if (game::exists(cur) && cur != g_trafficVeh) {
            if (vehicleSirenTraffic(cur, TRUE)) {
                g_trafficVeh = cur;
                appendLog("traffic_stops: on for current vehicle");
            }
        }
    } else if (g_trafficVeh.valid()) {
        sirenTrafficRelease();
    }
    if (g_rainbowPaint && game::exists(tuneVeh)) {
        if (g_rbVeh != tuneVeh) {
            g_rbVeh = tuneVeh;
            g_rbFrom = 0;
            g_rbT = 0.0f;
            g_rbLastRgb = 0;
            for (int i = 0; i < 3; ++i) g_rbLastPart[i] = 0;
        }
        // Step through the game's own palette in small colour steps (see rainbow_data.inc).
        constexpr float kRainbowStepSeconds = 0.24f;
        g_rbT += dt;
        while (g_rbT >= kRainbowStepSeconds) {
            g_rbT -= kRainbowStepSeconds;
            g_rbFrom = (g_rbFrom + 1) % kRainbowColorCount;
        }
        const uint32_t rgb = kRainbowColors[g_rbFrom];
        if (rgb != g_rbLastRgb) {
            g_rbLastRgb = rgb;
            for (int slot = 1; slot <= 3; ++slot) game::paintVehicleIfChanged(slot, rgb, &g_rbLastPart[slot - 1]);
        }
    }
    if (now >= nextSlowTick) {
        nextSlowTick = now + 500;
        if (g_healthRegen) {
            const int hp = game::health(ped);
            int maxHp = game::maxHealth(ped);
            if (maxHp <= 0 || maxHp > 10000) maxHp = 200;
            if (hp > 0 && hp < maxHp) {
                const int step = maxHp / 26;
                const int nextHp = hp + step > maxHp ? maxHp : hp + step;
                game::setHealth(ped, nextHp);
            }
        }
        if (g_lockWanted) game::setWantedLevel(ped, g_wantedLevel);
        if (g_autoRepair && game::vehicleDamaged()) game::repairVehicle();
        if (g_alwaysClean) game::cleanVehicle();
        if (g_focus) game::refillFocus();
        if (g_noRecoil) recoilApply(ped);
        if (g_explosiveAmmo) game::setExplosiveAmmo(true);
        if (g_fireAmmo) game::setFireAmmo(true);
        if (g_oneHitKill) game::setOutgoingDamage(ped, 100.0f);
        if (g_windIndex != 0) game::setWindSpeed(kWindVals[g_windIndex]);
        if (g_puddleIndex != 0) game::setPuddleOverride(kPuddleVals[g_puddleIndex]);
        if (g_oceanIndex != 0) game::setOceanBeaufort(kOceanVals[g_oceanIndex], false);
        if (g_noRestrictedAreas) game::clearAmbientBlockingSpheres();
        if (g_screenEffectIndex > 0 && !g_effectApplied && now >= g_effectNext) {
            g_effectNext = now + 2000;
            applyEffect(false);
        }
        if (g_effectCheckAt != 0 && now >= g_effectCheckAt) {
            g_effectCheckAt = 0;
            const bool usingNV = nativeExists(N_GET_USING_NIGHTVISION) ? callNative<bool>(N_GET_USING_NIGHTVISION) : false;
            const int32_t tcIdx = nativeExists(N_GET_TIMECYCLE_MODIFIER_INDEX)
                                      ? callNative<int32_t>(N_GET_TIMECYCLE_MODIFIER_INDEX)
                                      : -1;
            char emsg[160];
            std::snprintf(emsg, sizeof(emsg), "effect: check %s usingNightVision=%d tcIndex=%d nightActive=%d",
                          kEffectNames[g_effectCheckIndex], usingNV ? 1 : 0, tcIdx, g_effectNightActive ? 1 : 0);
            appendLog(emsg);
        }
        if (g_firstPerson && !g_firstPersonApplied && now >= g_firstPersonNext) {
            g_firstPersonNext = now + 2000;
            if (cameraViewModeSet(2)) {
                g_firstPersonApplied = true;
                appendLog("first_person: applied on load");
            }
        }
        if (g_infiniteFuel) {
            Entity fv = game::playerVehicle();
            if (g_fuelVeh.valid() && (!game::exists(g_fuelVeh) || g_fuelVeh != fv)) {
                game::setFuelMinimum(g_fuelVeh, 0.0f);
                g_fuelVeh = {};
            }
            if (game::exists(fv)) {
                game::setFuelMinimum(fv, 1.0f);
                g_fuelVeh = fv;
            }
        } else if (g_fuelVeh.valid()) {
            if (game::exists(g_fuelVeh)) game::setFuelMinimum(g_fuelVeh, 0.0f);
            g_fuelVeh = {};
        }
    }
    if (!g_vehicleGod && g_guardedVeh.valid()) {
        if (game::exists(g_guardedVeh)) game::setVehicleProtected(g_guardedVeh, false);
        g_guardedVeh = {};
    }
    if (g_vehicleGod) {
        Entity veh = game::playerVehicle();
        if (game::exists(veh)) {
            if (g_guardedVeh.valid() && g_guardedVeh != veh && game::exists(g_guardedVeh))
                game::setVehicleProtected(g_guardedVeh, false);
            game::setVehicleProtected(veh, true);
            g_guardedVeh = veh;
        }
    }
    g_lastPed = ped;
}

std::wstring dirWithSlash(const std::wstring& path) {
    const size_t cut = path.find_last_of(L"\\/");
    return cut == std::wstring::npos ? L"" : path.substr(0, cut + 1);
}

// Real Car Logos by robin00795 installs carswap.dll in mods\ and its patch
// files in mods\carswap\. Some players remove the noms_*.carpatch name patches
// to fix crashes, so the mod counts as installed with carswap.dll and the
// carswap folder, even when no noms_* file is there. Check the game folder
// next to plugins\ (and the plugin folder itself, for other layouts).
bool detectRealCarLogos(const wchar_t* modulePath) {
    if (!modulePath || !modulePath[0]) return false;
    const std::wstring moduleDir = dirWithSlash(modulePath);
    std::wstring gameDir = moduleDir;
    if (!gameDir.empty()) gameDir.pop_back();
    gameDir = dirWithSlash(gameDir);
    const std::wstring candidates[2] = {gameDir + L"mods", moduleDir + L"mods"};
    for (const std::wstring& mods : candidates) {
        if (mods.empty()) continue;
        const std::wstring dll = mods + L"\\carswap.dll";
        if (GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        const DWORD dirAttrs = GetFileAttributesW((mods + L"\\carswap").c_str());
        if (dirAttrs != INVALID_FILE_ATTRIBUTES && (dirAttrs & FILE_ATTRIBUTE_DIRECTORY)) return true;
    }
    return false;
}

void initOnce() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_module, path, MAX_PATH);
    g_dataDir = path;
    const size_t cut = g_dataDir.find_last_of(L"\\/");
    g_dataDir = (cut == std::wstring::npos) ? L"" : g_dataDir.substr(0, cut + 1);
    g_dataDir += L"Project Unknown\\";
    CreateDirectoryW(g_dataDir.c_str(), nullptr);
    g_settingsPath = g_dataDir + L"settings.ini";
    update::init(path, g_dataDir);

    g_realCarLogos = detectRealCarLogos(path);
    buildVehicleDisplayNames();
    appendLog(g_realCarLogos ? "real_car_logos: mod found in mods\\carswap; vehicle spawner uses real names"
                             : "real_car_logos: not found; vehicle spawner uses normal names");

    loadSettings();
    buildMenu();
    ui::init(g_module);
    inblock::init();
    padhid::start();

    // Apply saved state.
    Entity ped = game::playerPed();
    if (game::exists(ped)) {
        if (g_god) game::setEntityInvincible(ped, true);
        if (g_neverWanted) game::setNeverWanted(ped, true);
        if (g_infiniteAmmo) game::setInfiniteAmmo(ped, true);
        if (g_noRagdoll) game::setNoRagdoll(ped, true);
        if (g_invisible) game::setEntityVisible(ped, false);
        if (g_policeIgnore) game::setPoliceIgnore(ped, true);
        if (g_noEject) game::setCanBeKnockedOff(ped, true);
        if (g_freezePlayer) game::setFreezePosition(ped, true);
        if (g_lockWanted) game::setWantedLevel(ped, g_wantedLevel);
        if (g_everyoneIgnore) game::setEveryoneIgnore(ped, true);
        if (g_noclip) noclipStart();
    }
    if (g_freezeTime) game::setClockPaused(true);
    if (g_slowMotion) game::setTimeScale(0.3f);
    if (g_noRandomPolice) game::setRandomPolice(true);
    if (g_gravityIndex != 0) game::setGravityLevel(g_gravityIndex);
    if (g_blackout) game::disableFarArtificialLights(true);
    if (g_neverDrown) game::setPedConfigFlag(ped, 211, false);
    if (g_noCriticalHits) game::setPedConfigFlag(ped, 209, true);
    game::setExplosiveAmmo(g_explosiveAmmo);
    game::setFireAmmo(g_fireAmmo);
    if (g_oneHitKill) game::setOutgoingDamage(ped, 100.0f);
    game::setWindSpeed(kWindVals[g_windIndex]);
    game::setPuddleOverride(kPuddleVals[g_puddleIndex]);
    game::setOceanBeaufort(kOceanVals[g_oceanIndex], true);

    char msg[160];
    std::snprintf(msg, sizeof(msg), "init: ped=%d playerPedHash=%d weather=%d vehicle=%d keyImports=%d",
                  game::exists(ped) ? 1 : 0, static_cast<int>(nativeExists(0x6471F11FF69D8A77ULL)), g_weatherIndex,
                  g_vehicleIndex, inblock::patchedCount());
    appendLog(msg);
}

void scriptMain() {
    initOnce();
    while (true) {
        pollPad();
        processKeys();
        tickApply();
        if (const char* updateMsg = update::tick()) {
            g_updateFound = update::available();
            setStatus(updateMsg);
            ui::notice(updateMsg, 9.0f);
        }
        // Keep the game from reading keyboard, pad navigation and mouse while open.
        const bool uiOpen = g_state.open;
        inblock::tick(uiOpen);
        gi::tick(uiOpen);
        if (uiOpen) {
            blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE);
            holdGamePad(g_module, "Project Unknown", 0xFFFFu | VH_PADMASK_LT | VH_PADMASK_RT | VH_PADMASK_LEFT_STICK |
                                                                   VH_PADMASK_RIGHT_STICK);
        }
        const float age = static_cast<float>(GetTickCount64() - g_statusTick) / 1000.0f;
        ui::draw(g_menu, g_state, g_status, age, g_showSpeedo, g_speedMps, g_speedUnitIndex);
        WAIT(0);
    }
}

}  // namespace

void logGame(const char* text) { appendLog(text); }

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
        scriptRegister(instance, scriptMain);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
    }
    return TRUE;
}
