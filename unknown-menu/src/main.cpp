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
#include "vehicle_ws_data.inc"
#include "vehicle_sg_data.inc"
#include "real_car_names.inc"
#include "ped_data.inc"
#include "wardrobe_data.inc"
#include "savegarage_data.inc"
#include "body_shape_data.inc"
#include "weapon_data.inc"
#include "vehicle_paint_data.inc"
#include "wmods.h"
#include "body_shape.h"
#include "vh.h"
#include "gameinput.h"
#include "bank.h"
#include "update.h"
#include "vise_api.h"
#include "selftest.h"

float g_uiOffX = 0.0f;
float g_uiOffY = 0.0f;
int g_uiSizeIndex = 1;
int g_uiThemeIndex = 0;
int g_uiTransparencyIndex = 0;
int g_menuKeyIndex = 1;  // F2
char g_menuKeyLabel[8] = "F2";
int g_uiCustomR = 229, g_uiCustomG = 57, g_uiCustomB = 53;
int g_inputKind = 0;  // 0 keyboard, 1 Xbox pad, 2 PlayStation pad
bool g_textMode = false;  // text entry popup
char g_textBuf[64] = {};
int g_textLen = 0;
int g_textKind = 1;  // 1 = spawn model name, 2 = car search, 3 = ped model, 4 = clothing, 5 = hair, 6 = NPC clothes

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
int g_paintThirdIndex = 0;
int g_paintFourthIndex = 0;
int g_paintFifthIndex = 0;
int g_sgPaintSlotIndex = 0;
int g_sgColourIndex = 0;
int g_wsArea = 0;
int g_wpnCatIndex = 0;
int g_wpnIndex = 0;
int g_wmWeaponIndex = 0;
int g_wmSlotIndex = 0;
int g_wmPartIndex = 0;
int g_wmPartPage = 0;
int g_wsTypePage = 0;
// Body sliders are kept for each story character: [0] Jason, [1] Lucia. The caps are wider
// than before (-2.0 to +5.0): the game's setter takes them, as Save Garage shows.
constexpr float kBodyMin = -2.0f, kBodyMax = 5.0f;
constexpr int kBodyChars = 2;
float g_bodyVal[kBodyChars][kBodySliderCount] = {};
uint8_t g_bodySet[kBodyChars][kBodySliderCount] = {};
int g_bodyWho = 0;  // the character shown last: 0 Jason, 1 Lucia
bool g_jiggle = false;
int g_jiggleAreaIndex = 0;
int g_jiggleStrengthIndex = 1;
const char* const kJiggleAreaNames[] = {"Breasts & Butt", "Breasts Only", "Butt Only"};
constexpr int kJiggleAreaCount = 3;
const char* const kJiggleStrengthNames[] = {"Light", "Normal", "Strong"};
constexpr int kJiggleStrengthCount = 3;
const float kJiggleStrengthVals[] = {0.55f, 1.0f, 1.7f};

// The character to show & change now: the story character played, or the last one for a model.
int bodyWho() {
    const Entity ped = game::playerPed();
    if (game::exists(ped)) {
        const int w = game::storyCharacter(ped);
        if (w == 0 || w == 1) g_bodyWho = w;
    }
    return g_bodyWho;
}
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
int g_clearRadiusIndex = 2;
bool g_keepClear = false;
bool g_pedsFlee = false;
bool g_revealActive = false;
ULONGLONG g_revealAsked = 0;
int g_placeIndex = 0;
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
int g_pedGroupIndex = 0;
int g_pedModelIndex = 0;
int g_savedModelSlot = 0;
int g_outfitSlot = 0;
uint64_t g_savedModelKeys[4] = {};
std::string g_savedModelNames[4];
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

// Recently worn clothes (CLOTHING / WARDROBE pages), newest first. Kept in settings.ini.
struct RecentCloth {
    uint32_t key = 0;
    uint32_t state = 0;
    uint16_t category = 1;
    uint8_t gender = 0;
    uint8_t source = 0;
    std::string name;
};
constexpr int kClothRecentMax = 12;
std::vector<RecentCloth> g_clothRecent;
int g_clothRecentIndex = 0;
std::vector<std::string> g_clothRecentLabels;
std::vector<const char*> g_clothRecentPtrs;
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
void noclipStart();
void noclipStop();
void rebuildClothRecent();
void parseRecentClothLine(const char* v, int idx);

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
const char* const kMenuKeyNames[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
const uint32_t kMenuKeyVals[] = {VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12};
constexpr int kMenuKeyCount = 12;
const char* const kProfileNames[] = {"Profile A", "Profile B", "Profile C"};
constexpr int kProfileCount = 3;
int g_profileSlot = 0;

uint32_t menuKeyVk() {
    int i = g_menuKeyIndex;
    if (i < 0 || i >= kMenuKeyCount) i = 1;
    return kMenuKeyVals[i];
}
void syncMenuKeyLabel() {
    int i = g_menuKeyIndex;
    if (i < 0 || i >= kMenuKeyCount) i = 1;
    std::snprintf(g_menuKeyLabel, sizeof(g_menuKeyLabel), "%s", kMenuKeyNames[i]);
}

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

const char* const kClearRadiusNames[] = {"25 m", "50 m", "100 m", "250 m"};
const float kClearRadiusVals[] = {25.0f, 50.0f, 100.0f, 250.0f};
constexpr int kClearRadiusCount = 4;

// Named places from the community map data (data/locations.txt, approx map positions).
struct Place { const char* name; float x; float y; };
const Place kPlaces[] = {
    {"Ocean Beach Boardwalk", 1935.0f, 564.9f},
    {"Vice Beach Police", 1494.9f, 400.2f},
    {"Washington Beach", 1383.1f, 2579.0f},
    {"Downtown Metro Station", -626.0f, 353.3f},
    {"Leonida National Bank", -525.8f, -292.9f},
    {"Vercetti Estate", 906.3f, 661.1f},
    {"Vice City Oceanarium", 0.3f, -1754.0f},
    {"Rivo Bridge", -106.5f, 1067.1f},
    {"Vice City Airport Runway", -2860.3f, -273.3f},
    {"VCIA Control Tower", -2382.9f, -775.3f},
    {"Vice City Sign", -3767.2f, -462.0f},
    {"Port Gellhorn Raceway", -6733.3f, 2325.4f},
    {"Port Gellhorn Train Station", -6604.8f, 3593.3f},
    {"Easy Inn Motel", -6113.6f, 4345.8f},
    {"Ambrosia Police", -2838.8f, 4266.2f},
    {"Ambrosia Medical Center", -2958.1f, 4498.4f},
    {"Ambrosia Raceway", -2978.1f, 4644.7f},
    {"Ambrosia Crystal Stadium", -2735.3f, 4693.6f},
    {"Hamlet Main Prison", -2976.0f, -2860.5f},
    {"Hamlet Police", -2645.9f, -3531.3f},
    {"Capri Police Station", -7041.9f, 192.6f},
    {"Leonida State Prison", -5045.4f, 1822.2f},
    {"Lake Leonida", -1975.2f, 4731.9f},
    {"Goose Key Air Station", -6956.5f, -6402.9f},
    {"St. Lucia Lighthouse", 663.9f, 6330.8f},
    {"Presidential Bunker", 131.8f, 5297.0f},
    {"Grassrivers Visitor Center", -2670.7f, -4756.1f},
};
constexpr int kPlaceCount = static_cast<int>(sizeof(kPlaces) / sizeof(kPlaces[0]));
const char* const* placeNames(int* count) {
    static const char* names[kPlaceCount];
    static bool ready = false;
    if (!ready) {
        for (int i = 0; i < kPlaceCount; ++i) names[i] = kPlaces[i].name;
        ready = true;
    }
    if (count) *count = kPlaceCount;
    return names;
}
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

constexpr int kPaintCount = 32;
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
    if (isUpNow) return;
    if (wasDownBefore) {
        // Let the window's key repeat move through lists while a key is held.
        if (key == VK_UP || key == VK_DOWN || key == VK_LEFT || key == VK_RIGHT || key == 'W' || key == 'A' || key == 'S' ||
            key == 'D' || key == VK_PRIOR || key == VK_NEXT)
            pushKey(key);
        return;
    }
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
                 "paint_third=%d\n"
                 "paint_fourth=%d\n"
                 "paint_fifth=%d\n"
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
                 "menu_key=%d\n"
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
                 "saved_z_2=%d\n"
                 "clear_radius=%d\n"
                 "keep_clear=%d\n"
                 "peds_flee=%d\n"
                 "place=%d\n"
                 "jiggle=%d\n"
                 "jiggle_area=%d\n"
                 "jiggle_strength=%d\n",
                 g_god ? 1 : 0, g_neverWanted ? 1 : 0, g_infiniteAmmo ? 1 : 0, g_noRagdoll ? 1 : 0,
                 g_stamina ? 1 : 0, g_invisible ? 1 : 0, g_policeIgnore ? 1 : 0, g_lockWanted ? 1 : 0,
                 g_wantedLevel, g_healthRegen ? 1 : 0, g_noEject ? 1 : 0, g_freezePlayer ? 1 : 0,
                 g_everyoneIgnore ? 1 : 0, g_noclip ? 1 : 0, g_runSpeedIndex, g_superJump ? 1 : 0,
                 g_jumpHeightIndex, g_powerIndex, g_topSpeedIndex, g_brakeIndex, g_gripIndex, g_brakeForceIndex, g_massIndex,
                 g_speedCapIndex, g_steerIndex, g_paintPrimaryIndex, g_paintSecondaryIndex,
                 g_paintThirdIndex, g_paintFourthIndex, g_paintFifthIndex, g_nitrous ? 1 : 0,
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
                 static_cast<int>(g_uiOffX * 1000.0f), static_cast<int>(g_uiOffY * 1000.0f), g_uiSizeIndex, g_menuKeyIndex,
                 g_uiThemeIndex,
                 g_uiCustomR, g_uiCustomG, g_uiCustomB, g_uiTransparencyIndex,
                 g_explosiveAmmo ? 1 : 0, g_fireAmmo ? 1 : 0, g_oneHitKill ? 1 : 0, g_highBeams ? 1 : 0,
                 g_lightShow ? 1 : 0, g_hornBoost ? 1 : 0, g_windIndex, g_puddleIndex, g_oceanIndex,
                 g_explosivePunch ? 1 : 0, g_airGlide ? 1 : 0, g_vehicleInvisible ? 1 : 0,
                 g_explosionGun ? 1 : 0, g_lightningGun ? 1 : 0, g_teleportGun ? 1 : 0,
                 g_zeroGravity ? 1 : 0, g_freezeWeather ? 1 : 0,
                 g_hasSavedPos2 ? 1 : 0, static_cast<int>(g_savedPosX2 * 100.0f),
                 static_cast<int>(g_savedPosY2 * 100.0f), static_cast<int>(g_savedPosZ2 * 100.0f),
                 g_clearRadiusIndex, g_keepClear ? 1 : 0, g_pedsFlee ? 1 : 0, g_placeIndex,
                 g_jiggle ? 1 : 0, g_jiggleAreaIndex, g_jiggleStrengthIndex);
    std::fprintf(f, "custom_group=%d\ncustom_model=%d\nsaved_model_slot=%d\noutfit_slot=%d\nsg_paint_slot=%d\nsg_colour=%d\n", g_pedGroupIndex,
                 g_pedModelIndex, g_savedModelSlot, g_outfitSlot, g_sgPaintSlotIndex, g_sgColourIndex);
    std::fprintf(f, "ws_area=%d\nwpn_cat=%d\nwpn=%d\n", g_wsArea, g_wpnCatIndex, g_wpnIndex);
    for (int w = 0; w < kBodyChars; ++w) {
        for (int i = 0; i < kBodySliderCount; ++i) {
            if (g_bodySet[w][i])
                std::fprintf(f, "body_%c_%d=%d\n", w == 0 ? 'j' : 'l', i,
                             static_cast<int>(std::lround(g_bodyVal[w][i] * 100.0f)));
        }
    }
    for (int i = 0; i < 4; ++i) {
        if (g_savedModelKeys[i])
            std::fprintf(f, "saved_model_%d=%016llx|%s\n", i, static_cast<unsigned long long>(g_savedModelKeys[i]),
                         g_savedModelNames[i].c_str());
    }
    for (size_t i = 0; i < g_history.size(); ++i)
        std::fprintf(f, "history_%d=%d|%s\n", static_cast<int>(i), g_history[i].cls, g_history[i].model.c_str());
    for (size_t i = 0; i < g_favorites.size(); ++i)
        std::fprintf(f, "favorite_%d=%d|%s\n", static_cast<int>(i), g_favorites[i].cls, g_favorites[i].model.c_str());
    for (size_t i = 0; i < g_clothRecent.size(); ++i) {
        const RecentCloth& r = g_clothRecent[i];
        std::fprintf(f, "recent_cloth_%d=%08X|%08X|%d|%d|%d|%s\n", static_cast<int>(i), r.key, r.state, r.category,
                     r.gender, r.source, r.name.c_str());
    }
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
    g_clothRecent.clear();
    for (int i = 0; i < kPresetCount; ++i) g_presets[i] = SpawnPreset{};
    for (int w = 0; w < kBodyChars; ++w) {
        for (int i = 0; i < kBodySliderCount; ++i) {
            g_bodyVal[w][i] = 0.0f;
            g_bodySet[w][i] = 0;
        }
    }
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
        else if (std::strcmp(key, "paint_third") == 0) g_paintThirdIndex = value;
        else if (std::strcmp(key, "paint_fourth") == 0) g_paintFourthIndex = value;
        else if (std::strcmp(key, "paint_fifth") == 0) g_paintFifthIndex = value;
        else if (std::strcmp(key, "sg_paint_slot") == 0) g_sgPaintSlotIndex = value;
        else if (std::strcmp(key, "sg_colour") == 0) g_sgColourIndex = value;
        else if (std::strcmp(key, "ws_area") == 0) g_wsArea = value;
        else if (std::strcmp(key, "wpn_cat") == 0) g_wpnCatIndex = value;
        else if (std::strcmp(key, "wpn") == 0) g_wpnIndex = value;
        else if (std::strncmp(key, "body_j_", 7) == 0 || std::strncmp(key, "body_l_", 7) == 0) {
            const int w = key[5] == 'j' ? 0 : 1;
            const int bi = std::atoi(key + 7);
            if (bi >= 0 && bi < kBodySliderCount) {
                float bv = static_cast<float>(value) / 100.0f;
                if (bv < kBodyMin) bv = kBodyMin;
                if (bv > kBodyMax) bv = kBodyMax;
                g_bodyVal[w][bi] = bv;
                g_bodySet[w][bi] = 1;
            }
        }
        else if (std::strncmp(key, "body_", 5) == 0) {  // older settings: one set for both characters
            const int bi = std::atoi(key + 5);
            if (bi >= 0 && bi < kBodySliderCount) {
                float bv = static_cast<float>(value) / 100.0f;
                if (bv < kBodyMin) bv = kBodyMin;
                if (bv > kBodyMax) bv = kBodyMax;
                for (int w = 0; w < kBodyChars; ++w) {
                    g_bodyVal[w][bi] = bv;
                    g_bodySet[w][bi] = 1;
                }
            }
        }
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
        else if (std::strcmp(key, "custom_group") == 0) g_pedGroupIndex = value;
        else if (std::strcmp(key, "custom_model") == 0) g_pedModelIndex = value;
        else if (std::strcmp(key, "saved_model_slot") == 0) g_savedModelSlot = value;
        else if (std::strcmp(key, "outfit_slot") == 0) g_outfitSlot = value;
        if (std::strcmp(key, "clear_radius") == 0) g_clearRadiusIndex = value;
        else if (std::strcmp(key, "keep_clear") == 0) g_keepClear = value != 0;
        else if (std::strcmp(key, "peds_flee") == 0) g_pedsFlee = value != 0;
        else if (std::strcmp(key, "place") == 0) g_placeIndex = value;
        if (std::strcmp(key, "jiggle") == 0) g_jiggle = value != 0;
        else if (std::strcmp(key, "jiggle_area") == 0) g_jiggleAreaIndex = value;
        else if (std::strcmp(key, "jiggle_strength") == 0) g_jiggleStrengthIndex = value;
        if (std::strcmp(key, "menu_key") == 0) g_menuKeyIndex = value;
        if (std::strncmp(key, "saved_model_", 12) == 0) {
            const int slot = std::atoi(key + 12);
            if (slot >= 0 && slot < 4) {
                const char* v = eq + 1;
                char hex[32] = {};
                if (const char* bar = std::strchr(v, '|')) {
                    size_t len = static_cast<size_t>(bar - v);
                    if (len > 31) len = 31;
                    std::memcpy(hex, v, len);
                    hex[len] = '\0';
                    std::string nm = bar + 1;
                    while (!nm.empty() && (nm.back() == '\r' || nm.back() == '\n' || nm.back() == ' ')) nm.pop_back();
                    g_savedModelNames[slot] = nm;
                } else {
                    std::snprintf(hex, sizeof(hex), "%s", v);
                }
                g_savedModelKeys[slot] = std::strtoull(hex, nullptr, 16);
            }
        }
        if (std::strncmp(key, "history_", 8) == 0) parseCarLine(eq + 1, g_history, kHistoryMax);
        else if (std::strncmp(key, "favorite_", 9) == 0) parseCarLine(eq + 1, g_favorites, kFavoriteMax);
        if (std::strncmp(key, "recent_cloth_", 13) == 0) parseRecentClothLine(eq + 1, std::atoi(key + 13));
        else if (std::strncmp(key, "preset_", 7) == 0) parsePresetLine(key + 7, eq + 1);
    }
    std::fclose(f);
    if (g_weatherIndex < 0 || g_weatherIndex >= kWeatherCount) g_weatherIndex = 0;
    if (g_pedGroupIndex < 0 || g_pedGroupIndex >= kPedGroupCount) g_pedGroupIndex = 0;
    if (g_pedModelIndex < 0 || g_pedModelIndex >= kPedGroups[g_pedGroupIndex].count) g_pedModelIndex = 0;
    if (g_savedModelSlot < 0 || g_savedModelSlot >= 4) g_savedModelSlot = 0;
    if (g_outfitSlot < 0 || g_outfitSlot >= 5) g_outfitSlot = 0;
    if (g_timeIndex < 0 || g_timeIndex >= kTimeCount) g_timeIndex = 0;
    if (g_clearRadiusIndex < 0 || g_clearRadiusIndex >= kClearRadiusCount) g_clearRadiusIndex = 2;
    if (g_placeIndex < 0 || g_placeIndex >= kPlaceCount) g_placeIndex = 0;
    if (g_jiggleAreaIndex < 0 || g_jiggleAreaIndex >= kJiggleAreaCount) g_jiggleAreaIndex = 0;
    if (g_jiggleStrengthIndex < 0 || g_jiggleStrengthIndex >= kJiggleStrengthCount) g_jiggleStrengthIndex = 1;
    if (g_menuKeyIndex < 0 || g_menuKeyIndex >= kMenuKeyCount) g_menuKeyIndex = 1;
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
    if (g_paintThirdIndex < 0 || g_paintThirdIndex >= kPaintCount) g_paintThirdIndex = 0;
    if (g_paintFourthIndex < 0 || g_paintFourthIndex >= kPaintCount) g_paintFourthIndex = 0;
    if (g_paintFifthIndex < 0 || g_paintFifthIndex >= kPaintCount) g_paintFifthIndex = 0;
    if (g_sgPaintSlotIndex < 0 || g_sgPaintSlotIndex >= 5) g_sgPaintSlotIndex = 0;
    if (g_sgColourIndex < 0 || g_sgColourIndex >= kSgColourCount) g_sgColourIndex = 0;
    if (g_wsArea < 0 || g_wsArea > 6) g_wsArea = 0;
    if (g_wpnCatIndex < 0 || g_wpnCatIndex > kWpnCatCount) g_wpnCatIndex = 0;
    if (g_wpnIndex < 0) g_wpnIndex = 0;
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
    syncMenuKeyLabel();
    rebuildClothRecent();
    rebuildSpawnLists();
    syncCurrentFavorite();
}

std::wstring profileFilePath(int slot) {
    if (slot < 0 || slot >= kProfileCount) slot = 0;
    std::wstring p = g_dataDir + L"profiles\\profile_";
    p += static_cast<wchar_t>(L'a' + slot);
    p += L".ini";
    return p;
}

// Sets player, vehicle & world state to match the loaded settings.
void applyLoadedState() {
    Entity ped = game::playerPed();
    if (game::exists(ped)) {
        game::setEntityInvincible(ped, g_god);
        game::setNeverWanted(ped, g_neverWanted);
        game::setInfiniteAmmo(ped, g_infiniteAmmo);
        game::setNoRagdoll(ped, g_noRagdoll);
        game::setEntityVisible(ped, !g_invisible);
        game::setPoliceIgnore(ped, g_policeIgnore);
        game::setCanBeKnockedOff(ped, g_noEject);
        game::setFreezePosition(ped, g_freezePlayer);
        if (g_lockWanted) game::setWantedLevel(ped, g_wantedLevel);
        game::setEveryoneIgnore(ped, g_everyoneIgnore);
        game::setPedConfigFlag(ped, 211, !g_neverDrown);
        game::setPedConfigFlag(ped, 209, g_noCriticalHits);
        game::setOutgoingDamage(ped, g_oneHitKill ? 100.0f : 1.0f);
    }
    if (g_freezeTime) game::setClockPaused(true);
    else game::setClockPaused(false);
    game::setTimeScale(g_slowMotion ? 0.3f : 1.0f);
    game::setRandomPolice(g_noRandomPolice);
    if (g_gravityIndex != 0) game::setGravityLevel(g_gravityIndex);
    game::disableFarArtificialLights(g_blackout);
    game::setExplosiveAmmo(g_explosiveAmmo);
    game::setFireAmmo(g_fireAmmo);
    game::setWindSpeed(kWindVals[g_windIndex]);
    game::setPuddleOverride(kPuddleVals[g_puddleIndex]);
    game::setOceanBeaufort(kOceanVals[g_oceanIndex], true);
}

void actSaveProfile() {
    int slot = g_profileSlot;
    if (slot < 0 || slot >= kProfileCount) slot = 0;
    saveSettings();
    const std::wstring dir = g_dataDir + L"profiles";
    CreateDirectoryW(dir.c_str(), nullptr);
    const bool ok =
        !g_settingsPath.empty() && CopyFileW(g_settingsPath.c_str(), profileFilePath(slot).c_str(), FALSE) != 0;
    char msg[96];
    std::snprintf(msg, sizeof(msg), "profile: save %s ok=%d", kProfileNames[slot], ok ? 1 : 0);
    appendLog(msg);
    char st[96];
    if (ok) std::snprintf(st, sizeof(st), "Settings saved to %s.", kProfileNames[slot]);
    else std::snprintf(st, sizeof(st), "Could not save %s.", kProfileNames[slot]);
    setStatus(st);
}

void actLoadProfile() {
    int slot = g_profileSlot;
    if (slot < 0 || slot >= kProfileCount) slot = 0;
    const std::wstring path = profileFilePath(slot);
    char st[96];
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::snprintf(st, sizeof(st), "%s is empty.", kProfileNames[slot]);
        setStatus(st);
        appendLog("profile: load skipped (empty)");
        return;
    }
    const bool hadNoclip = g_noclip;
    if (g_settingsPath.empty() || !CopyFileW(path.c_str(), g_settingsPath.c_str(), FALSE)) {
        std::snprintf(st, sizeof(st), "Could not load %s.", kProfileNames[slot]);
        setStatus(st);
        appendLog("profile: load failed");
        return;
    }
    loadSettings();
    if (g_noclip && !hadNoclip) noclipStart();
    else if (!g_noclip && hadNoclip) noclipStop();
    applyLoadedState();
    std::snprintf(st, sizeof(st), "Settings loaded from %s.", kProfileNames[slot]);
    setStatus(st);
    char msg[96];
    std::snprintf(msg, sizeof(msg), "profile: load %s", kProfileNames[slot]);
    appendLog(msg);
}

void actDeleteProfile() {
    int slot = g_profileSlot;
    if (slot < 0 || slot >= kProfileCount) slot = 0;
    const std::wstring path = profileFilePath(slot);
    const bool ok = DeleteFileW(path.c_str()) != 0;
    char st[96];
    if (ok) std::snprintf(st, sizeof(st), "%s deleted.", kProfileNames[slot]);
    else std::snprintf(st, sizeof(st), "%s is empty.", kProfileNames[slot]);
    setStatus(st);
    char msg[96];
    std::snprintf(msg, sizeof(msg), "profile: delete %s ok=%d", kProfileNames[slot], ok ? 1 : 0);
    appendLog(msg);
}

// ---- Player customization: model changer, wardrobe, clothing, hair, body ---
struct CatItem {
    uint32_t key = 0;
    uint32_t state = 0x44E21C90u;
    std::string id;
    std::string name;
    uint16_t category = 1;
    uint8_t gender = 0;
    uint8_t source = 0;  // 0 = Kerosene catalogue, 1 = Save Garage
};
struct WornEntry {
    uint32_t item = 0;
    uint32_t category = 0;
};

constexpr int kOutfitSlotCount = 5;
constexpr int kSavedModelSlotCount = 4;
const char* const kOutfitSlotNames[kOutfitSlotCount] = {"Outfit 1", "Outfit 2", "Outfit 3", "Outfit 4", "Outfit 5"};
const char* const kSavedSlotNames[kSavedModelSlotCount] = {"Slot 1", "Slot 2", "Slot 3", "Slot 4"};
const char* const kGenderNames[] = {"All", "Men", "Women"};
constexpr int kGenderCount = 3;

// Saved look: every worn piece with the game's own 12-byte key, put on by key.
// (ViceHook outfitApply said ok but did not change the look on this build.)
struct SnapPiece {
    uint32_t item = 0;
    uint32_t category = 0;
    uint8_t key[12] = {};
    bool hasKey = false;
};
struct SnapOutfit {
    std::vector<SnapPiece> pieces;
    bool valid = false;
};
SnapOutfit g_outfitSnaps[kOutfitSlotCount];
SnapOutfit g_backupOutfit;
bool g_haveBackupOutfit = false;

// Full look slots: clothes (incl. hair), body sliders, jiggle settings. Kept in looks.ini.
constexpr int kLookSlotCount = 5;
const char* const kLookSlotNames[kLookSlotCount] = {"Look 1", "Look 2", "Look 3", "Look 4", "Look 5"};
struct LookSlot {
    bool valid = false;
    int charIdx = -1;  // 0 Jason, 1 Lucia, -1 another model
    std::vector<SnapPiece> pieces;
    uint8_t bodySet[kBodySliderCount] = {};
    float bodyVal[kBodySliderCount] = {};
    bool jiggle = false;
    int jiggleArea = 0;
    int jiggleStrength = 1;
};
LookSlot g_lookSlots[kLookSlotCount];
int g_lookSlot = 0;

std::wstring looksFilePath() { return g_dataDir + L"looks.ini"; }

void saveLooks() {
    if (g_dataDir.empty()) return;
    FILE* f = _wfopen(looksFilePath().c_str(), L"wb");
    if (!f) return;
    for (int s = 0; s < kLookSlotCount; ++s) {
        const LookSlot& L = g_lookSlots[s];
        std::fprintf(f, "valid_%d=%d\nchar_%d=%d\njiggle_%d=%d\njiggle_area_%d=%d\njiggle_strength_%d=%d\n", s,
                     L.valid ? 1 : 0, s, L.charIdx, s, L.jiggle ? 1 : 0, s, L.jiggleArea, s, L.jiggleStrength);
        for (int i = 0; i < kBodySliderCount; ++i) {
            if (L.bodySet[i])
                std::fprintf(f, "body_%d_%d=%d\n", s, i, static_cast<int>(std::lround(L.bodyVal[i] * 100.0f)));
        }
        for (size_t p = 0; p < L.pieces.size(); ++p) {
            const SnapPiece& pc = L.pieces[p];
            char hex[25] = {};
            for (int b = 0; b < 12; ++b) std::snprintf(hex + b * 2, 3, "%02X", pc.key[b]);
            std::fprintf(f, "piece_%d_%d=%08X|%08X|%d|%s\n", s, static_cast<int>(p), pc.item, pc.category,
                         pc.hasKey ? 1 : 0, hex);
        }
    }
    std::fclose(f);
}

void loadLooks() {
    for (int s = 0; s < kLookSlotCount; ++s) g_lookSlots[s] = LookSlot{};
    if (g_dataDir.empty()) return;
    FILE* f = _wfopen(looksFilePath().c_str(), L"rb");
    if (!f) return;
    char line[240];
    while (std::fgets(line, sizeof(line), f)) {
        char* eq = std::strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char* key = line;
        while (*key == ' ' || *key == '\t') ++key;
        char* end = key + std::strlen(key);
        while (end > key && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) --end;
        *end = '\0';
        const char* val = eq + 1;
        int s = -1;
        if (std::sscanf(key, "jiggle_area_%d", &s) == 1) {
            if (s >= 0 && s < kLookSlotCount) g_lookSlots[s].jiggleArea = std::atoi(val);
        } else if (std::sscanf(key, "jiggle_strength_%d", &s) == 1) {
            if (s >= 0 && s < kLookSlotCount) g_lookSlots[s].jiggleStrength = std::atoi(val);
        } else if (std::sscanf(key, "jiggle_%d", &s) == 1) {
            if (s >= 0 && s < kLookSlotCount) g_lookSlots[s].jiggle = std::atoi(val) != 0;
        } else if (std::sscanf(key, "valid_%d", &s) == 1) {
            if (s >= 0 && s < kLookSlotCount) g_lookSlots[s].valid = std::atoi(val) != 0;
        } else if (std::sscanf(key, "char_%d", &s) == 1) {
            if (s >= 0 && s < kLookSlotCount) g_lookSlots[s].charIdx = std::atoi(val);
        } else if (std::strncmp(key, "body_", 5) == 0) {
            int slot = -1, bi = -1;
            if (std::sscanf(key, "body_%d_%d", &slot, &bi) == 2 && slot >= 0 && slot < kLookSlotCount && bi >= 0 &&
                bi < kBodySliderCount) {
                float v = static_cast<float>(std::atoi(val)) / 100.0f;
                if (v < kBodyMin) v = kBodyMin;
                if (v > kBodyMax) v = kBodyMax;
                g_lookSlots[slot].bodyVal[bi] = v;
                g_lookSlots[slot].bodySet[bi] = 1;
            }
        } else if (std::strncmp(key, "piece_", 6) == 0) {
            int slot = -1, pi = -1;
            if (std::sscanf(key, "piece_%d_%d", &slot, &pi) != 2 || slot < 0 || slot >= kLookSlotCount || pi < 0 || pi > 64)
                continue;
            unsigned int item = 0, cat = 0, has = 0;
            char hex[32] = {};
            if (std::sscanf(val, "%x|%x|%d|%31s", &item, &cat, &has, hex) < 3) continue;
            SnapPiece pc;
            pc.item = item;
            pc.category = cat;
            pc.hasKey = has != 0;
            if (pc.hasKey) {
                if (std::strlen(hex) < 24) continue;
                for (int b = 0; b < 12; ++b) {
                    unsigned int byte = 0;
                    char two[3] = {hex[b * 2], hex[b * 2 + 1], '\0'};
                    if (std::sscanf(two, "%x", &byte) != 1) byte = 0;
                    pc.key[b] = static_cast<uint8_t>(byte);
                }
            }
            std::vector<SnapPiece>& vec = g_lookSlots[slot].pieces;
            if (static_cast<size_t>(pi) == vec.size() && vec.size() < 64) vec.push_back(pc);
            else if (static_cast<size_t>(pi) < vec.size()) vec[pi] = pc;
        }
    }
    std::fclose(f);
    for (int s = 0; s < kLookSlotCount; ++s) {
        LookSlot& L = g_lookSlots[s];
        if (L.jiggleArea < 0 || L.jiggleArea >= kJiggleAreaCount) L.jiggleArea = 0;
        if (L.jiggleStrength < 0 || L.jiggleStrength >= kJiggleStrengthCount) L.jiggleStrength = 1;
    }
}

bool g_haveOwnPed = false;
Entity g_ownPed{};
Entity g_modelPed{};
uint64_t g_modelKeyNow = 0;

std::vector<CatItem> g_catalog;
bool g_catalogLoaded = false;
int g_clothCatIndex = 0;
int g_clothGenderIndex = 0;
int g_hairGenderIndex = 0;
std::string g_clothQuery;
std::string g_hairQuery;
bool g_hairListed = false;
int g_hairCatIndex = 0;
std::vector<CatItem> g_clothResults;
std::vector<std::string> g_clothLabels;
std::vector<const char*> g_clothPtrs;
int g_clothIndex = 0;
std::vector<CatItem> g_hairList;
std::vector<std::string> g_hairLabels;
std::vector<const char*> g_hairPtrs;
int g_hairIndex = 0;
int g_sgCatIndex = 0;
int g_sgGenderIndex = 0;
std::string g_sgQuery;
std::vector<CatItem> g_sgResults;
std::vector<std::string> g_sgLabels;
std::vector<const char*> g_sgPtrs;
int g_sgIndex = 0;
int g_npchairGenderIndex = 0;
std::string g_npchairQuery;
bool g_npchairListed = false;
std::vector<CatItem> g_npchairList;
std::vector<std::string> g_npchairLabels;
std::vector<const char*> g_npchairPtrs;
int g_npchairIndex = 0;
const char* const kSgCatNames[] = {"All NPC Clothes", "Jewelry & Watches", "Accessories", "Tops", "Bottoms",
                                   "Shoes", "Underwear", "Full Body", "Other"};
constexpr int kSgCatCount = static_cast<int>(sizeof(kSgCatNames) / sizeof(kSgCatNames[0]));
std::vector<WornEntry> g_worn;
std::vector<std::string> g_wornLabels;
std::vector<const char*> g_wornPtrs;
int g_wornIndex = 0;
std::vector<std::string> g_bodyLabels;
std::vector<const char*> g_bodyPtrs;
int g_bodyIndex = 0;
std::vector<WeaponDef> g_wpnList;
std::vector<std::string> g_wpnLabels;
std::vector<const char*> g_wpnPtrs;
std::vector<uint32_t> g_wmWeaponHashes;
std::vector<std::string> g_wmWeaponLabels;
std::vector<const char*> g_wmWeaponPtrs;
ULONGLONG g_wmWeaponAt = 0;
std::vector<uint32_t> g_wmSlotHashes;
std::vector<std::string> g_wmSlotLabels;
std::vector<const char*> g_wmSlotPtrs;
std::vector<uint32_t> g_wmPartHashes;
std::vector<std::string> g_wmPartLabels;
std::vector<const char*> g_wmPartPtrs;
int g_wmPartPages = 1;
constexpr int kWmPartsPerPage = 30;
int g_wsTypePages = 1;
constexpr int kWsTypesPerPage = 30;

constexpr uint64_t NC_CHANGE_PLAYER_PED = 0x0AB768C90340657CULL;
constexpr uint64_t NC_GET_PLAYER_INDEX = 0x26A8372BB81C7A4FULL;
constexpr uint64_t NC_GET_ENTITY_MODEL = 0x6DEF2C9A2589560CULL;
constexpr uint64_t NC_GET_CLOSEST_PED = 0x58807E9B3CC54789ULL;
constexpr uint64_t NC_GET_PLAYER_AIM_PED = 0xF47CF152597E83EEULL;
constexpr uint64_t NC_KNOCK_OFF_PED_PROP = 0xC99EA0B790287E95ULL;
constexpr uint64_t NC_GET_STATUS_OF_SAVEGAME_OPERATION = 0x086AC7EAE4F9A5D4ULL;
constexpr uint64_t NC_DELETE_ENTITY = 0x42E65B68B32C7387ULL;
constexpr uint64_t NC_SET_ENTITY_AS_MISSION = 0xF7D1A79123E63D77ULL;
constexpr uint64_t NC_SET_VISIBLE = 0x37B27ED0E86B4B03ULL;
constexpr uint64_t NC_SET_COLLISION = 0xF6BAC47309907DF6ULL;
constexpr uint64_t NC_FREEZE_POSITION = 0x294E68AB82610485ULL;
constexpr uint64_t NC_SET_INVINCIBLE = 0x3BD903475A3C78C9ULL;
constexpr uint64_t NC_SET_HEADING = 0xBA3B9AE430D463F9ULL;
constexpr uint64_t NC_SET_COORDS = 0x53E25C7ADC65CCAEULL;

std::string lowerStr(const std::string& s) {
    std::string o = s;
    for (char& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

std::string foldText(const std::string& s) {
    std::string o;
    for (unsigned char c : s) {
        if (c < 128) {
            if (std::isalnum(c)) o += static_cast<char>(std::tolower(c));
        } else {
            o += static_cast<char>(c);
        }
    }
    return o;
}

std::string shortLabel(const std::string& s, size_t maxLen = 40) {
    if (s.size() <= maxLen) return s;
    return s.substr(0, maxLen > 3 ? maxLen - 3 : 0) + "...";
}

void parseRecentClothLine(const char* v, int idx) {
    if (!v || idx < 0 || idx >= kClothRecentMax) return;
    unsigned int key = 0, state = 0;
    int cat = 0, gender = 0, source = 0;
    if (std::sscanf(v, "%8x|%8x|%d|%d|%d", &key, &state, &cat, &gender, &source) < 5 || !key) return;
    const char* p = v;
    int bars = 0;
    while (*p && bars < 5) {
        if (*p == '|') ++bars;
        ++p;
    }
    std::string nm = bars == 5 ? std::string(p) : std::string();
    while (!nm.empty() && (nm.back() == '\r' || nm.back() == '\n' || nm.back() == ' ')) nm.pop_back();
    if (nm.empty()) {
        char b[16];
        std::snprintf(b, sizeof(b), "%.8X", key);
        nm = b;
    }
    RecentCloth r;
    r.key = key;
    r.state = state;
    r.category = static_cast<uint16_t>(cat >= 0 && cat < 65536 ? cat : 1);
    r.gender = static_cast<uint8_t>(gender);
    r.source = static_cast<uint8_t>(source);
    r.name = nm;
    if (static_cast<size_t>(idx) < g_clothRecent.size()) return;  // keep the file order
    g_clothRecent.push_back(std::move(r));
}

void rebuildClothRecent() {
    g_clothRecentLabels.clear();
    g_clothRecentPtrs.clear();
    for (const RecentCloth& r : g_clothRecent) {
        std::string label = shortLabel(r.name, 34);
        if (r.gender == 1) label += " [M]";
        else if (r.gender == 2) label += " [W]";
        g_clothRecentLabels.push_back(label);
    }
    for (const std::string& s : g_clothRecentLabels) g_clothRecentPtrs.push_back(s.c_str());
    if (g_clothRecentIndex < 0 || g_clothRecentIndex >= static_cast<int>(g_clothRecent.size())) g_clothRecentIndex = 0;
}

void rememberRecentCloth(const CatItem& ci) {
    if (!ci.key) return;
    for (size_t i = 0; i < g_clothRecent.size(); ++i) {
        if (g_clothRecent[i].key == ci.key) {
            g_clothRecent.erase(g_clothRecent.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    RecentCloth r;
    r.key = ci.key;
    r.state = ci.state;
    r.category = ci.category;
    r.gender = ci.gender;
    r.source = ci.source;
    r.name = ci.name;
    g_clothRecent.insert(g_clothRecent.begin(), std::move(r));
    if (g_clothRecent.size() > static_cast<size_t>(kClothRecentMax)) g_clothRecent.resize(kClothRecentMax);
    rebuildClothRecent();
    saveSettings();
}

std::string modelDisplayName(uint64_t key) {
    for (int gi = 0; gi < kPedGroupCount; ++gi)
        for (int mi = 0; mi < kPedGroups[gi].count; ++mi)
            if (kPedGroups[gi].models[mi].key == key) return kPedGroups[gi].models[mi].name;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "0x%016llX", static_cast<unsigned long long>(key));
    return buf;
}

std::string jsonUnescape(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            const char c = s[++i];
            if (c == 'n') o += '\n';
            else if (c == 't') o += '\t';
            else if (c == 'r') o += '\r';
            else if (c == 'u') {
                if (i + 4 < s.size()) i += 4;
                o += '?';
            } else o += c;
        } else {
            o += s[i];
        }
    }
    return o;
}

bool jsonField(const std::string& obj, const char* key, std::string* out) {
    const std::string pat = std::string("\"") + key + "\":";
    size_t p = obj.find(pat);
    if (p == std::string::npos) return false;
    p += pat.size();
    while (p < obj.size() && (obj[p] == ' ' || obj[p] == '\t' || obj[p] == '\n' || obj[p] == '\r')) ++p;
    if (p >= obj.size() || obj[p] != '"') return false;
    ++p;
    std::string raw;
    while (p < obj.size() && obj[p] != '"') {
        if (obj[p] == '\\' && p + 1 < obj.size()) {
            raw += obj[p];
            raw += obj[p + 1];
            p += 2;
        } else {
            raw += obj[p++];
        }
    }
    *out = jsonUnescape(raw);
    return true;
}

void parseClothingJson(const std::string& json) {
    g_catalog.clear();
    size_t i = 0;
    while (i < json.size()) {
        const size_t open = json.find('{', i);
        if (open == std::string::npos) break;
        size_t j = open + 1;
        bool inStr = false, esc = false;
        int depth = 1;
        for (; j < json.size() && depth > 0; ++j) {
            const char c = json[j];
            if (inStr) {
                if (esc) esc = false;
                else if (c == '\\') esc = true;
                else if (c == '"') inStr = false;
            } else {
                if (c == '"') inStr = true;
                else if (c == '{') ++depth;
                else if (c == '}') --depth;
            }
        }
        if (depth != 0) break;
        const std::string obj = json.substr(open, j - open);
        i = j;
        std::string key, id, label, name;
        if (!jsonField(obj, "key", &key)) continue;
        jsonField(obj, "id", &id);
        jsonField(obj, "label", &label);
        jsonField(obj, "name", &name);
        if (key.empty() || key.size() > 8) continue;
        bool hex = true;
        for (char c : key) if (!std::isxdigit(static_cast<unsigned char>(c))) hex = false;
        if (!hex) continue;
        const unsigned long k = std::strtoul(key.c_str(), nullptr, 16);
        if (!k) continue;
        CatItem item;
        item.key = static_cast<uint32_t>(k);
        item.id = id;
        item.name = !name.empty() ? name : (!label.empty() ? label : id);
        if (item.name.empty()) {
            char b[16];
            std::snprintf(b, sizeof(b), "%.8X", item.key);
            item.name = b;
        }
        g_catalog.push_back(std::move(item));
    }
    char dbg[96];
    std::snprintf(dbg, sizeof(dbg), "catalog: %d clothing items loaded", static_cast<int>(g_catalog.size()));
    appendLog(dbg);
}

bool ensureClothingCatalog(bool = false) {
    if (g_catalogLoaded) return true;
    g_catalog.clear();
    g_catalog.reserve(kWardrobeItemCount);
    for (const WardrobeItem& w : kWardrobeItems) {
        CatItem item;
        item.key = w.key;
        item.category = w.category;
        item.gender = w.gender;
        item.id = (w.category > 0 && w.category < kWardrobeCatCount) ? kWardrobeCats[w.category] : "";
        item.name = w.name;
        g_catalog.push_back(std::move(item));
    }
    for (int i = 1; i < kWardrobeCatCount; ++i) {
        if (std::strcmp(kWardrobeCats[i], "Hairstyles") == 0) {
            g_hairCatIndex = i;
            break;
        }
    }
    g_catalogLoaded = true;
    char dbg[96];
    std::snprintf(dbg, sizeof(dbg), "catalog: %d wardrobe items loaded", static_cast<int>(g_catalog.size()));
    appendLog(dbg);
    return true;
}

const CatItem* findCatalogItem(uint32_t key) {
    if (!g_catalogLoaded) return nullptr;
    for (const CatItem& it : g_catalog)
        if (it.key == key) return &it;
    return nullptr;
}

bool gameSavingNow() {
    if (autosaveRunning() == 1) return true;
    return callNative<int>(NC_GET_STATUS_OF_SAVEGAME_OPERATION, 0) == 1 ||
           callNative<int>(NC_GET_STATUS_OF_SAVEGAME_OPERATION, 1) == 1;
}

void parkEntity(Entity e, bool on) {
    if (!game::exists(e)) return;
    callNative<void>(NC_SET_VISIBLE, e, !on);
    callNative<void>(NC_SET_COLLISION, e, !on, !on, false);
    callNative<void>(NC_FREEZE_POSITION, e, on);
    callNative<void>(NC_SET_INVINCIBLE, e, on);
}

void removePedNow(Entity e) {
    if (!game::exists(e)) return;
    Entity ref = e;
    callNative<void>(NC_SET_ENTITY_AS_MISSION, ref, true, true);
    callNative<void>(NC_DELETE_ENTITY, static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&ref)));
    WAIT(0);
    if (game::exists(e)) {
        ref = e;
        callNative<void>(NC_DELETE_ENTITY, static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&ref)));
    }
}

bool switchPlayerTo(Entity e) {
    const int idx = callNative<int>(NC_GET_PLAYER_INDEX);
    const int said = callNative<int>(NC_CHANGE_PLAYER_PED, idx, e, false, true, false);
    for (int i = 0; i < 12 && game::playerPed() != e; ++i) WAIT(0);
    if (game::playerPed() != e) {
        char dbg[128];
        std::snprintf(dbg, sizeof(dbg), "model: CHANGE_PLAYER_PED returned %d & the ped did not change", said);
        appendLog(dbg);
        return false;
    }
    return true;
}

void reapplyPlayerState(Entity ped) {
    if (!game::exists(ped)) return;
    if (g_god) game::setEntityInvincible(ped, true);
    if (g_invisible) game::setEntityVisible(ped, false);
    if (g_freezePlayer) game::setFreezePosition(ped, true);
    if (g_noRagdoll) game::setNoRagdoll(ped, true);
    if (g_neverWanted) game::setNeverWanted(ped, true);
    if (g_policeIgnore) game::setPoliceIgnore(ped, true);
    if (g_everyoneIgnore) game::setEveryoneIgnore(ped, true);
    if (g_noCriticalHits) game::setPedConfigFlag(ped, 209, true);
    if (g_neverDrown) game::setPedConfigFlag(ped, 211, false);
    if (g_oneHitKill) game::setOutgoingDamage(ped, 100.0f);
}

void modelGuardTick() {
    if (!g_haveOwnPed) return;
    if (!game::exists(g_ownPed)) {
        appendLog("model: own character is gone");
        g_haveOwnPed = false;
        g_modelPed = {};
        g_modelKeyNow = 0;
        return;
    }
    const Entity cur = game::playerPed();
    if (!cur.valid()) return;
    if (cur == g_ownPed) {
        g_haveOwnPed = false;
        g_modelPed = {};
        g_modelKeyNow = 0;
        return;
    }
    if (cur != g_modelPed) {
        parkEntity(g_ownPed, false);
        if (game::exists(g_modelPed)) removePedNow(g_modelPed);
        g_haveOwnPed = false;
        g_modelPed = {};
        g_modelKeyNow = 0;
        appendLog("model: the game gave another ped; own character put back in the world");
        return;
    }
    holdGameSaves(1200);
    holdPauseSave(1200, "Project Unknown: change model");
}

bool changeModelTo(uint64_t key, const std::string& label) {
    if (!key) {
        setStatus("No model selected.");
        return false;
    }
    Entity cur = game::playerPed();
    if (!game::exists(cur)) {
        setStatus("No player ped.");
        return false;
    }
    if (game::playerVehicle().valid()) {
        setStatus("Get out of the vehicle first.");
        return false;
    }
    if (g_haveOwnPed && !game::exists(g_ownPed)) {
        g_haveOwnPed = false;
        g_modelPed = {};
        g_modelKeyNow = 0;
    }
    if (g_haveOwnPed && cur != g_modelPed) {
        // The game gave us another ped since the change; forget the stale model state.
        parkEntity(g_ownPed, false);
        g_haveOwnPed = false;
        g_modelPed = {};
        g_modelKeyNow = 0;
    }
    const uint64_t curKey = callNative<uint64_t>(NC_GET_ENTITY_MODEL, cur);
    if (curKey == key) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "You already use %s.", label.c_str());
        setStatus(buf);
        return false;
    }
    holdGameSaves(6000);
    if (gameSavingNow()) {
        setStatus("The game is saving. Try again in a moment.");
        return false;
    }
    const Vector3 at = game::coords(cur);
    const float h = game::heading(cur);
    parkEntity(cur, true);
    Entity e{};
    const bool spawned = spawnPed(key, at, h, &e) != 0 && game::exists(e);
    if (!spawned) {
        parkEntity(cur, false);
        char dbg[160];
        std::snprintf(dbg, sizeof(dbg), "model: game refused %s (0x%016llX)", label.c_str(), static_cast<unsigned long long>(key));
        appendLog(dbg);
        setStatus("The game refused that model.");
        return false;
    }
    if (gameSavingNow()) {
        removePedNow(e);
        parkEntity(cur, false);
        setStatus("The game is saving. Try again in a moment.");
        return false;
    }
    if (!switchPlayerTo(e)) {
        removePedNow(e);
        parkEntity(cur, false);
        setStatus("The game would not switch to that model.");
        return false;
    }
    if (!g_haveOwnPed) {
        g_ownPed = cur;
        g_haveOwnPed = true;
    } else {
        removePedNow(cur);
    }
    g_modelPed = e;
    g_modelKeyNow = key;
    reapplyPlayerState(e);
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "model: now %s (0x%016llX)", label.c_str(), static_cast<unsigned long long>(key));
    appendLog(dbg);
    char buf[160];
    std::snprintf(buf, sizeof(buf), "You are now %s.", label.c_str());
    setStatus(buf);
    return true;
}

void backToOwnCharacter() {
    if (!g_haveOwnPed || !g_modelPed.valid()) {
        setStatus("You are already your own character.");
        return;
    }
    if (!game::exists(g_ownPed)) {
        g_haveOwnPed = false;
        g_modelPed = {};
        g_modelKeyNow = 0;
        setStatus("Your own character is gone. Load a save.");
        return;
    }
    Entity cur = game::playerPed();
    if (game::playerVehicle().valid()) {
        setStatus("Get out of the vehicle first.");
        return;
    }
    const Vector3 at = game::coords(cur);
    const float h = game::heading(cur);
    parkEntity(cur, true);
    callNative<void>(NC_SET_COORDS, g_ownPed, at, false, false, false, 0.0f);
    callNative<void>(NC_SET_HEADING, g_ownPed, h);
    parkEntity(g_ownPed, false);
    if (!switchPlayerTo(g_ownPed)) {
        parkEntity(g_ownPed, true);
        parkEntity(cur, false);
        setStatus("The game would not switch you back.");
        return;
    }
    removePedNow(cur);
    const Entity own = g_ownPed;
    g_haveOwnPed = false;
    g_modelPed = {};
    g_modelKeyNow = 0;
    reapplyPlayerState(own);
    appendLog("model: back to own character");
    setStatus("You are your own character again.");
}

Entity nearestPedLocal() {
    const Entity p = game::playerPed();
    if (!game::exists(p)) return {};
    const int idx = callNative<int>(NC_GET_PLAYER_INDEX);
    alignas(16) Entity aimed{};
    if (callNative<bool>(NC_GET_PLAYER_AIM_PED, idx, static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&aimed))) &&
        game::exists(aimed) && aimed != p)
        return aimed;
    const bool parked = g_haveOwnPed && g_ownPed != p && game::exists(g_ownPed);
    const Vector3 at = game::coords(p);
    Vector3 ownAt = at;
    if (parked) {
        ownAt = game::coords(g_ownPed);
        const Vector3 away{ownAt.x, ownAt.y, ownAt.z - 200.0f, 0.0f};
        callNative<void>(NC_SET_COORDS, g_ownPed, away, false, false, false, 0.0f);
    }
    alignas(16) uint64_t out[2] = {};
    const bool found = callNative<bool>(NC_GET_CLOSEST_PED, at, 30.0f, true, true,
                                        static_cast<uint64_t>(reinterpret_cast<uintptr_t>(out)), false, false, false, false);
    if (parked) callNative<void>(NC_SET_COORDS, g_ownPed, ownAt, false, false, false, 0.0f);
    if (!found) return {};
    const Entity c{out[0], out[1]};
    if (!game::exists(c) || c == p || (parked && c == g_ownPed)) return {};
    return c;
}

void rebuildClothPtrs() {
    g_clothPtrs.clear();
    for (const std::string& s : g_clothLabels) g_clothPtrs.push_back(s.c_str());
}
void rebuildHairPtrs() {
    g_hairPtrs.clear();
    for (const std::string& s : g_hairLabels) g_hairPtrs.push_back(s.c_str());
}
void rebuildSgPtrs() {
    g_sgPtrs.clear();
    for (const std::string& s : g_sgLabels) g_sgPtrs.push_back(s.c_str());
}
void rebuildNpchairPtrs() {
    g_npchairPtrs.clear();
    for (const std::string& s : g_npchairLabels) g_npchairPtrs.push_back(s.c_str());
}

const char* const* pedGroupOptions(int* count) {
    static const char* ptrs[kPedGroupCount];
    static bool ready = false;
    if (!ready) {
        for (int i = 0; i < kPedGroupCount; ++i) ptrs[i] = kPedGroups[i].title;
        ready = true;
    }
    if (count) *count = kPedGroupCount;
    return ptrs;
}

const char* const* pedModelOptions(int* count) {
    static std::vector<const char*> ptrs;
    static int cachedGroup = -1;
    if (g_pedGroupIndex < 0 || g_pedGroupIndex >= kPedGroupCount) g_pedGroupIndex = 0;
    if (cachedGroup != g_pedGroupIndex) {
        ptrs.clear();
        const PedGroup& g = kPedGroups[g_pedGroupIndex];
        for (int i = 0; i < g.count; ++i) ptrs.push_back(g.models[i].name);
        cachedGroup = g_pedGroupIndex;
    }
    if (count) *count = static_cast<int>(ptrs.size());
    return ptrs.data();
}

void rebuildWornList();
void applyClothingSearch(const char* query);
void buildHairList(const std::string& query);
void buildNpcHairList(const std::string& query);
void removeHairPieces(Entity ped);
void applySgSearch(const char* query);
void updateBodyLabels();

const char* const* wornOptions(int* count) {
    if (g_wornPtrs.empty()) rebuildWornList();
    if (count) *count = static_cast<int>(g_wornPtrs.size());
    return g_wornPtrs.data();
}
const char* const* bodyOptions(int* count) {
    static int cachedWho = -1;
    const int w = bodyWho();
    if (g_bodyLabels.empty() || cachedWho != w) {
        updateBodyLabels();
        cachedWho = w;
    }
    if (count) *count = static_cast<int>(g_bodyPtrs.size());
    return g_bodyPtrs.data();
}
const char* const* clothOptions(int* count) {
    if (g_clothPtrs.empty()) {
        if (g_clothCatIndex < 0 || g_clothCatIndex >= kWardrobeCatCount) g_clothCatIndex = 0;
        applyClothingSearch("");
    }
    if (count) *count = static_cast<int>(g_clothPtrs.size());
    return g_clothPtrs.data();
}
const char* const* clothRecentOptions(int* count) {
    if (g_clothRecentPtrs.empty()) {
        static const char* const kEmpty[] = {"(no recent clothes yet)"};
        if (count) *count = 1;
        return kEmpty;
    }
    if (count) *count = static_cast<int>(g_clothRecentPtrs.size());
    return g_clothRecentPtrs.data();
}
const char* const* hairOptions(int* count) {
    if (!g_hairListed) buildHairList("");
    if (count) *count = static_cast<int>(g_hairPtrs.size());
    return g_hairPtrs.data();
}
const char* const* sgOptions(int* count) {
    if (g_sgPtrs.empty()) applySgSearch("");
    if (count) *count = static_cast<int>(g_sgPtrs.size());
    return g_sgPtrs.data();
}
const char* const* npcHairOptions(int* count) {
    if (!g_npchairListed) buildNpcHairList("");
    if (count) *count = static_cast<int>(g_npchairPtrs.size());
    return g_npchairPtrs.data();
}

SnapOutfit snapSave(Entity ped) {
    SnapOutfit s;
    if (!game::exists(ped)) return s;
    VhWornKey keys[160] = {};
    int n = pedWornKeys(ped, keys, 160);
    if (n <= 0) return s;
    if (n > 160) n = 160;
    for (int i = 0; i < n; ++i) {
        if (!keys[i].item) continue;
        SnapPiece p;
        p.item = keys[i].item;
        p.category = keys[i].category;
        p.hasKey = keys[i].hasKey != 0;
        if (p.hasKey) std::memcpy(p.key, keys[i].key, 12);
        s.pieces.push_back(p);
    }
    s.valid = !s.pieces.empty();
    return s;
}

bool snapApply(Entity ped, const SnapOutfit& s) {
    if (!s.valid || !game::exists(ped)) return false;
    auto wanted = [&](uint32_t item, const uint8_t* key, bool* sameKey) {
        for (const SnapPiece& p : s.pieces) {
            if (p.item != item) continue;
            if (sameKey) *sameKey = p.hasKey && std::memcmp(p.key, key, 12) == 0;
            return true;
        }
        return false;
    };
    VhWornKey cur[160] = {};
    int n = pedWornKeys(ped, cur, 160);
    if (n < 0) n = 0;
    if (n > 160) n = 160;
    int removed = 0, put = 0, failed = 0;
    for (int i = 0; i < n; ++i) {
        if (!cur[i].item) continue;
        bool sameKey = false;
        const bool keep = wanted(cur[i].item, cur[i].key, &sameKey) && sameKey;
        if (!keep && pedWornRemove(ped, cur[i].item)) ++removed;
    }
    if (removed > 0) WAIT(0);
    for (const SnapPiece& p : s.pieces) {
        if (!p.hasKey) continue;
        if (game::pedWearsItem(ped, p.item)) continue;
        if (game::wearItemByKey(ped, p.key)) ++put;
        else ++failed;
    }
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "outfit: pieces %d, removed %d, put %d, failed %d",
                  static_cast<int>(s.pieces.size()), removed, put, failed);
    appendLog(dbg);
    if (failed > 0) return false;
    for (const SnapPiece& p : s.pieces) {
        if (p.hasKey && !game::pedWearsItem(ped, p.item)) return false;
    }
    return true;
}

void ensureBackupOutfit(Entity ped) {
    if (g_haveBackupOutfit) return;
    SnapOutfit s = snapSave(ped);
    if (s.valid) {
        g_backupOutfit = std::move(s);
        g_haveBackupOutfit = true;
        appendLog("look: original outfit saved");
    }
}

bool applyFullLook(Entity target, Entity ped) {
    SnapOutfit s = snapSave(target);
    if (!s.valid) {
        appendLog("look: full copy failed");
        return false;
    }
    const bool ok = snapApply(ped, s);
    appendLog(ok ? "look: full copy ok" : "look: full copy failed");
    return ok;
}

int wornBodyGender(Entity ped) {
    VhWornKey keys[16] = {};
    const int n = pedWornKeys(ped, keys, 16);
    for (int i = 0; i < n && i < 16; ++i) {
        if (keys[i].hasKey) return static_cast<int>(keys[i].key[8] >> 4);
    }
    return -1;
}

bool wornHasItem(Entity ped, uint32_t item) {
    VhWornPiece buf[128] = {};
    const int n = pedWorn(ped, buf, 128);
    for (int i = 0; i < n && i < 128; ++i) {
        if (buf[i].item == item) return true;
    }
    return false;
}

const uint32_t kHairPieceCats[] = {0x864B03AEu, 0x7C3689DCu, 0xDCEE8C18u};

bool isHairPieceCat(uint32_t cat) {
    for (uint32_t c : kHairPieceCats)
        if (c == cat) return true;
    return false;
}

void wearCatalogItem(const CatItem& ci, const char* what) {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    ensureBackupOutfit(ped);
    if (game::pedWearsItem(ped, ci.key)) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Already wearing: %s.", shortLabel(ci.name, 50).c_str());
        setStatus(buf);
        return;
    }
    // The game's own key builder makes the 12-byte key for this body. Try the body
    // gender the ped wears now first, then the other one, and the item's own pack then
    // the game's default pack.
    const uint32_t packs[2] = {ci.state ? ci.state : 0x44E21C90u, 0};
    int first = game::bodyGender(ped);
    if (first < 0) first = wornBodyGender(ped);
    if (first < 0) first = ci.gender == 1 ? 1 : (ci.gender == 2 ? 0 : 1);
    if (ci.source == 1 && ci.gender == 1) first = 1;
    else if (ci.source == 1 && ci.gender == 2) first = 0;
    int order[2] = {first, 1 - first};
    uint8_t key[12] = {};
    bool haveKey = false;
    int usedG = first;
    uint32_t usedPack = packs[0];
    for (int gi = 0; gi < 2 && !haveKey; ++gi) {
        for (int pi = 0; pi < 2 && !haveKey; ++pi) {
            if (pi == 1 && packs[1] == packs[0]) continue;
            if (game::buildItemKey(ci.key, static_cast<uint32_t>(order[gi]), packs[pi], key)) {
                haveKey = true;
                usedG = order[gi];
                usedPack = packs[pi];
            }
        }
    }
    if (!haveKey) {
        char dbg[160];
        std::snprintf(dbg, sizeof(dbg), "wear: %s %08X has no key for this body (gender %d)", what, ci.key, first);
        appendLog(dbg);
        setStatus("The game has no such item for your body.");
        return;
    }
    // Take off what the new piece replaces: the same wardrobe category, and other hair
    // for a hair style. The game adds a piece next to what is there.
    const bool hair = ci.category == 32 || (ci.source == 1 && ci.category == 6);
    // Accessories & jewelry share one Save Garage list slot but many game slots (hat, glasses,
    // watch, ring...): take nothing off first, and after the game adds the piece only other
    // pieces of its own worn category come off.
    const bool sgAccessory = ci.source == 1 && (ci.category == 3 || ci.category == 8);
    VhWornPiece worn[128] = {};
    int n = 0;
    if (!sgAccessory) n = pedWorn(ped, worn, 128);
    if (n < 0) n = 0;
    if (n > 128) n = 128;
    int removed = 0;
    for (int i = 0; i < n; ++i) {
        if (!worn[i].item || worn[i].item == ci.key) continue;
        bool same = false;
        if (ci.source == 0) {
            if (const CatItem* old = findCatalogItem(worn[i].item)) same = old->category == ci.category;
        } else {
            for (const SgItem& sg : kSgItems) {
                if (sg.key == worn[i].item) {
                    same = sg.cat == ci.category;
                    break;
                }
            }
        }
        if (hair && isHairPieceCat(worn[i].category)) same = true;
        if (same && pedWornRemove(ped, worn[i].item)) ++removed;
    }
    if (removed > 0) WAIT(0);
    const bool ok = game::wearItemByKey(ped, key);
    int sameCatRemoved = 0;
    if (ok) {
        VhWornKey now[128] = {};
        const int m = pedWornKeys(ped, now, 128);
        uint32_t cat = 0;
        for (int i = 0; i < m && i < 128; ++i) {
            if (now[i].item == ci.key) {
                cat = now[i].category;
                break;
            }
        }
        if (cat) {
            for (int i = 0; i < m && i < 128; ++i) {
                if (now[i].item == ci.key) continue;
                if ((now[i].category == cat || (hair && isHairPieceCat(now[i].category))) && pedWornRemove(ped, now[i].item))
                    ++sameCatRemoved;
            }
        }
    }
    char dbg[220];
    std::snprintf(dbg, sizeof(dbg), "wear: %s %08X key %02X%02X%02X%02X g=%d pack=%08X removed=%d worn=%d sameCatRemoved=%d", what,
                  ci.key, key[8], key[9], key[10], key[11], usedG, usedPack, removed, ok ? 1 : 0, sameCatRemoved);
    appendLog(dbg);
    if (ok) {
        if (std::strcmp(what, "clothing") == 0) rememberRecentCloth(ci);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Put on: %s.", shortLabel(ci.name, 60).c_str());
        setStatus(buf);
        rebuildWornList();
    } else {
        setStatus("The game could not put that item on.");
    }
}

void rebuildWornList() {
    g_worn.clear();
    g_wornLabels.clear();
    g_wornPtrs.clear();
    const Entity ped = game::playerPed();
    int n = 0;
    if (game::exists(ped)) {
        VhWornPiece buf[128];
        n = pedWorn(ped, buf, 128);
        if (n < 0) n = 0;
        if (n > 128) n = 128;
        for (int i = 0; i < n; ++i) {
            if (!buf[i].item) continue;
            WornEntry e;
            e.item = buf[i].item;
            e.category = buf[i].category;
            g_worn.push_back(e);
            const CatItem* name = findCatalogItem(e.item);
            const char* sgName = nullptr;
            if (!name) {
                for (const SgItem& sg : kSgItems) {
                    if (sg.key == e.item) {
                        sgName = sg.name;
                        break;
                    }
                }
            }
            char lbl[128];
            if (name)
                std::snprintf(lbl, sizeof(lbl), "%s [%.8X]", shortLabel(name->name, 34).c_str(), e.category);
            else if (sgName)
                std::snprintf(lbl, sizeof(lbl), "%s [SG %.8X]", shortLabel(sgName, 30).c_str(), e.category);
            else
                std::snprintf(lbl, sizeof(lbl), "Item %.8X [%.8X]", e.item, e.category);
            g_wornLabels.push_back(lbl);
        }
        char dbg[64];
        std::snprintf(dbg, sizeof(dbg), "worn: %d pieces", static_cast<int>(g_worn.size()));
        appendLog(dbg);
    }
    for (const std::string& s : g_wornLabels) g_wornPtrs.push_back(s.c_str());
    if (g_wornIndex >= static_cast<int>(g_worn.size())) g_wornIndex = g_worn.empty() ? 0 : static_cast<int>(g_worn.size()) - 1;
}

void updateBodyLabels() {
    g_bodyLabels.clear();
    const int w = bodyWho();
    for (int i = 0; i < kBodySliderCount; ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof(lbl), "%s: %+.2f", kBodySliders[i].label, g_bodyVal[w][i]);
        g_bodyLabels.push_back(lbl);
    }
    g_bodyPtrs.clear();
    for (const std::string& s : g_bodyLabels) g_bodyPtrs.push_back(s.c_str());
    if (g_bodyIndex < 0 || g_bodyIndex >= kBodySliderCount) g_bodyIndex = 0;
}

// Positive values go to the game's more control, negative values to the less control.
// A slider with no less control takes the value itself (negative lowers it).
bool bodyApplySlider(Entity ped, int i, float v) {
    if (!game::exists(ped) || i < 0 || i >= kBodySliderCount) return false;
    if (v < kBodyMin) v = kBodyMin;
    if (v > kBodyMax) v = kBodyMax;
    const BodySliderDef& d = kBodySliders[i];
    bool ok = true;
    if (d.less) {
        if (d.more) ok = bodymod::setControl(ped, d.more, v > 0.0f ? v : 0.0f) && ok;
        ok = bodymod::setControl(ped, d.less, v < 0.0f ? -v : 0.0f) && ok;
    } else if (d.more) {
        ok = bodymod::setControl(ped, d.more, v) && ok;
    }
    return ok;
}

void actChangeModelSelected() {
    if (g_pedGroupIndex < 0 || g_pedGroupIndex >= kPedGroupCount) g_pedGroupIndex = 0;
    const PedGroup& grp = kPedGroups[g_pedGroupIndex];
    if (grp.count <= 0) return;
    if (g_pedModelIndex < 0 || g_pedModelIndex >= grp.count) g_pedModelIndex = 0;
    const PedModel& m = grp.models[g_pedModelIndex];
    changeModelTo(m.key, m.name);
}

void actBackToOwnCharacter() { backToOwnCharacter(); }

// Put this ped into its own model's look 0 (its default whole look).
void actRepairLook() {
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    setStatus("Putting your own model's look 0 on...");
    std::string why;
    const bool ok = game::wearOwnLook0(ped, &why);
    appendLog(ok ? "look: own look 0 on" : ("look: own look 0 failed (" + why + ")").c_str());
    if (!ok) {
        setStatus("The game did not take the look. See menu.log.");
        return;
    }
    // Write the look as the outfits the game keeps for this character, so the next save holds it.
    const int w = game::storyCharacter(ped);
    appendLog(w == 0 ? "look: repair on Jason" : w == 1 ? "look: repair on Lucia" : "look: repair on another model (not Jason or Lucia)");
    bool kept = false;
    if (w == 0 || w == 1) {
        WAIT(300);
        kept = game::keepLookInSave(ped, w == 0 ? 0x072B3FF4u : 0xD058819Fu, &why);
    }
    appendLog(kept ? "look: repair kept in save" : "look: repair not kept in save");
    setStatus(kept ? "Look 0 is on & kept in the save. Save the game now."
                   : "Look 0 is on, but not kept in the save. See menu.log.");
}

void actRandomModel() {
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned>(GetTickCount64() & 0xffffffffu));
        seeded = true;
    }
    if (g_pedGroupIndex < 0 || g_pedGroupIndex >= kPedGroupCount) g_pedGroupIndex = 0;
    const PedGroup& grp = kPedGroups[g_pedGroupIndex];
    if (grp.count <= 0) return;
    const int idx = std::rand() % grp.count;
    g_pedModelIndex = idx;
    changeModelTo(grp.models[idx].key, grp.models[idx].name);
}

void actModelByName() {
    g_textKind = 3;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type a ped model name, then press Enter.");
}

void changeModelByName(const char* typed) {
    const std::string name = lowerStr(typed ? typed : "");
    if (name.empty()) return;
    const uint64_t key = pu::modelKey(name.c_str());
    if (!key) {
        setStatus("That model name is not valid.");
        return;
    }
    changeModelTo(key, name);
}

void actPlayAsNearestNpc() {
    const Entity t = nearestPedLocal();
    if (!game::exists(t)) {
        setStatus("No one near you. Aim at a person or go closer.");
        return;
    }
    const uint64_t key = callNative<uint64_t>(NC_GET_ENTITY_MODEL, t);
    const std::string name = modelDisplayName(key);
    if (!changeModelTo(key, name)) return;
    Entity ped = game::playerPed();
    const uint32_t id = outfitSave(t);
    if (id) {
        const bool ok = outfitApply(ped, id) != 0;
        outfitRelease(id);
        appendLog(ok ? "model: nearest NPC clothes copied" : "model: nearest NPC clothes failed");
        if (ok) setStatus("You are now that person, with their clothes.");
    }
}

void actSaveCurrentModel() {
    if (g_savedModelSlot < 0 || g_savedModelSlot >= kSavedModelSlotCount) g_savedModelSlot = 0;
    const Entity cur = game::playerPed();
    if (!game::exists(cur)) return;
    const uint64_t key = callNative<uint64_t>(NC_GET_ENTITY_MODEL, cur);
    if (!key) {
        setStatus("Could not read the current model.");
        return;
    }
    const std::string name = modelDisplayName(key);
    g_savedModelKeys[g_savedModelSlot] = key;
    g_savedModelNames[g_savedModelSlot] = name;
    saveSettings();
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Model saved to slot %d: %s.", g_savedModelSlot + 1, name.c_str());
    setStatus(buf);
    appendLog(buf);
}

void actWearSavedModel() {
    if (g_savedModelSlot < 0 || g_savedModelSlot >= kSavedModelSlotCount) g_savedModelSlot = 0;
    if (!g_savedModelKeys[g_savedModelSlot]) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Saved model slot %d is empty.", g_savedModelSlot + 1);
        setStatus(buf);
        return;
    }
    std::string name = g_savedModelNames[g_savedModelSlot];
    if (name.empty()) name = modelDisplayName(g_savedModelKeys[g_savedModelSlot]);
    changeModelTo(g_savedModelKeys[g_savedModelSlot], name);
}

void actSaveOutfitSlot() {
    if (g_outfitSlot < 0 || g_outfitSlot >= kOutfitSlotCount) g_outfitSlot = 0;
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    SnapOutfit s = snapSave(ped);
    if (!s.valid) {
        setStatus("Could not save this outfit.");
        appendLog("outfit: save failed");
        return;
    }
    char buf[96];
    const int count = static_cast<int>(s.pieces.size());
    g_outfitSnaps[g_outfitSlot] = std::move(s);
    std::snprintf(buf, sizeof(buf), "Outfit saved to %s (%d pieces).", kOutfitSlotNames[g_outfitSlot], count);
    setStatus(buf);
    appendLog(buf);
}

void actWearOutfitSlot() {
    if (g_outfitSlot < 0 || g_outfitSlot >= kOutfitSlotCount) g_outfitSlot = 0;
    if (!g_outfitSnaps[g_outfitSlot].valid) {
        setStatus("That outfit slot is empty. Save an outfit first.");
        return;
    }
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    const bool ok = snapApply(ped, g_outfitSnaps[g_outfitSlot]);
    char dbg[96];
    std::snprintf(dbg, sizeof(dbg), "outfit: wear %s ok=%d", kOutfitSlotNames[g_outfitSlot], ok ? 1 : 0);
    appendLog(dbg);
    setStatus(ok ? "Outfit put on." : "The game could not put on all pieces of that outfit.");
}

void actClearOutfitSlot() {
    if (g_outfitSlot < 0 || g_outfitSlot >= kOutfitSlotCount) g_outfitSlot = 0;
    if (!g_outfitSnaps[g_outfitSlot].valid) {
        setStatus("That outfit slot is already empty.");
        return;
    }
    g_outfitSnaps[g_outfitSlot] = SnapOutfit{};
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s cleared.", kOutfitSlotNames[g_outfitSlot]);
    setStatus(buf);
}

void actSaveLookSlot() {
    if (g_lookSlot < 0 || g_lookSlot >= kLookSlotCount) g_lookSlot = 0;
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    SnapOutfit s = snapSave(ped);
    LookSlot L;
    L.pieces = s.pieces;
    const int w = game::storyCharacter(ped);
    L.charIdx = w;
    const int bw = (w == 0 || w == 1) ? w : bodyWho();
    int bodyCount = 0;
    for (int i = 0; i < kBodySliderCount; ++i) {
        L.bodySet[i] = g_bodySet[bw][i];
        L.bodyVal[i] = g_bodyVal[bw][i];
        if (L.bodySet[i]) ++bodyCount;
    }
    L.jiggle = g_jiggle;
    L.jiggleArea = g_jiggleAreaIndex;
    L.jiggleStrength = g_jiggleStrengthIndex;
    L.valid = !L.pieces.empty() || bodyCount > 0;
    if (!L.valid) {
        setStatus("Nothing to save. Wear something or set a body slider first.");
        return;
    }
    const int pieces = static_cast<int>(L.pieces.size());
    g_lookSlots[g_lookSlot] = std::move(L);
    saveLooks();
    char buf[140];
    std::snprintf(buf, sizeof(buf), "Full look saved to %s (%d pieces, %d body parts).", kLookSlotNames[g_lookSlot], pieces,
                  bodyCount);
    setStatus(buf);
    char dbg[200];
    std::snprintf(dbg, sizeof(dbg), "lookpreset: save %s pieces=%d body=%d char=%d jiggle=%d", kLookSlotNames[g_lookSlot],
                  pieces, bodyCount, w, g_jiggle ? 1 : 0);
    appendLog(dbg);
}

void actWearLookSlot() {
    if (g_lookSlot < 0 || g_lookSlot >= kLookSlotCount) g_lookSlot = 0;
    const LookSlot& L = g_lookSlots[g_lookSlot];
    if (!L.valid) {
        setStatus("That look slot is empty. Save a full look first.");
        return;
    }
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    ensureBackupOutfit(ped);
    bool clothesOk = true;
    if (!L.pieces.empty()) {
        SnapOutfit s;
        s.pieces = L.pieces;
        s.valid = true;
        clothesOk = snapApply(ped, s);
    }
    int bodyApplied = 0;
    const int w = game::storyCharacter(ped);
    if (w == 0 || w == 1) {
        for (int i = 0; i < kBodySliderCount; ++i) {
            const float v = L.bodySet[i] ? L.bodyVal[i] : 0.0f;
            g_bodyVal[w][i] = v;
            g_bodySet[w][i] = 1;
            if (bodyApplySlider(ped, i, v)) ++bodyApplied;
        }
        updateBodyLabels();
    }
    g_jiggle = L.jiggle;
    g_jiggleAreaIndex = L.jiggleArea;
    g_jiggleStrengthIndex = L.jiggleStrength;
    saveSettings();
    rebuildWornList();
    char dbg[200];
    std::snprintf(dbg, sizeof(dbg), "lookpreset: wear %s clothes=%d body=%d/%d jiggle=%d", kLookSlotNames[g_lookSlot],
                  clothesOk ? 1 : 0, bodyApplied, kBodySliderCount, g_jiggle ? 1 : 0);
    appendLog(dbg);
    if (!clothesOk) setStatus("The game could not put on all clothes of that look.");
    else if (w != 0 && w != 1) setStatus("Look put on. Body sliders need Jason or Lucia; jiggle settings are set.");
    else setStatus("Full look put on.");
}

void actClearLookSlot() {
    if (g_lookSlot < 0 || g_lookSlot >= kLookSlotCount) g_lookSlot = 0;
    if (!g_lookSlots[g_lookSlot].valid) {
        setStatus("That look slot is already empty.");
        return;
    }
    g_lookSlots[g_lookSlot] = LookSlot{};
    saveLooks();
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s cleared.", kLookSlotNames[g_lookSlot]);
    setStatus(buf);
    char dbg[96];
    std::snprintf(dbg, sizeof(dbg), "lookpreset: clear %s", kLookSlotNames[g_lookSlot]);
    appendLog(dbg);
}

void actSaveNearestOutfitToSlot() {
    const Entity t = nearestPedLocal();
    if (!game::exists(t)) {
        setStatus("No one near you. Aim at a person or go closer.");
        return;
    }
    if (g_outfitSlot < 0 || g_outfitSlot >= kOutfitSlotCount) g_outfitSlot = 0;
    SnapOutfit s = snapSave(t);
    if (!s.valid) {
        setStatus("Could not save their clothes.");
        return;
    }
    const int count = static_cast<int>(s.pieces.size());
    g_outfitSnaps[g_outfitSlot] = std::move(s);
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Nearest person's clothes saved to %s (%d pieces).", kOutfitSlotNames[g_outfitSlot],
                  count);
    setStatus(buf);
    appendLog(buf);
}

void actWearNearestClothes() {
    const Entity t = nearestPedLocal();
    if (!game::exists(t)) {
        setStatus("No one near you. Aim at a person or go closer.");
        return;
    }
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    SnapOutfit s = snapSave(t);
    if (!s.valid) {
        setStatus("Could not copy their clothes.");
        return;
    }
    const bool ok = snapApply(ped, s);
    appendLog(ok ? "look: nearest clothes ok" : "look: nearest clothes failed");
    setStatus(ok ? "You wear the nearest person's clothes." : "Could not copy their clothes.");
}

void actWearNearestLook() {
    const Entity t = nearestPedLocal();
    if (!game::exists(t)) {
        setStatus("No one near you. Aim at a person or go closer.");
        return;
    }
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    const bool ok = applyFullLook(t, ped);
    setStatus(ok ? "You wear the nearest person's full look." : "Could not copy that look.");
}

void actRestoreOriginalOutfit() {
    if (!g_haveBackupOutfit) {
        setStatus("No backup look yet. It is saved when you first change clothes.");
        return;
    }
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    const bool ok = snapApply(ped, g_backupOutfit);
    appendLog(ok ? "outfit: restore original ok" : "outfit: restore original failed");
    setStatus(ok ? "Your original outfit is back." : "The game could not restore your outfit.");
}

void actRemoveHeadAccessories() {
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    callNative<void>(NC_KNOCK_OFF_PED_PROP, ped, false, true, true, true);
    WAIT(0);
    appendLog("look: knocked off hat, glasses & helmet");
    setStatus("Hat, glasses & helmet removed.");
}

void actRefreshWorn() {
    rebuildWornList();
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Worn pieces: %d.", static_cast<int>(g_worn.size()));
    setStatus(buf);
}

void actRemoveWornPiece() {
    if (g_worn.empty()) rebuildWornList();
    if (g_worn.empty()) {
        setStatus("No worn pieces found.");
        return;
    }
    if (g_wornIndex < 0 || g_wornIndex >= static_cast<int>(g_worn.size())) g_wornIndex = 0;
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    const uint32_t item = g_worn[g_wornIndex].item;
    const uint32_t cat = g_worn[g_wornIndex].category;
    bool ok = pedWornRemove(ped, item) != 0;
    if (!ok && cat) ok = pedWornRemoveCategories(ped, &cat, 1) != 0;
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "worn: remove %08X cat %08X ok=%d", item, cat, ok ? 1 : 0);
    appendLog(dbg);
    rebuildWornList();
    setStatus(ok ? "Selected piece taken off." : "The game could not take off that piece.");
}

void applyClothingSearch(const char* query);

void actListClothing() {
    if (!ensureClothingCatalog()) return;
    applyClothingSearch("");
}

void actSearchClothing() {
    if (!ensureClothingCatalog()) return;
    g_textKind = 4;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of a clothing name, then press Enter.");
}

void applyClothingSearch(const char* query) {
    if (!ensureClothingCatalog()) return;
    const std::string q = foldText(query ? query : "");
    g_clothIndex = 0;
    g_clothResults.clear();
    g_clothLabels.clear();
    g_clothPtrs.clear();
    g_clothQuery = q;
    if (g_clothCatIndex < 0 || g_clothCatIndex >= kWardrobeCatCount) g_clothCatIndex = 0;
    if (g_clothGenderIndex < 0 || g_clothGenderIndex >= kGenderCount) g_clothGenderIndex = 0;
    int total = 0;
    for (const CatItem& ci : g_catalog) {
        if (g_clothCatIndex > 0 && ci.category != g_clothCatIndex) continue;
        if (g_clothGenderIndex > 0 && ci.gender != 0 && ci.gender != g_clothGenderIndex) continue;
        if (!q.empty() && foldText(ci.name + " " + ci.id).find(q) == std::string::npos) continue;
        ++total;
        if (g_clothResults.size() >= 120) continue;
        g_clothResults.push_back(ci);
        std::string label = shortLabel(ci.name, 34);
        if (ci.gender == 1) label += " [M]";
        else if (ci.gender == 2) label += " [W]";
        g_clothLabels.push_back(label);
    }
    rebuildClothPtrs();
    char buf[128];
    if (total == 0) {
        setStatus(q.empty() ? "No clothes in that category & gender." : "No clothes found with that name. Try another word.");
    } else {
        std::snprintf(buf, sizeof(buf), "Clothing matches: %d%s", total, total > 120 ? " (first 120; refine search)" : "");
        setStatus(buf);
    }
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "catalog: clothing '%s' cat=%d gender=%d -> %d", q.c_str(), g_clothCatIndex,
                  g_clothGenderIndex, total);
    appendLog(dbg);
}

void actWearClothResult() {
    if (g_clothIndex < 0 || g_clothIndex >= static_cast<int>(g_clothResults.size())) {
        setStatus("Search clothing by name first.");
        return;
    }
    wearCatalogItem(g_clothResults[g_clothIndex], "clothing");
}

void actWearClothRecent() {
    if (g_clothRecentIndex < 0 || g_clothRecentIndex >= static_cast<int>(g_clothRecent.size())) {
        setStatus("No recent clothes yet. Put on some clothes first.");
        return;
    }
    const RecentCloth& r = g_clothRecent[g_clothRecentIndex];
    CatItem ci;
    ci.key = r.key;
    ci.state = r.state;
    ci.name = r.name;
    ci.category = r.category;
    ci.gender = r.gender;
    ci.source = r.source;
    ci.id = (r.source == 0 && r.category > 0 && r.category < kWardrobeCatCount) ? kWardrobeCats[r.category] : "Save Garage";
    wearCatalogItem(ci, "clothing");
}

int sgCatFilter(int idx) {
    static const int kMap[kSgCatCount] = {-1, 8, 3, 0, 1, 2, 4, 5, 7};
    if (idx < 0 || idx >= kSgCatCount) return -1;
    return kMap[idx];
}

void applySgSearch(const char* query) {
    const std::string q = foldText(query ? query : "");
    g_sgIndex = 0;
    g_sgResults.clear();
    g_sgLabels.clear();
    g_sgPtrs.clear();
    g_sgQuery = q;
    if (g_sgCatIndex < 0 || g_sgCatIndex >= kSgCatCount) g_sgCatIndex = 0;
    if (g_sgGenderIndex < 0 || g_sgGenderIndex >= kGenderCount) g_sgGenderIndex = 0;
    const int cat = sgCatFilter(g_sgCatIndex);
    int total = 0;
    for (const SgItem& sg : kSgItems) {
        if (sg.cat == 6) continue;  // Save Garage hair styles are in the HAIR page
        if (cat >= 0 && sg.cat != cat) continue;
        if (g_sgGenderIndex > 0 && sg.body != 0 && sg.body != g_sgGenderIndex) continue;
        if (!q.empty() && foldText(std::string(sg.name)).find(q) == std::string::npos) continue;
        ++total;
        if (g_sgResults.size() >= 120) continue;
        CatItem ci;
        ci.key = sg.key;
        ci.state = sg.state;
        ci.name = sg.name;
        ci.category = sg.cat;
        ci.gender = sg.body;
        ci.source = 1;
        ci.id = "Save Garage";
        g_sgResults.push_back(std::move(ci));
        std::string label = shortLabel(sg.name, 34);
        if (sg.body == 1) label += " [M]";
        else if (sg.body == 2) label += " [W]";
        g_sgLabels.push_back(label);
    }
    rebuildSgPtrs();
    char buf[128];
    if (total == 0) {
        setStatus(q.empty() ? "No Save Garage items in that slot & body."
                            : "No Save Garage items found with that name. Try another word.");
    } else {
        std::snprintf(buf, sizeof(buf), "Save Garage matches: %d%s", total, total > 120 ? " (first 120; refine search)" : "");
        setStatus(buf);
    }
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "savegarage: '%s' slot=%d body=%d -> %d", q.c_str(), g_sgCatIndex, g_sgGenderIndex,
                  total);
    appendLog(dbg);
}

void actListSgClothes() { applySgSearch(""); }

void actSearchSgClothes() {
    g_textKind = 6;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of a Save Garage item name, then press Enter.");
}

void actWearSgResult() {
    if (g_sgIndex < 0 || g_sgIndex >= static_cast<int>(g_sgResults.size())) {
        setStatus("List or search NPC clothes first.");
        return;
    }
    wearCatalogItem(g_sgResults[g_sgIndex], "savegarage");
}

void buildHairList(const std::string& query) {
    if (!ensureClothingCatalog()) return;
    g_hairIndex = 0;
    g_hairList.clear();
    g_hairLabels.clear();
    g_hairPtrs.clear();
    g_hairQuery = query;
    g_hairListed = true;
    if (g_hairGenderIndex < 0 || g_hairGenderIndex >= kGenderCount) g_hairGenderIndex = 0;
    if (g_hairCatIndex <= 0) g_hairCatIndex = 32;
    int total = 0;
    for (const CatItem& ci : g_catalog) {
        if (ci.category != g_hairCatIndex) continue;
        if (g_hairGenderIndex > 0 && ci.gender != 0 && ci.gender != g_hairGenderIndex) continue;
        if (!query.empty() && foldText(ci.name).find(query) == std::string::npos) continue;
        ++total;
        g_hairList.push_back(ci);
        std::string label = shortLabel(ci.name, 34);
        if (ci.gender == 1) label += " [M]";
        else if (ci.gender == 2) label += " [W]";
        g_hairLabels.push_back(label);
    }
    for (const SgItem& sg : kSgItems) {
        if (sg.cat != 6) continue;
        if (g_hairGenderIndex > 0 && sg.body != 0 && sg.body != g_hairGenderIndex) continue;
        if (!query.empty() && foldText(std::string(sg.name)).find(query) == std::string::npos) continue;
        ++total;
        CatItem ci;
        ci.key = sg.key;
        ci.state = sg.state;
        ci.name = sg.name;
        ci.category = 44;
        ci.gender = sg.body;
        ci.source = 1;
        ci.id = "Save Garage";
        g_hairList.push_back(std::move(ci));
        std::string label = shortLabel(sg.name, 28);
        label += " [SG]";
        if (sg.body == 1) label += " [M]";
        else if (sg.body == 2) label += " [W]";
        g_hairLabels.push_back(label);
    }
    rebuildHairPtrs();
    char buf[128];
    if (total == 0) {
        if (query.empty()) setStatus("No hair styles for that gender. Try Gender: All.");
        else setStatus("No hair styles found with that name. Try another word.");
    } else {
        std::snprintf(buf, sizeof(buf), "Hair styles: %d.", total);
        setStatus(buf);
    }
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "catalog: hair '%s' gender=%d -> %d", query.c_str(), g_hairGenderIndex, total);
    appendLog(dbg);
}

void actListHair() { buildHairList(""); }

void actSearchHair() {
    if (!ensureClothingCatalog()) return;
    g_textKind = 5;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of a hair style name, then press Enter.");
}

void applyHairSearch(const char* query) { buildHairList(foldText(query ? query : "")); }

void buildNpcHairList(const std::string& rawQuery) {
    const std::string query = foldText(rawQuery);
    g_npchairIndex = 0;
    g_npchairList.clear();
    g_npchairLabels.clear();
    g_npchairPtrs.clear();
    g_npchairQuery = query;
    g_npchairListed = true;
    if (g_npchairGenderIndex < 0 || g_npchairGenderIndex >= kGenderCount) g_npchairGenderIndex = 0;
    int total = 0;
    for (const SgItem& sg : kSgItems) {
        if (sg.cat != 6) continue;
        if (g_npchairGenderIndex > 0 && sg.body != 0 && sg.body != g_npchairGenderIndex) continue;
        if (!query.empty() && foldText(std::string(sg.name)).find(query) == std::string::npos) continue;
        ++total;
        CatItem ci;
        ci.key = sg.key;
        ci.state = sg.state;
        ci.name = sg.name;
        ci.category = 6;
        ci.gender = sg.body;
        ci.source = 1;
        ci.id = "Save Garage";
        g_npchairList.push_back(std::move(ci));
        std::string label = shortLabel(sg.name, 34);
        if (sg.body == 1) label += " [M]";
        else if (sg.body == 2) label += " [W]";
        g_npchairLabels.push_back(label);
    }
    rebuildNpchairPtrs();
    char buf[128];
    if (total == 0) {
        if (query.empty()) setStatus("No NPC hair styles for that body. Try NPC Hair Body: All.");
        else setStatus("No NPC hair styles found with that name. Try another word.");
    } else {
        std::snprintf(buf, sizeof(buf), "NPC hair styles: %d.", total);
        setStatus(buf);
    }
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "savegarage: npc hair '%s' body=%d -> %d", query.c_str(), g_npchairGenderIndex, total);
    appendLog(dbg);
}

void actListNpcHair() { buildNpcHairList(""); }

void actSearchNpcHair() {
    g_textKind = 9;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of an NPC hair name, then press Enter.");
}

void actWearNpcHairResult() {
    if (g_npchairIndex < 0 || g_npchairIndex >= static_cast<int>(g_npchairList.size())) {
        setStatus("List or search NPC hair first.");
        return;
    }
    Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    removeHairPieces(ped);
    WAIT(0);
    wearCatalogItem(g_npchairList[g_npchairIndex], "npchair");
}

void removeHairPieces(Entity ped) {
    VhWornPiece worn[128] = {};
    int n = pedWorn(ped, worn, 128);
    if (n < 0) n = 0;
    if (n > 128) n = 128;
    int removed = 0;
    for (int i = 0; i < n; ++i) {
        if (worn[i].item && isHairPieceCat(worn[i].category) && pedWornRemove(ped, worn[i].item)) ++removed;
    }
    char dbg[64];
    std::snprintf(dbg, sizeof(dbg), "hair: removed %d piece(s)", removed);
    appendLog(dbg);
}

void actWearHairResult() {
    if (g_hairIndex < 0 || g_hairIndex >= static_cast<int>(g_hairList.size())) {
        setStatus("List or search hair styles first.");
        return;
    }
    Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    removeHairPieces(ped);
    WAIT(0);
    wearCatalogItem(g_hairList[g_hairIndex], "hair");
}

void actRemoveHair() {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) return;
    ensureBackupOutfit(ped);
    removeHairPieces(ped);
    WAIT(0);
    setStatus("Hair removed. Use Restore Original Outfit to undo.");
}

void actRefreshBody() {
    updateBodyLabels();
    setStatus("Body sliders ready: 36 parts.");
    appendLog("body: sliders ready");
}

void bodyAdjust(float delta, bool reset) {
    if (g_bodyIndex < 0 || g_bodyIndex >= kBodySliderCount) g_bodyIndex = 0;
    const int i = g_bodyIndex;
    const int w = bodyWho();
    float v = reset ? 0.0f : g_bodyVal[w][i] + delta;
    if (v < kBodyMin) v = kBodyMin;
    if (v > kBodyMax) v = kBodyMax;
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    g_bodyVal[w][i] = v;
    g_bodySet[w][i] = 1;
    const bool ok = bodyApplySlider(ped, i, v);
    updateBodyLabels();
    saveSettings();
    const BodySliderDef& d = kBodySliders[i];
    char dbg[200];
    std::snprintf(dbg, sizeof(dbg), "body: %s (%s) more=%08X less=%08X = %.2f ok=%d controls=%d", d.label,
                  w == 0 ? "Jason" : "Lucia", d.more, d.less, v, ok ? 1 : 0, bodymod::controlCount(ped));
    appendLog(dbg);
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s: %+.2f%s", d.label, v, ok ? "" : " (not set)");
    setStatus(buf);
}

void actBodyPlus() { bodyAdjust(0.10f, false); }
void actBodyMinus() { bodyAdjust(-0.10f, false); }
void actBodyPlusBig() { bodyAdjust(0.25f, false); }
void actBodyMinusBig() { bodyAdjust(-0.25f, false); }
void actBodyReset() { bodyAdjust(0.0f, true); }

void actBodyRestoreAll() {
    const Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    const int w = bodyWho();
    int okCount = 0;
    for (int i = 0; i < kBodySliderCount; ++i) {
        g_bodyVal[w][i] = 0.0f;
        g_bodySet[w][i] = 1;
        if (bodyApplySlider(ped, i, 0.0f)) ++okCount;
    }
    updateBodyLabels();
    saveSettings();
    char buf[96];
    std::snprintf(buf, sizeof(buf), "All body sliders reset for %s (36 parts, %d set).", w == 0 ? "Jason" : "Lucia", okCount);
    appendLog(buf);
    setStatus(buf);
}

// ---- Actions --------------------------------------------------------------
void actHeal() { setStatus(game::healPlayer() ? "Player healed." : "No player ped."); }

void actCleanUp() { setStatus(game::clearPedMarks() ? "Blood & wetness cleaned." : "No player ped."); }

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
    setStatus("Downloading & installing update...");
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
                                                                        : "Get in a car & set a waypoint.");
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

void actLinkSaveGarage() {
    openUrl(L"https://github.com/NotHGM/save-garage");
    setStatus("Opening Save Garage on GitHub.");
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
    else setStatus("Stand on foot & wait for the dash to recharge.");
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

void actUndoTeleport() {
    float d = 0.0f;
    if (!game::undoTeleport(&d)) {
        setStatus("No teleport to undo.");
        return;
    }
    char buf[96];
    if (d < 1000.0f) std::snprintf(buf, sizeof(buf), "Went back %.0f m.", d);
    else std::snprintf(buf, sizeof(buf), "Went back %.1f km.", d / 1000.0f);
    setStatus(buf);
}

void actMoveForward25() { setStatus(game::moveRelative(25.0f, 0.0f, 0.0f) ? "Moved forward 25 m." : "No player."); }

void actMoveBack10() { setStatus(game::moveRelative(-10.0f, 0.0f, 0.0f) ? "Moved back 10 m." : "No player."); }

void actMoveLeft10() { setStatus(game::moveRelative(0.0f, -10.0f, 0.0f) ? "Moved left 10 m." : "No player."); }

void actMoveRight10() { setStatus(game::moveRelative(0.0f, 10.0f, 0.0f) ? "Moved right 10 m." : "No player."); }

void actMoveUp100() { setStatus(game::moveRelative(0.0f, 0.0f, 100.0f) ? "Moved up 100 m." : "No player."); }

void actTeleportPlace() {
    if (g_placeIndex < 0 || g_placeIndex >= kPlaceCount) g_placeIndex = 0;
    const Place& pl = kPlaces[g_placeIndex];
    char buf[128];
    if (game::teleportToGround(pl.x, pl.y)) std::snprintf(buf, sizeof(buf), "Teleported to %s.", pl.name);
    else std::snprintf(buf, sizeof(buf), "No player.");
    setStatus(buf);
}

void actTeleportLastSpawn() {
    if (!game::exists(g_lastSpawn)) {
        setStatus("No spawned car to go to.");
        return;
    }
    const Vector3 p = game::coords(g_lastSpawn);
    setStatus(game::teleportToPos(p) ? "Teleported to your last spawned car." : "No player.");
}

void actDeleteTrains() {
    setStatus(game::deleteAllTrains() ? "All trains removed." : "Delete All Trains is not available.");
}

void actGravityWell() {
    setStatus(game::spawnGravityWell() ? "Gravity well placed 14 m ahead." : "Gravity well is not available.");
}

void actFillPopulation() {
    setStatus(game::fillPopulation() ? "Filled traffic & peds around you."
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
    const float r = kClearRadiusVals[g_clearRadiusIndex];
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Cleared traffic & peds within %s.", kClearRadiusNames[g_clearRadiusIndex]);
    setStatus(game::clearAreaNearPlayer(r) ? buf : "No player.");
}

void actClearPeds() {
    const float r = kClearRadiusVals[g_clearRadiusIndex];
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Cleared peds within %s.", kClearRadiusNames[g_clearRadiusIndex]);
    setStatus(game::clearPedsNearPlayer(r) ? buf : "No player.");
}

void actTimeMorning() {
    game::setClock(7, 0);
    setStatus("Time: 07:00 (morning).");
}

void actTimeNoon() {
    game::setClock(12, 0);
    setStatus("Time: 12:00 (noon).");
}

void actTimeSunset() {
    game::setClock(19, 0);
    setStatus("Time: 19:00 (sunset).");
}

void actTimeMidnight() {
    game::setClock(0, 0);
    setStatus("Time: 00:00 (midnight).");
}

void actNaturalWeather() {
    game::clearWeatherOverride();
    g_freezeWeather = false;
    setStatus("Weather handed back to the game.");
}

void actRevealMap() {
    if (g_revealActive) {
        setStatus("Already revealing the map. Wait a few seconds.");
        return;
    }
    const ULONGLONG now = GetTickCount64();
    if (g_revealAsked == 0 || now > g_revealAsked + 4000) {
        g_revealAsked = now;
        setStatus("Press Reveal Map again to clear all map fog. This cannot be undone.");
        return;
    }
    g_revealAsked = 0;
    if (!game::revealMapStart()) {
        setStatus("Reveal Map is not available on this game.");
        return;
    }
    g_revealActive = true;
    appendLog("world: reveal map start");
    setStatus("Revealing the map...");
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
    g_keepClear = g_pedsFlee = false;
    g_clearRadiusIndex = 2;
    game::revealMapStop();
    g_revealActive = false;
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
    if (g_jiggle) game::jiggleTick(ped, false, g_jiggleAreaIndex, kJiggleStrengthVals[g_jiggleStrengthIndex], 0.0f);
    g_jiggle = false;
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

// ---- Vehicle workshop -----------------------------------------------------
constexpr uint32_t kWsRimsSlot = 0x5FBD8E4Du;
constexpr uint32_t kWsWheelsSlot = 0x975AC445u;
constexpr uint32_t kWsPaintTypeSlot = 0x1B060A0Cu;
constexpr uint32_t kWsPerfUnitSlot = 0x46E7A30Fu;
constexpr uint32_t kWsBodyDamageSlot = 0x11AF89BAu;

struct WsEntry {
    uint32_t hash;
    uint32_t slot;
};

enum { WSA_PAINT = 0, WSA_PERF, WSA_BODY, WSA_WHEELS, WSA_INTERIOR, WSA_LIGHTS, WSA_EXTRA, WSA_COUNT };
constexpr int WSA_ALL = WSA_COUNT;  // the MODS page: every area in one list
static const char* const kWsAreaNames[WSA_COUNT + 1] = {"Paint", "Performance", "Body & Wraps", "Wheels & Tires",
                                                        "Interior", "Lights & Plates", "Extra & Search", "All Mods"};
constexpr int kWsPaintSlotCount = 5;
static const uint32_t kWsPaintSlots[kWsPaintSlotCount] = {0xFDB508CBu, 0x96853611u, 0x5A3D8325u, 0xE2A9482Fu,
                                                          0xCA4430C4u};
static const char* const kWsPaintSlotNames[kWsPaintSlotCount] = {"Primary Paint Colour", "Secondary Paint Colour",
                                                                 "Third Paint Colour", "Fourth Paint Colour",
                                                                 "Fifth Paint Colour"};

enum { WSK_SLOT = 0, WSK_PAINT_SLOT, WSK_PAINT_FINISH };
struct WsType {
    uint32_t hash = 0;
    int kind = WSK_SLOT;
    int paintSlot = 0;
    std::string name;
};

uint64_t g_wsModelKey = 0;
bool g_wsHasModel = false;
bool g_wsExtrasBuilt = false;
std::vector<WsEntry> g_wsModelClass;
std::vector<WsEntry> g_wsExtraClass;
std::vector<WsType> g_wsTypes;
std::vector<std::string> g_wsTypeLabels;
std::vector<const char*> g_wsTypePtrs;
int g_wsTypeIndex = 0;
std::vector<uint32_t> g_wsParts;
std::vector<uint32_t> g_wsPartSrc;  // colour index or finish index for the paint types
std::vector<std::string> g_wsPartLabels;
std::vector<const char*> g_wsPartPtrs;
int g_wsPartIndex = 0;
std::string g_wsQuery;
bool g_wsTypesBuilt = false;
uint64_t g_wsTypesModelKey = 0;
int g_wsTypesArea = -1;
std::vector<uint32_t> g_wsAnyParts;
std::vector<std::string> g_wsAnyLabels;
std::vector<const char*> g_wsAnyPtrs;
int g_wsAnyIndex = 0;
// Paint colours in family groups and part lists in short pages, so no list is long.
int g_wsColourGroup = 0;
int g_wsPartPage = 0;
int g_wsPartPages = 1;

constexpr int kWsPartsPerPage = 30;
static const char* const kWsColourGroups[] = {"All Colours", "Blacks & Darks", "Greys", "Whites",       "Reds",
                                              "Oranges",     "Yellows",       "Greens", "Cyans & Teals", "Blues",
                                              "Purples",     "Pinks",         "Browns"};
constexpr int kWsColourGroupCount = static_cast<int>(sizeof(kWsColourGroups) / sizeof(kWsColourGroups[0]));

void wsRebuildPtrs(std::vector<std::string>& labels, std::vector<const char*>& ptrs) {
    ptrs.clear();
    ptrs.reserve(labels.size());
    for (const std::string& s : labels) ptrs.push_back(s.c_str());
}

const WsPartDef* wsFindPart(uint32_t hash) {
    int lo = 0, hi = kWsPartCount - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (kWsParts[mid].hash == hash) return &kWsParts[mid];
        if (kWsParts[mid].hash < hash) lo = mid + 1;
        else hi = mid - 1;
    }
    return nullptr;
}

const SgPartName* sgFindPart(uint32_t hash) {
    int lo = 0, hi = kSgPartNameCount - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (kSgPartNames[mid].hash == hash) return &kSgPartNames[mid];
        if (kSgPartNames[mid].hash < hash) lo = mid + 1;
        else hi = mid - 1;
    }
    return nullptr;
}

std::string wsPartName(uint32_t hash) {
    if (const SgPartName* sg = sgFindPart(hash)) return sg->name;
    const WsPartDef* p = wsFindPart(hash);
    if (p) return p->name;
    char buf[24];
    std::snprintf(buf, sizeof(buf), "Part %08X", hash);
    return buf;
}

const WsSlotDef* wsFindSlot(uint32_t hash) {
    for (int i = 0; i < kWsSlotCount; ++i) {
        if (kWsSlots[i].hash == hash) return &kWsSlots[i];
    }
    return nullptr;
}

std::string wsSlotLabel(uint32_t hash) {
    const WsSlotDef* s = wsFindSlot(hash);
    return s ? s->name : "Slot";
}

bool wsPaintColourSlot(uint32_t h) {
    for (uint32_t s : kWsPaintSlots)
        if (s == h) return true;
    return false;
}

// Premix and factory paint slots are not offered as part lists.
bool wsPaintSlotSkipped(uint32_t h) {
    switch (h) {
        case 0x6111A819u: case 0x0EE0D415u: case 0xAF7C31ECu: case 0x6B7CD98Du: case 0xFCC27E2Bu:
        case 0x45080836u:
            return true;
        default:
            return false;
    }
}

int wsSlotArea(const WsSlotDef& s) {
    if (std::strcmp(s.group, "Paint & Wraps") == 0) return WSA_PAINT;
    if (std::strcmp(s.group, "Performance") == 0) return WSA_PERF;
    if (std::strcmp(s.group, "Body") == 0) return WSA_BODY;
    if (std::strcmp(s.group, "Wheels & Tires") == 0) return WSA_WHEELS;
    if (std::strcmp(s.group, "Windows & Interior") == 0) return WSA_INTERIOR;
    if (std::strcmp(s.group, "Lights") == 0 || std::strcmp(s.group, "Plates") == 0) return WSA_LIGHTS;
    if (std::strcmp(s.group, "Police & Emergency") == 0 || std::strcmp(s.group, "Advanced") == 0) return WSA_EXTRA;
    return -1;
}

void wsAppendUnique(std::vector<uint32_t>& out, uint32_t h) {
    for (uint32_t x : out) {
        if (x == h) return;
    }
    out.push_back(h);
}

void wsCollectSlotParts(uint32_t slot, std::vector<uint32_t>& out) {
    out.clear();
    for (const WsEntry& e : g_wsModelClass) {
        if (e.slot == slot) out.push_back(e.hash);
    }
    if (slot == kWsRimsSlot) {
        for (int i = 0; i < kWsRimStyleCount; ++i) wsAppendUnique(out, kWsRimStyles[i]);
        return;
    }
    if (slot == kWsPaintTypeSlot) return;
    for (const WsEntry& e : g_wsExtraClass) {
        if (e.slot == slot) wsAppendUnique(out, e.hash);
    }
}

void wsRebuildParts();

void wsInvalidateWorkshop() {
    g_wsTypesBuilt = false;
    g_wsTypesModelKey = 0;
    g_wsTypesArea = -1;
    g_wsTypes.clear();
    g_wsTypeLabels.clear();
    g_wsTypePtrs.clear();
    g_wsParts.clear();
    g_wsPartSrc.clear();
    g_wsPartLabels.clear();
    g_wsPartPtrs.clear();
    g_wsTypeIndex = 0;
    g_wsPartIndex = 0;
    g_wsPartPage = 0;
    g_wsPartPages = 1;
    g_wsTypePage = 0;
    g_wsTypePages = 1;
    g_wsQuery.clear();
}

void wsEnsureExtras() {
    if (g_wsExtrasBuilt) return;
    g_wsExtrasBuilt = true;
    g_wsExtraClass.reserve(kWsExtraPartCount);
    for (int i = 0; i < kWsExtraPartCount; ++i) {
        const uint32_t h = kWsExtraParts[i];
        const uint32_t s = game::vehiclePartSlot(h);
        if (s) g_wsExtraClass.push_back({h, s});
    }
    char buf[96];
    std::snprintf(buf, sizeof(buf), "workshop: extra parts classified %d/%d", static_cast<int>(g_wsExtraClass.size()),
                  kWsExtraPartCount);
    appendLog(buf);
}

void wsEnsureModel() {
    Entity veh = game::playerVehicle();
    if (!game::exists(veh)) {
        if (g_wsHasModel || g_wsModelKey) {
            g_wsHasModel = false;
            g_wsModelKey = 0;
            g_wsModelClass.clear();
            wsInvalidateWorkshop();
        }
        return;
    }
    const uint64_t key = callNative<uint64_t>(NC_GET_ENTITY_MODEL, veh);
    if (g_wsHasModel && key == g_wsModelKey) return;
    g_wsHasModel = true;
    g_wsModelKey = key;
    g_wsModelClass.clear();
    wsEnsureExtras();
    const char* found = nullptr;
    uint32_t refs = 0;
    for (int i = 0; i < kWsModelCount; ++i) {
        if (pu::modelKey(kWsModels[i].model) != key) continue;
        found = kWsModels[i].model;
        const WsModelDef& md = kWsModels[i];
        refs = md.count;
        for (uint32_t j = 0; j < md.count; ++j) {
            const uint32_t h = kWsModelParts[md.start + j];
            const uint32_t s = game::vehiclePartSlot(h);
            if (s) g_wsModelClass.push_back({h, s});
        }
        break;
    }
    wsInvalidateWorkshop();
    char buf[160];
    if (found) {
        std::snprintf(buf, sizeof(buf), "workshop: model %s, %u listed parts, %d classified", found, refs,
                      static_cast<int>(g_wsModelClass.size()));
    } else {
        std::snprintf(buf, sizeof(buf), "workshop: model key %016llX has no listed parts in data",
                      static_cast<unsigned long long>(key));
    }
    appendLog(buf);
}

int wsColourGroupOf(uint32_t rgb) {
    const int r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
    int mx = r > g ? r : g;
    if (b > mx) mx = b;
    int mn = r < g ? r : g;
    if (b < mn) mn = b;
    const float v = mx / 255.0f;
    const float s = mx > 0 ? static_cast<float>(mx - mn) / static_cast<float>(mx) : 0.0f;
    if (v < 0.16f) return 1;
    if (s < 0.12f) return v > 0.78f ? 3 : 2;
    const float d = static_cast<float>(mx - mn);
    float h = 0.0f;
    if (mx == r) h = 60.0f * static_cast<float>(g - b) / d;
    else if (mx == g) h = 60.0f * static_cast<float>(b - r) / d + 120.0f;
    else h = 60.0f * static_cast<float>(r - g) / d + 240.0f;
    if (h < 0.0f) h += 360.0f;
    if (h >= 15.0f && h < 55.0f && v < 0.62f) return 12;  // brown
    if (h < 15.0f || h >= 345.0f) return 4;
    if (h < 45.0f) return 5;
    if (h < 70.0f) return 6;
    if (h < 165.0f) return 7;
    if (h < 200.0f) return 8;
    if (h < 255.0f) return 9;
    if (h < 290.0f) return 10;
    if (h < 345.0f) return 11;
    return 12;
}

void wsRebuildParts() {
    g_wsParts.clear();
    g_wsPartSrc.clear();
    g_wsPartLabels.clear();
    g_wsPartPtrs.clear();
    g_wsPartPages = 1;
    if (g_wsTypeIndex < 0 || g_wsTypeIndex >= static_cast<int>(g_wsTypes.size())) {
        g_wsPartLabels.push_back("(no type selected)");
        wsRebuildPtrs(g_wsPartLabels, g_wsPartPtrs);
        g_wsPartIndex = 0;
        return;
    }
    const WsType t = g_wsTypes[g_wsTypeIndex];
    auto keep = [&](const std::string& name) {
        return g_wsQuery.empty() || foldText(name).find(g_wsQuery) != std::string::npos;
    };
    std::vector<uint32_t> parts, src;
    std::vector<std::string> labels;
    if (t.kind == WSK_PAINT_SLOT) {
        for (int i = 0; i < kSgColourCount; ++i) {
            std::string nm = kSgColourNames[i];
            if (!keep(nm)) continue;
            if (g_wsColourGroup > 0 && wsColourGroupOf(kSgColourRgb[i]) != g_wsColourGroup) continue;
            src.push_back(static_cast<uint32_t>(i));
            labels.push_back(std::move(nm));
        }
        if (labels.empty()) labels.push_back("(no matching colours)");
    } else if (t.kind == WSK_PAINT_FINISH) {
        for (int i = 0; i < kSgFinishCount; ++i) {
            std::string nm = kSgFinishes[i].name;
            if (!keep(nm)) continue;
            src.push_back(static_cast<uint32_t>(i));
            labels.push_back(std::move(nm));
        }
        if (labels.empty()) labels.push_back("(no matching paint types)");
    } else {
        std::vector<uint32_t> all;
        wsCollectSlotParts(t.hash, all);
        for (uint32_t h : all) {
            std::string nm = wsPartName(h);
            if (!keep(nm)) continue;
            parts.push_back(h);
            labels.push_back(std::move(nm));
        }
        if (labels.empty())
            labels.push_back(all.empty() ? "(no parts for this type)" : "(no matches - show all type parts)");
    }
    const int total = t.kind == WSK_SLOT ? static_cast<int>(parts.size()) : static_cast<int>(src.size());
    if (total == 0) {
        g_wsPartLabels = labels;
        wsRebuildPtrs(g_wsPartLabels, g_wsPartPtrs);
        g_wsPartIndex = 0;
        return;
    }
    g_wsPartPages = (total + kWsPartsPerPage - 1) / kWsPartsPerPage;
    if (g_wsPartPage < 0) g_wsPartPage = 0;
    if (g_wsPartPage >= g_wsPartPages) g_wsPartPage = g_wsPartPages - 1;
    const int from = g_wsPartPage * kWsPartsPerPage;
    const int to = from + kWsPartsPerPage < total ? from + kWsPartsPerPage : total;
    for (int i = from; i < to; ++i) {
        if (t.kind == WSK_SLOT) g_wsParts.push_back(parts[i]);
        else g_wsPartSrc.push_back(src[i]);
        g_wsPartLabels.push_back(labels[i]);
    }
    wsRebuildPtrs(g_wsPartLabels, g_wsPartPtrs);
    if (g_wsPartIndex < 0 || g_wsPartIndex >= static_cast<int>(g_wsPartLabels.size())) g_wsPartIndex = 0;
}

void wsRebuildTypes(bool resetSelection) {
    WsType keep;
    const bool hadKeep = !resetSelection && g_wsTypeIndex >= 0 && g_wsTypeIndex < static_cast<int>(g_wsTypes.size());
    if (hadKeep) keep = g_wsTypes[g_wsTypeIndex];
    std::vector<WsType> full;
    std::vector<std::string> fullLabels;
    g_wsTypes.clear();
    g_wsTypeLabels.clear();
    g_wsTypePtrs.clear();
    if (resetSelection) {
        g_wsTypeIndex = 0;
        g_wsPartIndex = 0;
        g_wsPartPage = 0;
        g_wsTypePage = 0;
    }
    if (!g_wsHasModel) {
        g_wsTypeLabels.push_back("(get in a vehicle)");
        wsRebuildPtrs(g_wsTypeLabels, g_wsTypePtrs);
        g_wsTypesBuilt = true;
        g_wsTypesModelKey = g_wsModelKey;
        g_wsTypesArea = g_wsArea;
        g_wsTypePages = 1;
        g_wsTypePage = 0;
        wsRebuildParts();
        return;
    }
    const bool all = g_wsArea == WSA_ALL;
    auto pushType = [&](const WsType& t, const char* label) {
        full.push_back(t);
        fullLabels.push_back(label);
    };
    if (g_wsArea == WSA_PAINT || all) {
        for (int i = 0; i < kWsPaintSlotCount; ++i) {
            WsType t;
            t.kind = WSK_PAINT_SLOT;
            t.paintSlot = i + 1;
            t.name = kWsPaintSlotNames[i];
            char lab[96];
            std::snprintf(lab, sizeof(lab), "%s (%d)", t.name.c_str(), kSgColourCount);
            pushType(t, lab);
        }
        WsType ft;
        ft.kind = WSK_PAINT_FINISH;
        ft.name = "Paint Type (Finish)";
        char fl[96];
        std::snprintf(fl, sizeof(fl), "%s (%d)", ft.name.c_str(), kSgFinishCount);
        pushType(ft, fl);
    }
    for (int i = 0; i < kWsSlotCount; ++i) {
        const WsSlotDef& s = kWsSlots[i];
        if (!all && wsSlotArea(s) != g_wsArea) continue;
        if (wsPaintColourSlot(s.hash) || wsPaintSlotSkipped(s.hash) || s.hash == kWsPaintTypeSlot) continue;
        if ((g_wsArea == WSA_PERF || all) && s.hash == kWsPerfUnitSlot) continue;
        if ((g_wsArea == WSA_BODY || all) && s.hash == kWsBodyDamageSlot) continue;
        if ((g_wsArea == WSA_WHEELS || all) && s.hash == kWsWheelsSlot) continue;
        std::vector<uint32_t> tmp;
        wsCollectSlotParts(s.hash, tmp);
        if (tmp.empty()) continue;
        WsType t;
        t.kind = WSK_SLOT;
        t.hash = s.hash;
        t.name = s.name;
        char buf[160];
        std::snprintf(buf, sizeof(buf), "%s (%d)", s.name, static_cast<int>(tmp.size()));
        pushType(t, buf);
    }
    if (full.empty()) {
        g_wsTypeLabels.push_back("(no types for this car)");
        g_wsTypeIndex = 0;
        g_wsTypePages = 1;
        g_wsTypePage = 0;
        wsRebuildPtrs(g_wsTypeLabels, g_wsTypePtrs);
    } else {
        int selFull = 0;
        if (hadKeep) {
            for (int i = 0; i < static_cast<int>(full.size()); ++i) {
                const WsType& t = full[i];
                if (t.kind != keep.kind) continue;
                if (t.kind == WSK_PAINT_SLOT && t.paintSlot != keep.paintSlot) continue;
                if (t.kind == WSK_SLOT && t.hash != keep.hash) continue;
                selFull = i;
                break;
            }
        }
        g_wsTypePages = 1;
        if (all) {
            g_wsTypePages = (static_cast<int>(full.size()) + kWsTypesPerPage - 1) / kWsTypesPerPage;
            if (g_wsTypePages < 1) g_wsTypePages = 1;
            if (g_wsTypePage < 0) g_wsTypePage = 0;
            if (g_wsTypePage >= g_wsTypePages) g_wsTypePage = g_wsTypePages - 1;
        } else {
            g_wsTypePage = 0;
        }
        const int perPage = all ? kWsTypesPerPage : static_cast<int>(full.size());
        const int from = g_wsTypePage * perPage;
        int to = from + perPage;
        if (to > static_cast<int>(full.size())) to = static_cast<int>(full.size());
        for (int i = from; i < to; ++i) {
            g_wsTypes.push_back(full[i]);
            g_wsTypeLabels.push_back(fullLabels[i]);
        }
        g_wsTypeIndex = 0;
        if (hadKeep && selFull >= from && selFull < to) g_wsTypeIndex = selFull - from;
        wsRebuildPtrs(g_wsTypeLabels, g_wsTypePtrs);
    }
    g_wsTypesBuilt = true;
    g_wsTypesModelKey = g_wsModelKey;
    g_wsTypesArea = g_wsArea;
    wsRebuildParts();
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "workshop: area %s page %d/%d -> %d types", kWsAreaNames[g_wsArea],
                  g_wsTypePage + 1, g_wsTypePages, static_cast<int>(g_wsTypes.size()));
    appendLog(dbg);
}

void wsEnsureWorkshop() {
    wsEnsureModel();
    if (!g_wsTypesBuilt || g_wsTypesModelKey != g_wsModelKey || g_wsTypesArea != g_wsArea) wsRebuildTypes(false);
}

int wsPartCountNow() {
    if (g_wsTypeIndex < 0 || g_wsTypeIndex >= static_cast<int>(g_wsTypes.size())) return 0;
    return g_wsTypes[g_wsTypeIndex].kind == WSK_SLOT ? static_cast<int>(g_wsParts.size())
                                                     : static_cast<int>(g_wsPartSrc.size());
}

const char* const* wsAreaOptions(int* count) {
    if (count) *count = WSA_COUNT;
    return kWsAreaNames;
}

const char* const* wsTypeOptions(int* count) {
    wsEnsureWorkshop();
    if (count) *count = static_cast<int>(g_wsTypePtrs.size());
    return g_wsTypePtrs.data();
}

const char* const* wsPartOptions(int* count) {
    wsEnsureWorkshop();
    if (count) *count = static_cast<int>(g_wsPartPtrs.size());
    return g_wsPartPtrs.data();
}

void wsAreaChanged() {
    if (g_wsArea < 0 || g_wsArea >= WSA_COUNT) g_wsArea = 0;
    wsEnsureModel();
    g_wsPartPage = 0;
    wsRebuildTypes(true);
    char buf[160];
    std::snprintf(buf, sizeof(buf), "Mod area: %s (%d types).", kWsAreaNames[g_wsArea],
                  static_cast<int>(g_wsTypes.size()));
    setStatus(buf);
}

const char* const* wsTypePageOptions(int* count) {
    static std::vector<std::string> labels;
    static std::vector<const char*> ptrs;
    wsEnsureWorkshop();
    labels.clear();
    for (int i = 0; i < g_wsTypePages; ++i) {
        char b[32];
        std::snprintf(b, sizeof(b), "Page %d/%d", i + 1, g_wsTypePages);
        labels.push_back(b);
    }
    wsRebuildPtrs(labels, ptrs);
    if (count) *count = static_cast<int>(ptrs.size());
    return ptrs.data();
}

void wsTypePageChanged() {
    wsEnsureWorkshop();
    if (g_wsTypePages < 1) g_wsTypePages = 1;
    if (g_wsTypePage < 0) g_wsTypePage = 0;
    if (g_wsTypePage >= g_wsTypePages) g_wsTypePage = g_wsTypePages - 1;
    g_wsTypeIndex = 0;
    g_wsPartIndex = 0;
    g_wsPartPage = 0;
    wsRebuildTypes(false);
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Type page %d of %d.", g_wsTypePage + 1, g_wsTypePages);
    setStatus(buf);
}

void wsTypeChanged() {
    wsEnsureWorkshop();
    g_wsQuery.clear();
    g_wsPartIndex = 0;
    g_wsPartPage = 0;
    if (g_wsTypes.empty() || g_wsTypeIndex < 0 || g_wsTypeIndex >= static_cast<int>(g_wsTypes.size())) {
        wsRebuildParts();
        setStatus(g_wsHasModel ? "No type selected." : "Get in a vehicle first.");
        return;
    }
    wsRebuildParts();
    char buf[180];
    std::snprintf(buf, sizeof(buf), "Type: %s (%d options).", g_wsTypes[g_wsTypeIndex].name.c_str(), wsPartCountNow());
    setStatus(buf);
}

void wsPartChanged() {
    wsEnsureWorkshop();
    if (g_wsTypes.empty() || g_wsTypeIndex < 0 || g_wsTypeIndex >= static_cast<int>(g_wsTypes.size())) {
        setStatus("No type selected.");
        return;
    }
    const WsType& t = g_wsTypes[g_wsTypeIndex];
    if (g_wsPartIndex < 0 || g_wsPartIndex >= wsPartCountNow()) {
        setStatus("No option selected.");
        return;
    }
    char buf[180];
    if (t.kind == WSK_PAINT_SLOT) {
        const int ci = static_cast<int>(g_wsPartSrc[g_wsPartIndex]);
        std::snprintf(buf, sizeof(buf), "%s: %s (#%06X).", t.name.c_str(), kSgColourNames[ci], kSgColourRgb[ci]);
    } else if (t.kind == WSK_PAINT_FINISH) {
        const int fi = static_cast<int>(g_wsPartSrc[g_wsPartIndex]);
        std::snprintf(buf, sizeof(buf), "Paint type: %s.", kSgFinishes[fi].name);
    } else {
        const std::string nm = wsPartName(g_wsParts[g_wsPartIndex]);
        std::snprintf(buf, sizeof(buf), "Selected part: %s.", nm.c_str());
    }
    setStatus(buf);
}

void wsApplySelected() {
    wsEnsureWorkshop();
    Entity veh = game::playerVehicle();
    if (!game::exists(veh)) {
        setStatus("Get in a vehicle first.");
        return;
    }
    if (g_wsTypes.empty() || g_wsTypeIndex < 0 || g_wsTypeIndex >= static_cast<int>(g_wsTypes.size())) {
        setStatus("Pick a mod area & type first.");
        return;
    }
    const WsType t = g_wsTypes[g_wsTypeIndex];
    if (g_wsPartIndex < 0 || g_wsPartIndex >= wsPartCountNow()) {
        setStatus(t.kind == WSK_SLOT ? "No part selected." : "No option selected.");
        return;
    }
    char buf[240];
    if (t.kind == WSK_PAINT_SLOT) {
        const int ci = static_cast<int>(g_wsPartSrc[g_wsPartIndex]);
        const uint32_t rgb = kSgColourRgb[ci];
        const bool ok = game::paintVehicle(t.paintSlot, rgb);
        if (ok) std::snprintf(buf, sizeof(buf), "%s: %s (#%06X).", t.name.c_str(), kSgColourNames[ci], rgb);
        else std::snprintf(buf, sizeof(buf), "%s: no vehicle.", t.name.c_str());
        setStatus(buf);
        std::snprintf(buf, sizeof(buf), "workshop: paint slot %d %s rgb=%06X ok=%d", t.paintSlot, kSgColourNames[ci],
                      rgb, ok ? 1 : 0);
        appendLog(buf);
    } else if (t.kind == WSK_PAINT_FINISH) {
        const int fi = static_cast<int>(g_wsPartSrc[g_wsPartIndex]);
        const SgFinishDef& f = kSgFinishes[fi];
        int okCount = 0;
        char parts[128] = "";
        int pos = 0;
        for (int k = 0; k < 3; ++k) {
            const bool ok = game::addPartToVehicle(veh, f.parts[k]);
            if (ok) ++okCount;
            pos += std::snprintf(parts + pos, sizeof(parts) - pos, "%s%08X:%d", k ? " " : "", f.parts[k], ok ? 1 : 0);
        }
        std::snprintf(buf, sizeof(buf), "Paint type: %s (%d/3 layers applied).", f.name, okCount);
        setStatus(buf);
        std::snprintf(buf, sizeof(buf), "workshop: paint type %s (%08X) parts %s ok=%d", f.name, f.item, parts,
                      okCount >= 1 ? 1 : 0);
        appendLog(buf);
    } else {
        const uint32_t part = g_wsParts[g_wsPartIndex];
        const bool ok = game::addPartToVehicle(veh, part);
        const std::string nm = wsPartName(part);
        const std::string slot = wsSlotLabel(t.hash);
        std::snprintf(buf, sizeof(buf), "%s: %s %s.", slot.c_str(), nm.c_str(), ok ? "applied" : "not applied");
        setStatus(buf);
        std::snprintf(buf, sizeof(buf), "workshop: slot %08X %s: %s (%08X) ok=%d", t.hash, slot.c_str(), nm.c_str(),
                      part, ok ? 1 : 0);
        appendLog(buf);
    }
}

void wsRemoveSelected() {
    wsEnsureWorkshop();
    Entity veh = game::playerVehicle();
    if (!game::exists(veh)) {
        setStatus("Get in a vehicle first.");
        return;
    }
    if (g_wsTypes.empty() || g_wsTypeIndex < 0 || g_wsTypeIndex >= static_cast<int>(g_wsTypes.size())) {
        setStatus("No type selected.");
        return;
    }
    const WsType t = g_wsTypes[g_wsTypeIndex];
    if (t.kind == WSK_PAINT_SLOT) {
        setStatus("Pick another colour to change the paint.");
        return;
    }
    if (t.kind == WSK_PAINT_FINISH) {
        setStatus("Pick another paint type to change the finish.");
        return;
    }
    if (t.hash == kWsRimsSlot || t.hash == kWsWheelsSlot) {
        setStatus("Wheels & rims cannot be removed safely.");
        return;
    }
    const std::string slot = wsSlotLabel(t.hash);
    const uint32_t cur = game::vehiclePartInSlot(veh, t.hash);
    char buf[220];
    if (!cur) {
        std::snprintf(buf, sizeof(buf), "%s: slot is already empty.", slot.c_str());
        setStatus(buf);
        return;
    }
    const std::string nm = wsPartName(cur);
    const bool ok = game::removePartFromVehicle(veh, cur);
    std::snprintf(buf, sizeof(buf), "%s: %s %s.", slot.c_str(), nm.c_str(), ok ? "removed" : "not removed");
    setStatus(buf);
    std::snprintf(buf, sizeof(buf), "workshop: remove slot %08X %s: %s (%08X) ok=%d", t.hash, slot.c_str(), nm.c_str(),
                  cur, ok ? 1 : 0);
    appendLog(buf);
}

void wsApplyTypeSearch(const char* query) {
    wsEnsureWorkshop();
    g_wsQuery = foldText(query ? query : "");
    g_wsPartIndex = 0;
    g_wsPartPage = 0;
    wsRebuildParts();
    const char* tname = (g_wsTypeIndex >= 0 && g_wsTypeIndex < static_cast<int>(g_wsTypes.size()))
                            ? g_wsTypes[g_wsTypeIndex].name.c_str()
                            : "Type";
    char buf[200];
    std::snprintf(buf, sizeof(buf), "%s: %d matching option(s).", tname, wsPartCountNow());
    setStatus(buf);
    std::snprintf(buf, sizeof(buf), "workshop: type search '%s' in %s -> %d", query ? query : "", tname,
                  wsPartCountNow());
    appendLog(buf);
}

void actWsTypeSearch() {
    wsEnsureWorkshop();
    g_textKind = 7;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of a name, then press Enter.");
}

void wsShowAllTypeParts() {
    wsEnsureWorkshop();
    g_wsQuery.clear();
    g_wsPartIndex = 0;
    g_wsPartPage = 0;
    wsRebuildParts();
    const char* tname = (g_wsTypeIndex >= 0 && g_wsTypeIndex < static_cast<int>(g_wsTypes.size()))
                            ? g_wsTypes[g_wsTypeIndex].name.c_str()
                            : "Type";
    char buf[180];
    std::snprintf(buf, sizeof(buf), "%s: all %d option(s).", tname, wsPartCountNow());
    setStatus(buf);
}

void actWsAnySearch() {
    g_textKind = 8;
    g_textMode = true;
    g_textLen = 0;
    g_textBuf[0] = '\0';
    setStatus("Type part of any part name (e.g. spoiler), then press Enter.");
}

void wsApplyAnySearch(const char* query) {
    const std::string q = foldText(query ? query : "");
    g_wsAnyParts.clear();
    g_wsAnyLabels.clear();
    g_wsAnyPtrs.clear();
    g_wsAnyIndex = 0;
    constexpr int kAnyMax = 80;
    if (!q.empty()) {
        for (int i = 0; i < kWsPartCount && static_cast<int>(g_wsAnyParts.size()) < kAnyMax; ++i) {
            std::string nm = wsPartName(kWsParts[i].hash);
            if (foldText(nm).find(q) == std::string::npos) continue;
            g_wsAnyParts.push_back(kWsParts[i].hash);
            g_wsAnyLabels.push_back(std::move(nm));
        }
    }
    if (g_wsAnyLabels.empty()) g_wsAnyLabels.push_back("(no matching parts)");
    wsRebuildPtrs(g_wsAnyLabels, g_wsAnyPtrs);
    char buf[180];
    if (g_wsAnyParts.empty()) {
        std::snprintf(buf, sizeof(buf), "No part matches \"%s\".", query ? query : "");
    } else if (static_cast<int>(g_wsAnyParts.size()) >= kAnyMax) {
        std::snprintf(buf, sizeof(buf), "First %d parts match \"%s\". Pick one in Any Part Result.", kAnyMax,
                      query ? query : "");
    } else {
        std::snprintf(buf, sizeof(buf), "%d part(s) match \"%s\".", static_cast<int>(g_wsAnyParts.size()),
                      query ? query : "");
    }
    setStatus(buf);
    std::snprintf(buf, sizeof(buf), "workshop: any search '%s' -> %d", query ? query : "",
                  static_cast<int>(g_wsAnyParts.size()));
    appendLog(buf);
}

const char* const* wsAnyPartOptions(int* count) {
    if (g_wsAnyLabels.empty()) {
        g_wsAnyLabels.push_back("(search a part name first)");
        wsRebuildPtrs(g_wsAnyLabels, g_wsAnyPtrs);
    }
    if (count) *count = static_cast<int>(g_wsAnyPtrs.size());
    return g_wsAnyPtrs.data();
}

void wsApplyAnyPart() {
    Entity veh = game::playerVehicle();
    if (!game::exists(veh)) {
        setStatus("Get in a vehicle first.");
        return;
    }
    if (g_wsAnyParts.empty() || g_wsAnyIndex < 0 || g_wsAnyIndex >= static_cast<int>(g_wsAnyParts.size())) {
        setStatus("Search for a part by name first.");
        return;
    }
    const uint32_t part = g_wsAnyParts[g_wsAnyIndex];
    const uint32_t slot = game::vehiclePartSlot(part);
    const std::string nm = wsPartName(part);
    if (!slot) {
        setStatus("The game did not give a slot for this part.");
        return;
    }
    const std::string sl = wsSlotLabel(slot);
    const bool ok = game::addPartToVehicle(veh, part);
    char buf[240];
    std::snprintf(buf, sizeof(buf), "%s: %s %s.", sl.c_str(), nm.c_str(), ok ? "applied" : "not applied");
    setStatus(buf);
    std::snprintf(buf, sizeof(buf), "workshop: any part slot %08X %s: %s (%08X) ok=%d", slot, sl.c_str(), nm.c_str(),
                  part, ok ? 1 : 0);
    appendLog(buf);
}

const char* const* wsPartPageOptions(int* count) {
    static std::vector<std::string> labels;
    static std::vector<const char*> ptrs;
    wsEnsureWorkshop();
    labels.clear();
    for (int i = 0; i < g_wsPartPages; ++i) {
        char b[32];
        std::snprintf(b, sizeof(b), "Page %d/%d", i + 1, g_wsPartPages);
        labels.push_back(b);
    }
    wsRebuildPtrs(labels, ptrs);
    if (count) *count = static_cast<int>(ptrs.size());
    return ptrs.data();
}

void wsPartPageChanged() {
    wsEnsureWorkshop();
    if (g_wsPartPage < 0) g_wsPartPage = 0;
    if (g_wsPartPage >= g_wsPartPages) g_wsPartPage = g_wsPartPages - 1;
    g_wsPartIndex = 0;
    wsRebuildParts();
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Part page %d of %d.", g_wsPartPage + 1, g_wsPartPages);
    setStatus(buf);
}

void wsColourGroupChanged() {
    if (g_wsColourGroup < 0 || g_wsColourGroup >= kWsColourGroupCount) g_wsColourGroup = 0;
    g_wsPartPage = 0;
    g_wsPartIndex = 0;
    wsRebuildParts();
    char buf[120];
    std::snprintf(buf, sizeof(buf), "Colour group: %s (%d colours).", kWsColourGroups[g_wsColourGroup], wsPartCountNow());
    setStatus(buf);
}

// ---- Weapon loadout -------------------------------------------------------
bool g_wpnBuilt = false;

void wpnApplyFilter() {
    g_wpnList.clear();
    g_wpnLabels.clear();
    g_wpnPtrs.clear();
    if (g_wpnCatIndex < 0 || g_wpnCatIndex > kWpnCatCount) g_wpnCatIndex = 0;
    const int cat = g_wpnCatIndex - 1;
    for (int i = 0; i < kWeaponCount; ++i) {
        if (cat >= 0 && kWeapons[i].cat != cat) continue;
        g_wpnList.push_back(kWeapons[i]);
        g_wpnLabels.push_back(kWeapons[i].name);
    }
    for (const std::string& s : g_wpnLabels) g_wpnPtrs.push_back(s.c_str());
    if (g_wpnIndex < 0 || g_wpnIndex >= static_cast<int>(g_wpnList.size())) g_wpnIndex = 0;
    g_wpnBuilt = true;
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "loadout: category %d -> %d weapons", g_wpnCatIndex,
                  static_cast<int>(g_wpnList.size()));
    appendLog(dbg);
}

const char* const* wpnCatOptions(int* count) {
    static std::vector<const char*> ptrs;
    ptrs.clear();
    ptrs.push_back("All Categories");
    for (int i = 0; i < kWpnCatCount; ++i) ptrs.push_back(kWpnCats[i]);
    if (count) *count = static_cast<int>(ptrs.size());
    return ptrs.data();
}

const char* const* wpnOptions(int* count) {
    if (!g_wpnBuilt) wpnApplyFilter();
    if (count) *count = static_cast<int>(g_wpnPtrs.size());
    return g_wpnPtrs.data();
}

void wpnCatChanged() {
    if (g_wpnCatIndex < 0 || g_wpnCatIndex > kWpnCatCount) g_wpnCatIndex = 0;
    g_wpnIndex = 0;
    g_wpnBuilt = false;
    g_wmSlotIndex = 0;
    g_wmPartIndex = 0;
    g_wmPartPage = 0;
    wpnApplyFilter();
    char buf[160];
    if (g_wpnCatIndex == 0) {
        std::snprintf(buf, sizeof(buf), "Weapon category: All Categories (%d weapons).",
                      static_cast<int>(g_wpnList.size()));
    } else {
        std::snprintf(buf, sizeof(buf), "Weapon category: %s (%d weapons).", kWpnCats[g_wpnCatIndex - 1],
                      static_cast<int>(g_wpnList.size()));
    }
    setStatus(buf);
}

void wpnChanged() {
    if (!g_wpnBuilt) wpnApplyFilter();
    if (g_wpnList.empty()) {
        setStatus("No weapons in this category.");
        return;
    }
    if (g_wpnIndex < 0 || g_wpnIndex >= static_cast<int>(g_wpnList.size())) g_wpnIndex = 0;
    g_wmSlotIndex = 0;
    g_wmPartIndex = 0;
    g_wmPartPage = 0;
    char buf[160];
    std::snprintf(buf, sizeof(buf), "Selected weapon: %s.", g_wpnList[g_wpnIndex].name);
    setStatus(buf);
}

const WeaponDef* wpnSelected() {
    if (!g_wpnBuilt) wpnApplyFilter();
    if (g_wpnList.empty()) return nullptr;
    if (g_wpnIndex < 0 || g_wpnIndex >= static_cast<int>(g_wpnList.size())) g_wpnIndex = 0;
    return &g_wpnList[g_wpnIndex];
}

void actGiveSelectedWeapon() {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    const WeaponDef* w = wpnSelected();
    if (!w) {
        setStatus("No weapon selected.");
        return;
    }
    const bool ok = game::giveWeaponItem(ped, w->hash);
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "loadout: give %s (%08X) ok=%d", w->name, w->hash, ok ? 1 : 0);
    appendLog(dbg);
    if (ok) {
        WAIT(0);
        wmods::ensureBase(ped, w->hash);
        g_wmWeaponAt = 0;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Gave weapon: %s.", w->name);
        setStatus(buf);
    } else {
        setStatus("The game did not give that weapon.");
    }
}

void actGiveSelectedAmmo() {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    const WeaponDef* w = wpnSelected();
    if (!w) {
        setStatus("No weapon selected.");
        return;
    }
    VhAmmo ammo[64] = {};
    int n = pedAmmo(ped, ammo, 64);
    if (n > 64) n = 64;
    int mag = 0;
    for (int i = 0; i < n; ++i) {
        if (ammo[i].weapon == w->hash) {
            mag = ammo[i].magazineSize;
            break;
        }
    }
    if (mag <= 0) {
        setStatus("Give the weapon first.");
        return;
    }
    if (mag > 100000) mag = 100000;
    const bool ok = pedAmmoSet(ped, w->hash, mag, 100000) != 0;
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "loadout: ammo %s (%08X) mag=%d ok=%d", w->name, w->hash, mag, ok ? 1 : 0);
    appendLog(dbg);
    char buf[140];
    if (ok) std::snprintf(buf, sizeof(buf), "Ammo full for %s (%d in magazine).", w->name, mag);
    else std::snprintf(buf, sizeof(buf), "The game did not refill that weapon.");
    setStatus(buf);
}

void wpnGiveList(bool currentCategory) {
    Entity ped = game::playerPed();
    if (!game::exists(ped)) {
        setStatus("No player ped.");
        return;
    }
    const int cat = currentCategory ? g_wpnCatIndex - 1 : -1;
    int gave = 0, total = 0;
    for (int i = 0; i < kWeaponCount; ++i) {
        const WeaponDef& w = kWeapons[i];
        if (cat >= 0) {
            if (w.cat != cat) continue;
        } else {
            const char* c = kWpnCats[w.cat];
            if (std::strcmp(c, "Hidden & Unused") == 0 || std::strcmp(c, "Story & NPC Versions") == 0 ||
                std::strcmp(c, "Gadgets") == 0)
                continue;
        }
        ++total;
        if (game::giveWeaponItem(ped, w.hash)) {
            if (wmods::customizable(w.hash)) wmods::ensureBase(ped, w.hash);
            ++gave;
        }
        if ((total & 3) == 0) WAIT(0);
    }
    g_wmWeaponAt = 0;
    char buf[200];
    if (currentCategory) {
        std::snprintf(buf, sizeof(buf), "Gave %d of %d weapons in this category.", gave, total);
    } else {
        std::snprintf(buf, sizeof(buf), "Full loadout: gave %d of %d weapons (the game keeps what fits your wheel).",
                      gave, total);
    }
    setStatus(buf);
    appendLog(buf);
}

void actGiveCategoryWeapons() {
    if (!g_wpnBuilt) wpnApplyFilter();
    if (g_wpnCatIndex <= 0) {
        wpnGiveList(false);
        return;
    }
    wpnGiveList(true);
}

void actGiveAllWeapons() { wpnGiveList(false); }

static const char* const kWpnStatNames[4] = {"accuracy_spread", "recoil_accuracy_max", "recoil_error_time",
                                             "recoil_recovery_rate"};
static const float kWpnLaserVals[4] = {0.0f, 0.0f, 0.0f, 100.0f};

void actWpnLaserStats() {
    const WeaponDef* w = wpnSelected();
    if (!w) {
        setStatus("No weapon selected.");
        return;
    }
    int setCount = 0;
    for (int i = 0; i < 4; ++i) {
        if (weaponStatSet(w->hash, kWpnStatNames[i], kWpnLaserVals[i])) ++setCount;
    }
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "loadout: aim stats %s (%08X) set %d/4", w->name, w->hash, setCount);
    appendLog(dbg);
    char buf[160];
    if (setCount > 0) std::snprintf(buf, sizeof(buf), "Laser accuracy set for %s (%d/4 stats).", w->name, setCount);
    else std::snprintf(buf, sizeof(buf), "Aim stats are not available on this game build.");
    setStatus(buf);
}

void actWpnResetStats() {
    const WeaponDef* w = wpnSelected();
    if (!w) {
        setStatus("No weapon selected.");
        return;
    }
    const bool ok = weaponStatClear(w->hash, nullptr) != 0;
    char dbg[128];
    std::snprintf(dbg, sizeof(dbg), "loadout: aim stats reset %s (%08X) ok=%d", w->name, w->hash, ok ? 1 : 0);
    appendLog(dbg);
    char buf[140];
    if (ok) std::snprintf(buf, sizeof(buf), "Aim stats restored for %s.", w->name);
    else std::snprintf(buf, sizeof(buf), "No aim stats to restore for that weapon.");
    setStatus(buf);
}

void actWpnResetAllStats() {
    const bool ok = weaponStatClear(0, nullptr) != 0;
    appendLog(ok ? "loadout: all aim stats restored" : "loadout: no aim stats to restore");
    setStatus(ok ? "All weapon aim stats restored." : "No weapon aim stats to restore.");
}

// ---- Weapon customization -------------------------------------------------
// Only the weapon in your hands and the weapons in your current loadout (what you
// carry) show here. The list is read at most once a second.
const char* wmWeaponName(uint32_t hash) {
    for (int i = 0; i < kWeaponCount; ++i)
        if (kWeapons[i].hash == hash) return kWeapons[i].name;
    return nullptr;
}

void wmRebuildWeapons() {
    const ULONGLONG now = GetTickCount64();
    if (g_wmWeaponAt && now - g_wmWeaponAt < 1000) return;
    g_wmWeaponAt = now;
    const uint32_t prev = (g_wmWeaponIndex >= 0 && g_wmWeaponIndex < static_cast<int>(g_wmWeaponHashes.size()))
                              ? g_wmWeaponHashes[g_wmWeaponIndex]
                              : 0;
    g_wmWeaponHashes.clear();
    g_wmWeaponLabels.clear();
    g_wmWeaponPtrs.clear();
    const Entity ped = game::playerPed();
    if (game::exists(ped)) {
        const uint32_t held = wmods::heldWeapon(ped);
        if (held && wmods::customizable(held)) {
            char b[96];
            const char* nm = wmWeaponName(held);
            if (nm) std::snprintf(b, sizeof(b), "%s (In Hand)", nm);
            else std::snprintf(b, sizeof(b), "%08X (In Hand)", held);
            g_wmWeaponHashes.push_back(held);
            g_wmWeaponLabels.push_back(b);
        }
        for (int i = 0; i < kWeaponCount; ++i) {
            const uint32_t h = kWeapons[i].hash;
            if (h == held || !wmods::customizable(h)) continue;
            if (!game::pedHasWeapon(ped, h)) continue;
            bool seen = false;
            for (size_t k = 0; k < g_wmWeaponHashes.size(); ++k)
                if (g_wmWeaponHashes[k] == h) seen = true;
            if (seen) continue;
            g_wmWeaponHashes.push_back(h);
            g_wmWeaponLabels.push_back(kWeapons[i].name);
        }
    }
    if (g_wmWeaponLabels.empty()) g_wmWeaponLabels.push_back("(hold or carry a weapon with parts)");
    for (size_t i = 0; i < g_wmWeaponLabels.size(); ++i) g_wmWeaponPtrs.push_back(g_wmWeaponLabels[i].c_str());
    g_wmWeaponIndex = 0;
    if (prev)
        for (int i = 0; i < static_cast<int>(g_wmWeaponHashes.size()); ++i)
            if (g_wmWeaponHashes[i] == prev) {
                g_wmWeaponIndex = i;
                break;
            }
}

const char* const* wmWeaponOptions(int* count) {
    wmRebuildWeapons();
    if (count) *count = static_cast<int>(g_wmWeaponPtrs.size());
    return g_wmWeaponPtrs.data();
}

void wmWeaponChanged() {
    if (g_wmWeaponIndex < 0 || g_wmWeaponIndex >= static_cast<int>(g_wmWeaponHashes.size())) g_wmWeaponIndex = 0;
    g_wmSlotIndex = 0;
    g_wmPartIndex = 0;
    g_wmPartPage = 0;
    char buf[160];
    const char* nm = (g_wmWeaponIndex < static_cast<int>(g_wmWeaponLabels.size())) ? g_wmWeaponLabels[g_wmWeaponIndex].c_str() : "none";
    std::snprintf(buf, sizeof(buf), "Customize weapon: %s.", nm);
    setStatus(buf);
}

uint32_t wmWeapon() {
    wmRebuildWeapons();
    if (g_wmWeaponIndex < 0 || g_wmWeaponIndex >= static_cast<int>(g_wmWeaponHashes.size())) return 0;
    return g_wmWeaponHashes[g_wmWeaponIndex];
}

void wmRebuildSlots() {
    g_wmSlotHashes.clear();
    g_wmSlotLabels.clear();
    g_wmSlotPtrs.clear();
    const uint32_t wpn = wmWeapon();
    const int n = wpn ? wmods::slotCount(wpn) : 0;
    for (int i = 0; i < n; ++i) {
        uint32_t slot = 0;
        std::string label;
        if (!wmods::slotAt(wpn, i, &slot, &label)) continue;
        g_wmSlotHashes.push_back(slot);
        g_wmSlotLabels.push_back(label);
    }
    if (g_wmSlotLabels.empty())
        g_wmSlotLabels.push_back(wpn ? "(this weapon has no parts)" : "(pick a weapon)");
    for (const std::string& s : g_wmSlotLabels) g_wmSlotPtrs.push_back(s.c_str());
    if (g_wmSlotIndex < 0 || g_wmSlotIndex >= static_cast<int>(g_wmSlotHashes.size())) g_wmSlotIndex = 0;
}

const char* const* wmSlotOptions(int* count) {
    wmRebuildSlots();
    if (count) *count = static_cast<int>(g_wmSlotPtrs.size());
    return g_wmSlotPtrs.data();
}

int wmPagesNow() {
    const uint32_t wpn = wmWeapon();
    const int pc = wpn && g_wmSlotIndex < wmods::slotCount(wpn) ? wmods::partCount(wpn, g_wmSlotIndex) : 0;
    if (pc <= 0) return 1;
    return (pc + kWmPartsPerPage - 1) / kWmPartsPerPage;
}

void wmRebuildParts() {
    g_wmPartHashes.clear();
    g_wmPartLabels.clear();
    g_wmPartPtrs.clear();
    g_wmPartPages = wmPagesNow();
    if (g_wmPartPage < 0) g_wmPartPage = 0;
    if (g_wmPartPage >= g_wmPartPages) g_wmPartPage = g_wmPartPages - 1;
    const uint32_t wpn = wmWeapon();
    const int pc = wpn && g_wmSlotIndex < wmods::slotCount(wpn) ? wmods::partCount(wpn, g_wmSlotIndex) : 0;
    if (pc <= 0) {
        g_wmPartLabels.push_back(wpn ? "(no parts in this slot)" : "(pick a weapon)");
    } else {
        const int from = g_wmPartPage * kWmPartsPerPage;
        int to = from + kWmPartsPerPage;
        if (to > pc) to = pc;
        for (int i = from; i < to; ++i) {
            uint32_t hash = 0;
            std::string label;
            if (!wmods::partAt(wpn, g_wmSlotIndex, i, &hash, &label)) continue;
            g_wmPartHashes.push_back(hash);
            g_wmPartLabels.push_back(std::move(label));
        }
        if (g_wmPartLabels.empty()) g_wmPartLabels.push_back("(no parts in this slot)");
    }
    for (const std::string& s : g_wmPartLabels) g_wmPartPtrs.push_back(s.c_str());
    if (g_wmPartIndex < 0 || g_wmPartIndex >= static_cast<int>(g_wmPartHashes.size())) g_wmPartIndex = 0;
}

const char* const* wmPartOptions(int* count) {
    wmRebuildParts();
    if (count) *count = static_cast<int>(g_wmPartPtrs.size());
    return g_wmPartPtrs.data();
}

const char* const* wmPartPageOptions(int* count) {
    static std::vector<std::string> labels;
    static std::vector<const char*> ptrs;
    labels.clear();
    ptrs.clear();
    const int pages = wmPagesNow();
    for (int i = 0; i < pages; ++i) {
        char b[32];
        std::snprintf(b, sizeof(b), "Page %d/%d", i + 1, pages);
        labels.push_back(b);
    }
    for (const std::string& s : labels) ptrs.push_back(s.c_str());
    if (count) *count = static_cast<int>(ptrs.size());
    return ptrs.data();
}

void wmResetForWeapon() {
    g_wmSlotIndex = 0;
    g_wmPartIndex = 0;
    g_wmPartPage = 0;
}

bool wmSelectedPart(uint32_t* hash, std::string* label) {
    const uint32_t wpn = wmWeapon();
    if (!wpn || g_wmSlotIndex < 0 || g_wmSlotIndex >= wmods::slotCount(wpn)) return false;
    const int pc = wmods::partCount(wpn, g_wmSlotIndex);
    const int full = g_wmPartPage * kWmPartsPerPage + g_wmPartIndex;
    if (full < 0 || full >= pc) return false;
    return wmods::partAt(wpn, g_wmSlotIndex, full, hash, label);
}

void wmSlotChanged() {
    wmRebuildSlots();
    g_wmPartIndex = 0;
    g_wmPartPage = 0;
    wmRebuildParts();
    char buf[180];
    const std::string label = (g_wmSlotIndex >= 0 && g_wmSlotIndex < static_cast<int>(g_wmSlotLabels.size()))
                                  ? g_wmSlotLabels[g_wmSlotIndex]
                                  : "slot";
    std::snprintf(buf, sizeof(buf), "Part slot: %s", label.c_str());
    setStatus(buf);
}

void wmPartChanged() {
    wmRebuildParts();
    uint32_t hash = 0;
    std::string label;
    if (!wmSelectedPart(&hash, &label)) return;
    char buf[160];
    std::snprintf(buf, sizeof(buf), "Selected part: %s.", label.c_str());
    setStatus(buf);
}

void wmPartPageChanged() {
    g_wmPartPages = wmPagesNow();
    if (g_wmPartPage < 0) g_wmPartPage = 0;
    if (g_wmPartPage >= g_wmPartPages) g_wmPartPage = g_wmPartPages - 1;
    g_wmPartIndex = 0;
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Part page %d of %d.", g_wmPartPage + 1, g_wmPartPages);
    setStatus(buf);
}

const char* wmStopText(const std::string& r) {
    if (r == "inventory") return "Only Jason & Lucia keep weapon parts, & the gun must be in your inventory.";
    if (r == "gun") return "That gun is not in your inventory. Hold it or carry it in your loadout.";
    if (r == "noslot") return "This gun has no slot for that part in its current setup.";
    if (r == "finishset") return "This slot already holds a finish. Take it off first.";
    if (r == "slot") return "The game did not take that part. See menu.log.";
    if (r == "equip") return "The game took the part but did not fit it. See menu.log.";
    return "That part did not go on.";
}

void actWmFit() {
    const uint32_t wpn = wmWeapon();
    if (!wpn) {
        setStatus("No weapon selected.");
        return;
    }
    if (!wmods::customizable(wpn)) {
        setStatus("That weapon has no parts or colours in the list.");
        return;
    }
    uint32_t hash = 0;
    std::string label;
    if (!wmSelectedPart(&hash, &label)) {
        setStatus("Pick a part slot & part first.");
        return;
    }
    std::string how;
    const std::string r = wmods::applySlot(wpn, g_wmSlotIndex, hash, &how);
    char dbg[220];
    std::snprintf(dbg, sizeof(dbg), "wmods: apply %08X (%s) slot %d -> %s (%s)", hash, label.c_str(), g_wmSlotIndex,
                  r.empty() ? "ok" : r.c_str(), how.c_str());
    appendLog(dbg);
    if (r.empty()) {
        char buf[180];
        if (hash) std::snprintf(buf, sizeof(buf), "Fitted: %s.", label.c_str());
        else std::snprintf(buf, sizeof(buf), "Part slot cleared.");
        setStatus(buf);
    } else {
        setStatus(wmStopText(r));
    }
}

void actWmTakeOffSlot() {
    const uint32_t wpn = wmWeapon();
    if (!wpn || !wmods::customizable(wpn)) {
        setStatus("Pick a customizable weapon first.");
        return;
    }
    std::string how;
    const std::string r = wmods::applySlot(wpn, g_wmSlotIndex, 0, &how);
    char dbg[160];
    std::snprintf(dbg, sizeof(dbg), "wmods: take off slot %d -> %s", g_wmSlotIndex, r.empty() ? "ok" : r.c_str());
    appendLog(dbg);
    setStatus(r.empty() ? "Part taken off." : wmStopText(r));
}

void actWmListParts() {
    const uint32_t wpn = wmWeapon();
    if (!wpn) {
        setStatus("No weapon selected.");
        return;
    }
    const std::string s = wmods::listParts(wpn);
    appendLog(("wmods: list " + s).c_str());
    setStatus(s.c_str());
}

void actWmRedraw() {
    const uint32_t wpn = wmWeapon();
    if (!wpn) {
        setStatus("No weapon selected.");
        return;
    }
    wmods::redraw(wpn);
    setStatus("Weapon drawn again with its new parts.");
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
        page.items.push_back(MenuItem::makeAction("Heal Player", actHeal));
        player.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "STEALTH & FOCUS";
        page.items.push_back(MenuItem::makeToggle("Unlimited Focus", &g_focus));
        page.items.push_back(MenuItem::makeAction("Refill Focus", actRefillFocus));
        page.items.push_back(MenuItem::makeToggle("Invisible", &g_invisible));
        page.items.push_back(MenuItem::makeToggle("Freeze Player", &g_freezePlayer));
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

    MenuCategory custom;
    custom.name = "CUSTOMIZATION";
    {
        MenuPage page;
        page.name = "MODEL";
        page.items.push_back(MenuItem::makeDynamicChoice("Ped Group", &g_pedGroupIndex, pedGroupOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Model", &g_pedModelIndex, pedModelOptions));
        page.items.push_back(MenuItem::makeAction("Change to Selected Model", actChangeModelSelected));
        page.items.push_back(MenuItem::makeAction("Back to My Character", actBackToOwnCharacter));
        page.items.push_back(MenuItem::makeAction("Repair Character Look (Own Look 0)", actRepairLook));
        page.items.push_back(MenuItem::makeAction("Random Model (This Group)", actRandomModel));
        page.items.push_back(MenuItem::makeAction("Model by Name...", actModelByName));
        page.items.push_back(MenuItem::makeAction("Play as Nearest NPC", actPlayAsNearestNpc));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "WARDROBE";
        page.items.push_back(MenuItem::makeChoice("Outfit Slot", &g_outfitSlot, kOutfitSlotNames, kOutfitSlotCount));
        page.items.push_back(MenuItem::makeAction("Save Current Outfit to Slot", actSaveOutfitSlot));
        page.items.push_back(MenuItem::makeAction("Wear Outfit from Slot", actWearOutfitSlot));
        page.items.push_back(MenuItem::makeAction("Clear Outfit Slot", actClearOutfitSlot));
        page.items.push_back(MenuItem::makeAction("Save Nearest Clothes to Slot", actSaveNearestOutfitToSlot));
        page.items.push_back(MenuItem::makeAction("Wear Nearest Person's Clothes", actWearNearestClothes));
        page.items.push_back(MenuItem::makeAction("Restore Original Outfit", actRestoreOriginalOutfit));
        page.items.push_back(MenuItem::makeDynamicChoice("Recent Clothing", &g_clothRecentIndex, clothRecentOptions));
        page.items.push_back(MenuItem::makeAction("Wear Selected Recent Clothing", actWearClothRecent));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "FULL LOOKS";
        page.items.push_back(MenuItem::makeChoice("Look Slot", &g_lookSlot, kLookSlotNames, kLookSlotCount));
        page.items.push_back(MenuItem::makeAction("Save Full Look to Slot", actSaveLookSlot));
        page.items.push_back(MenuItem::makeAction("Wear Full Look from Slot", actWearLookSlot));
        page.items.push_back(MenuItem::makeAction("Clear Look Slot", actClearLookSlot));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "WORN PIECES";
        page.items.push_back(MenuItem::makeAction("Remove Hat, Glasses, Helmet", actRemoveHeadAccessories));
        page.items.push_back(MenuItem::makeAction("Refresh Worn Pieces", actRefreshWorn));
        page.items.push_back(MenuItem::makeDynamicChoice("Worn Piece", &g_wornIndex, wornOptions));
        page.items.push_back(MenuItem::makeAction("Take Off Selected Worn Piece", actRemoveWornPiece));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "SAVED MODELS";
        page.items.push_back(MenuItem::makeChoice("Saved Model Slot", &g_savedModelSlot, kSavedSlotNames, kSavedModelSlotCount));
        page.items.push_back(MenuItem::makeAction("Save Current Model to Slot", actSaveCurrentModel));
        page.items.push_back(MenuItem::makeAction("Wear Model from Slot", actWearSavedModel));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "CLOTHING";
        page.items.push_back(MenuItem::makeChoice("Clothing Category", &g_clothCatIndex, kWardrobeCats, kWardrobeCatCount));
        page.items.push_back(MenuItem::makeChoice("Clothing Gender", &g_clothGenderIndex, kGenderNames, kGenderCount));
        page.items.push_back(MenuItem::makeAction("List Clothing in Category", actListClothing));
        page.items.push_back(MenuItem::makeAction("Search Clothing by Name...", actSearchClothing));
        page.items.push_back(MenuItem::makeDynamicChoice("Clothing Match", &g_clothIndex, clothOptions));
        page.items.push_back(MenuItem::makeAction("Wear Selected Clothing", actWearClothResult));
        page.items.push_back(MenuItem::makeDynamicChoice("Recent Clothing", &g_clothRecentIndex, clothRecentOptions));
        page.items.push_back(MenuItem::makeAction("Wear Selected Recent Clothing", actWearClothRecent));
        page.items.push_back(MenuItem::makeAction("Wear Nearest Person's Clothes", actWearNearestClothes));
        page.items.push_back(MenuItem::makeAction("Wear Nearest Person's Full Look", actWearNearestLook));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "NPC CLOTHES";
        page.items.push_back(MenuItem::makeChoice("NPC Slot", &g_sgCatIndex, kSgCatNames, kSgCatCount));
        page.items.push_back(MenuItem::makeChoice("NPC Body", &g_sgGenderIndex, kGenderNames, kGenderCount));
        page.items.push_back(MenuItem::makeAction("List NPC Clothes (Save Garage)", actListSgClothes));
        page.items.push_back(MenuItem::makeAction("Search NPC Clothes...", actSearchSgClothes));
        page.items.push_back(MenuItem::makeDynamicChoice("NPC Item", &g_sgIndex, sgOptions));
        page.items.push_back(MenuItem::makeAction("Wear Selected NPC Item", actWearSgResult));
        page.items.push_back(MenuItem::makeAction("Wear Nearest Person's Full Look", actWearNearestLook));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "HAIR";
        page.items.push_back(MenuItem::makeChoice("Hair Gender", &g_hairGenderIndex, kGenderNames, kGenderCount));
        page.items.push_back(MenuItem::makeAction("List All Hair Styles", actListHair));
        page.items.push_back(MenuItem::makeAction("Search Hair by Name...", actSearchHair));
        page.items.push_back(MenuItem::makeDynamicChoice("Hair Style", &g_hairIndex, hairOptions));
        page.items.push_back(MenuItem::makeAction("Wear Selected Hair Style", actWearHairResult));
        page.items.push_back(MenuItem::makeAction("Remove Hair (Bald)", actRemoveHair));
        page.items.push_back(MenuItem::makeAction("Wear Nearest Person's Hair (Full Look)", actWearNearestLook));
        page.items.push_back(MenuItem::makeAction("Restore Original Outfit", actRestoreOriginalOutfit));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "NPC HAIR";
        page.items.push_back(MenuItem::makeChoice("NPC Hair Body", &g_npchairGenderIndex, kGenderNames, kGenderCount));
        page.items.push_back(MenuItem::makeAction("List NPC Hair", actListNpcHair));
        page.items.push_back(MenuItem::makeAction("Search NPC Hair by Name...", actSearchNpcHair));
        page.items.push_back(MenuItem::makeDynamicChoice("NPC Hair Style", &g_npchairIndex, npcHairOptions));
        page.items.push_back(MenuItem::makeAction("Wear Selected NPC Hair", actWearNpcHairResult));
        page.items.push_back(MenuItem::makeAction("Remove Hair (Bald)", actRemoveHair));
        page.items.push_back(MenuItem::makeAction("Restore Original Outfit", actRestoreOriginalOutfit));
        custom.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "BODY";
        page.items.push_back(MenuItem::makeDynamicChoice("Body Part", &g_bodyIndex, bodyOptions));
        page.items.push_back(MenuItem::makeAction("Increase Selected (+0.10)", actBodyPlus));
        page.items.push_back(MenuItem::makeAction("Decrease Selected (-0.10)", actBodyMinus));
        page.items.push_back(MenuItem::makeAction("Increase Selected (+0.25)", actBodyPlusBig));
        page.items.push_back(MenuItem::makeAction("Decrease Selected (-0.25)", actBodyMinusBig));
        page.items.push_back(MenuItem::makeAction("Reset Selected to 0", actBodyReset));
        page.items.push_back(MenuItem::makeAction("Reset All Body Parts", actBodyRestoreAll));
        page.items.push_back(MenuItem::makeToggle("Jiggle Physics", &g_jiggle));
        page.items.push_back(MenuItem::makeChoice("Jiggle Area", &g_jiggleAreaIndex, kJiggleAreaNames, kJiggleAreaCount));
        page.items.push_back(MenuItem::makeChoice("Jiggle Strength", &g_jiggleStrengthIndex, kJiggleStrengthNames, kJiggleStrengthCount));
        custom.pages.push_back(page);
    }
    g_menu.push_back(custom);

    MenuCategory combat;
    combat.name = "WEAPON & COMBAT";
    {
        MenuPage page;
        page.name = "WEAPONS";
        page.items.push_back(MenuItem::makeToggle("Infinite Ammo", &g_infiniteAmmo));
        page.items.push_back(MenuItem::makeAction("Refill Ammo", actRefillAmmo));
        page.items.push_back(MenuItem::makeToggle("No Recoil", &g_noRecoil));
        page.items.push_back(MenuItem::makeToggle("No Critical Hits", &g_noCriticalHits));
        page.items.push_back(MenuItem::makeToggle("Explosive Ammo", &g_explosiveAmmo));
        page.items.push_back(MenuItem::makeToggle("Fire Ammo", &g_fireAmmo));
        page.items.push_back(MenuItem::makeToggle("One-Hit Kill", &g_oneHitKill));
        combat.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "LOADOUT";
        page.items.push_back(MenuItem::makeDynamicChoice("Weapon Category", &g_wpnCatIndex, wpnCatOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Weapon", &g_wpnIndex, wpnOptions));
        page.items.push_back(MenuItem::makeAction("Give Selected Weapon", actGiveSelectedWeapon));
        page.items.push_back(MenuItem::makeAction("Refill Ammo for Selected Weapon", actGiveSelectedAmmo));
        page.items.push_back(MenuItem::makeAction("Give All Weapons in Category", actGiveCategoryWeapons));
        page.items.push_back(MenuItem::makeAction("Give All Weapons (Full Loadout)", actGiveAllWeapons));
        page.items.push_back(MenuItem::makeAction("Refill All Ammo", actRefillAmmo));
        page.items.push_back(MenuItem::makeAction("Laser Accuracy (Selected Weapon)", actWpnLaserStats));
        page.items.push_back(MenuItem::makeAction("Reset Aim Stats (Selected Weapon)", actWpnResetStats));
        page.items.push_back(MenuItem::makeAction("Reset All Aim Stats", actWpnResetAllStats));
        combat.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "CUSTOMIZE WEAPON";
        page.items.push_back(MenuItem::makeDynamicChoice("Weapon", &g_wmWeaponIndex, wmWeaponOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Part Slot", &g_wmSlotIndex, wmSlotOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Part Page", &g_wmPartPage, wmPartPageOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Part", &g_wmPartIndex, wmPartOptions));
        page.items.push_back(MenuItem::makeAction("Fit Selected Part", actWmFit));
        page.items.push_back(MenuItem::makeAction("Take Off Part in Slot", actWmTakeOffSlot));
        page.items.push_back(MenuItem::makeAction("List Fitted Parts", actWmListParts));
        page.items.push_back(MenuItem::makeAction("Redraw Weapon", actWmRedraw));
        combat.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "WEAPON EFFECTS";
        page.items.push_back(MenuItem::makeToggle("Explosive Punch", &g_explosivePunch));
        page.items.push_back(MenuItem::makeToggle("Explosion Gun", &g_explosionGun));
        page.items.push_back(MenuItem::makeToggle("Lightning Gun", &g_lightningGun));
        page.items.push_back(MenuItem::makeToggle("Teleport Gun", &g_teleportGun));
        combat.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "DEFENSES";
        page.items.push_back(MenuItem::makeToggle("Bulletproof", &g_bulletproof));
        page.items.push_back(MenuItem::makeToggle("Fireproof", &g_fireproof));
        page.items.push_back(MenuItem::makeToggle("Explosionproof", &g_explosionproof));
        page.items.push_back(MenuItem::makeToggle("Meleeproof", &g_meleeproof));
        combat.pages.push_back(page);
    }
    g_menu.push_back(combat);

    MenuCategory vehicle;
    vehicle.name = "VEHICLE";
    {
        MenuPage page;
        page.name = "MODS";
        page.items.push_back(MenuItem::makeChoice("Area", &g_wsArea, kWsAreaNames, WSA_COUNT));
        page.items.push_back(MenuItem::makeDynamicChoice("Type", &g_wsTypeIndex, wsTypeOptions));
        page.items.push_back(MenuItem::makeChoice("Colour Group", &g_wsColourGroup, kWsColourGroups, kWsColourGroupCount));
        page.items.push_back(MenuItem::makeDynamicChoice("Part", &g_wsPartIndex, wsPartOptions));
        page.items.push_back(MenuItem::makeDynamicChoice("Part Page", &g_wsPartPage, wsPartPageOptions));
        page.items.push_back(MenuItem::makeAction("Apply Selected", wsApplySelected));
        page.items.push_back(MenuItem::makeAction("Remove from Type", wsRemoveSelected));
        page.items.push_back(MenuItem::makeAction("Search Type Part by Name...", actWsTypeSearch));
        page.items.push_back(MenuItem::makeAction("Show All Type Parts", wsShowAllTypeParts));
        page.items.push_back(MenuItem::makeAction("Search Any Part by Name...", actWsAnySearch));
        page.items.push_back(MenuItem::makeDynamicChoice("Any Part Result", &g_wsAnyIndex, wsAnyPartOptions));
        page.items.push_back(MenuItem::makeAction("Apply Any Part Result", wsApplyAnyPart));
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
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "PRESETS & RECENT";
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
        page.name = "MAIN";
        page.items.push_back(MenuItem::makeToggle("Vehicle God Mode", &g_vehicleGod));
        page.items.push_back(MenuItem::makeToggle("Auto Repair", &g_autoRepair));
        page.items.push_back(MenuItem::makeToggle("Always Clean", &g_alwaysClean));
        page.items.push_back(MenuItem::makeToggle("Vehicle Invisible", &g_vehicleInvisible));
        page.items.push_back(MenuItem::makeToggle("Bulletproof Tyres", &g_bulletproofTyres));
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
        page.name = "REPAIR & CLEAN";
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
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "STUNTS";
        page.items.push_back(MenuItem::makeAction("Boost Forward", actBoost));
        page.items.push_back(MenuItem::makeAction("Stop Vehicle", actStop));
        page.items.push_back(MenuItem::makeAction("Vehicle Jump", actVJump));
        page.items.push_back(MenuItem::makeChoice("Jump Height", &g_vjumpHeightIndex, kVJumpNames, kVJumpCount));
        vehicle.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "LIGHTS & FX";
        page.items.push_back(MenuItem::makeToggle("Unlimited Nitrous", &g_nitrous));
        page.items.push_back(MenuItem::makeToggle("Rainbow Paint", &g_rainbowPaint));
        page.items.push_back(MenuItem::makeToggle("High Beams", &g_highBeams));
        page.items.push_back(MenuItem::makeToggle("Light Show", &g_lightShow));
        page.items.push_back(MenuItem::makeToggle("Horn Boost (Hold E)", &g_hornBoost));
        page.items.push_back(MenuItem::makeToggle("Police Siren", &g_siren));
        page.items.push_back(MenuItem::makeToggle("Siren Stops Traffic", &g_sirenTraffic));
        vehicle.pages.push_back(page);
    }
    g_menu.push_back(vehicle);

    MenuCategory move;
    move.name = "TELEPORT";
    {
        MenuPage page;
        page.name = "TELEPORT";
        page.items.push_back(MenuItem::makeAction("Teleport to Waypoint", actTeleport));
        page.items.push_back(MenuItem::makeAction("Move Up 3 m", actNudge));
        page.items.push_back(MenuItem::makeAction("Move Forward 6 m", actTeleportForward));
        page.items.push_back(MenuItem::makeAction("Teleport to 4000 m", actTeleportSpace));
        page.items.push_back(MenuItem::makeAction("Teleport to Nearest Road", actTeleportRoad));
        page.items.push_back(MenuItem::makeAction("Bring Last Vehicle", actBringVehicle));
        page.items.push_back(MenuItem::makeAction("Teleport to Aim Point (40 m)", actAimTeleport));
        page.items.push_back(MenuItem::makeAction("Move Up 25 m", actUp25));
        move.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "TELEPORT TOOLS";
        page.items.push_back(MenuItem::makeAction("Undo Last Teleport", actUndoTeleport));
        page.items.push_back(MenuItem::makeAction("Move Forward 25 m", actMoveForward25));
        page.items.push_back(MenuItem::makeAction("Move Back 10 m", actMoveBack10));
        page.items.push_back(MenuItem::makeAction("Move Left 10 m", actMoveLeft10));
        page.items.push_back(MenuItem::makeAction("Move Right 10 m", actMoveRight10));
        page.items.push_back(MenuItem::makeAction("Move Up 100 m", actMoveUp100));
        page.items.push_back(MenuItem::makeAction("Go to Last Spawned Car", actTeleportLastSpawn));
        move.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "PLACES";
        page.items.push_back(MenuItem::makeDynamicChoice("Place", &g_placeIndex, placeNames));
        page.items.push_back(MenuItem::makeAction("Teleport to Place", actTeleportPlace));
        move.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "SAVED POSITIONS";
        page.items.push_back(MenuItem::makeAction("Save Current Position", actSavePos));
        page.items.push_back(MenuItem::makeAction("Go to Saved Position", actGoSavedPos));
        page.items.push_back(MenuItem::makeAction("Save Position 2", actSavePos2));
        page.items.push_back(MenuItem::makeAction("Go to Position 2", actGoSavedPos2));
        move.pages.push_back(page);
    }
    g_menu.push_back(move);

    MenuCategory world;
    world.name = "WORLD";
    {
        MenuPage page;
        page.name = "WEATHER & TIME";
        page.items.push_back(MenuItem::makeChoice("Weather", &g_weatherIndex, kWeatherNames, kWeatherCount));
        page.items.push_back(MenuItem::makeChoice("Time", &g_timeIndex, kTimeNames, kTimeCount));
        page.items.push_back(MenuItem::makeToggle("Freeze Time", &g_freezeTime));
        page.items.push_back(MenuItem::makeToggle("Freeze Weather", &g_freezeWeather));
        page.items.push_back(MenuItem::makeToggle("Slow Motion", &g_slowMotion));
        page.items.push_back(MenuItem::makeAction("Morning (07:00)", actTimeMorning));
        page.items.push_back(MenuItem::makeAction("Noon (12:00)", actTimeNoon));
        page.items.push_back(MenuItem::makeAction("Sunset (19:00)", actTimeSunset));
        page.items.push_back(MenuItem::makeAction("Midnight (00:00)", actTimeMidnight));
        page.items.push_back(MenuItem::makeAction("Natural Weather", actNaturalWeather));
        world.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "ENVIRONMENT";
        page.items.push_back(MenuItem::makeChoice("Clear Radius", &g_clearRadiusIndex, kClearRadiusNames, kClearRadiusCount));
        page.items.push_back(MenuItem::makeToggle("Keep Area Clear", &g_keepClear));
        page.items.push_back(MenuItem::makeToggle("Peds Flee From You", &g_pedsFlee));
        page.items.push_back(MenuItem::makeToggle("No Random Police", &g_noRandomPolice));
        page.items.push_back(MenuItem::makeToggle("Blackout (No City Lights)", &g_blackout));
        page.items.push_back(MenuItem::makeChoice("Gravity", &g_gravityIndex, kGravityNames, kGravityCount));
        page.items.push_back(MenuItem::makeChoice("Traffic Density", &g_trafficIndex, kDensityNames, kDensityCount));
        page.items.push_back(MenuItem::makeChoice("Pedestrians", &g_pedsIndex, kDensityNames, kDensityCount));
        page.items.push_back(MenuItem::makeChoice("Wind", &g_windIndex, kWindNames, kWindCount));
        page.items.push_back(MenuItem::makeChoice("Puddles (Wet Roads)", &g_puddleIndex, kPuddleNames, kPuddleCount));
        page.items.push_back(MenuItem::makeChoice("Ocean Waves", &g_oceanIndex, kOceanNames, kOceanCount));
        world.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "POPULATION & FX";
        page.items.push_back(MenuItem::makeAction("Clear Area (100 m)", actClearArea));
        page.items.push_back(MenuItem::makeAction("Clear Nearby Peds", actClearPeds));
        page.items.push_back(MenuItem::makeAction("Fill Traffic & Peds", actFillPopulation));
        page.items.push_back(MenuItem::makeAction("Delete All Trains", actDeleteTrains));
        page.items.push_back(MenuItem::makeAction("Lightning Strike", actLightning));
        page.items.push_back(MenuItem::makeAction("Reveal Map", actRevealMap));
        page.items.push_back(MenuItem::makeChoice("Screen Effect", &g_screenEffectIndex, kEffectNames, kEffectCount));
        world.pages.push_back(page);
    }
    g_menu.push_back(world);

    MenuCategory system;
    system.name = "SYSTEM";
    {
        MenuPage page;
        page.name = "UI LAYOUT";
        page.items.push_back(MenuItem::makeChoice("Menu Key", &g_menuKeyIndex, kMenuKeyNames, kMenuKeyCount));
        page.items.push_back(MenuItem::makeAction("Reset All Toggles", actResetToggles));
        page.items.push_back(MenuItem::makeAction("Move Up", actUiUp));
        page.items.push_back(MenuItem::makeAction("Move Down", actUiDown));
        page.items.push_back(MenuItem::makeAction("Move Left", actUiLeft));
        page.items.push_back(MenuItem::makeAction("Move Right", actUiRight));
        page.items.push_back(MenuItem::makeAction("Reset Position", actUiResetPos));
        system.pages.push_back(page);
    }
    {
        MenuPage page;
        page.name = "APPEARANCE";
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
        page.name = "PROFILES";
        page.items.push_back(MenuItem::makeChoice("Profile Slot", &g_profileSlot, kProfileNames, kProfileCount));
        page.items.push_back(MenuItem::makeAction("Save Settings to Profile", actSaveProfile));
        page.items.push_back(MenuItem::makeAction("Load Settings from Profile", actLoadProfile));
        page.items.push_back(MenuItem::makeAction("Delete Profile", actDeleteProfile));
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
    credits.items.push_back(MenuItem::makeAction("Save Garage (NotHGM)", actLinkSaveGarage));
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
    timecycleClear();
    if (nativeExists(N_SET_NIGHTVISION)) callNative<void>(N_SET_NIGHTVISION, FALSE);
    g_effectNightActive = false;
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
    // ViceHook holds a game time-cycle look at full strength over the weather
    // until timecycleClear. It returns FALSE when the game has no such look.
    static const char* const kMods[][3] = {
        {nullptr, nullptr, nullptr},
        {"EquipmentNightVision", nullptr, nullptr},
        {"drunk", nullptr, nullptr},
        {"underwater", "uw_tc_mod", nullptr},
    };
    bool okAny = false;
    char used[48] = "none";
    char tried[192] = "";
    int tpos = 0;
    if (idx >= 0 && idx < kEffectCount) {
        for (int i = 0; i < 3; ++i) {
            const char* modName = kMods[idx][i];
            if (!modName) break;
            const uint32_t mod = pu::joaatHash(modName);
            const BOOL ok = timecycleSet(mod, 1.0f);
            if (tpos < static_cast<int>(sizeof(tried)) - 40)
                tpos += std::snprintf(tried + tpos, sizeof(tried) - tpos, " %s=%08X:%d", modName, mod, ok ? 1 : 0);
            if (ok) {
                okAny = true;
                std::snprintf(used, sizeof(used), "%s", modName);
                break;
            }
        }
    }
    if (idx == 1 && okAny) g_effectNightActive = true;
    g_effectApplied = okAny;
    g_effectCheckIndex = idx;
    g_effectCheckAt = GetTickCount64() + 900;
    char msg[320];
    std::snprintf(msg, sizeof(msg), "effect: %s via timecycle %s ok=%d%s", kEffectNames[idx], used, okAny ? 1 : 0, tried);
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
                setStatus("No Recoil on. The weapon in your hands gets less spread & recoil.");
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
            setStatus("Siren Stops Traffic on. Cars ahead will give way & stop.");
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
    } else if (it.toggle == &g_keepClear) {
        setStatus(on ? "Keep Area Clear on. Clears traffic & peds around you every 1.5 s." : "Keep Area Clear off.");
    } else if (it.toggle == &g_pedsFlee) {
        setStatus(on ? "Peds Flee From You on." : "Peds Flee From You off.");
    } else if (it.toggle == &g_jiggle) {
        if (!on) game::jiggleTick(game::playerPed(), false, g_jiggleAreaIndex, kJiggleStrengthVals[g_jiggleStrengthIndex], 0.0f);
        appendLog(on ? "jiggle: on" : "jiggle: off");
        setStatus(on ? "Jiggle Physics on. Breasts & butt wobble as you move." : "Jiggle Physics off.");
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
    if (it.choice == &g_wmWeaponIndex) {
        wmWeaponChanged();
        return;
    }
    if (it.choice == &g_wmSlotIndex) {
        wmSlotChanged();
        return;
    }
    if (it.choice == &g_wmPartPage) {
        wmPartPageChanged();
        return;
    }
    if (it.choice == &g_wmPartIndex) {
        wmPartChanged();
        return;
    }
    if (it.choice == &g_wsTypePage) {
        wsTypePageChanged();
        return;
    }
    if (it.choice == &g_wsPartPage) {
        wsPartPageChanged();
        return;
    }
    if (it.choice == &g_wsColourGroup) {
        wsColourGroupChanged();
        return;
    }
    if (it.choice == &g_wsArea) {
        wsAreaChanged();
        return;
    }
    if (it.choice == &g_wsTypeIndex) {
        wsTypeChanged();
        return;
    }
    if (it.choice == &g_wsPartIndex) {
        wsPartChanged();
        return;
    }
    if (it.choice == &g_wpnCatIndex) {
        wpnCatChanged();
        return;
    }
    if (it.choice == &g_wpnIndex) {
        wpnChanged();
        return;
    }
    if (it.choice == &g_pedGroupIndex) {
        if (g_pedGroupIndex < 0 || g_pedGroupIndex >= kPedGroupCount) g_pedGroupIndex = 0;
        g_pedModelIndex = 0;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Ped group: %s (%d).", kPedGroups[g_pedGroupIndex].title,
                      kPedGroups[g_pedGroupIndex].count);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_pedModelIndex) {
        const PedGroup& grp = kPedGroups[g_pedGroupIndex];
        if (g_pedModelIndex < 0 || g_pedModelIndex >= grp.count) g_pedModelIndex = 0;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Selected model: %s.", grp.models[g_pedModelIndex].name);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_menuKeyIndex) {
        if (g_menuKeyIndex < 0 || g_menuKeyIndex >= kMenuKeyCount) g_menuKeyIndex = 1;
        syncMenuKeyLabel();
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Menu key: %s.", kMenuKeyNames[g_menuKeyIndex]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_profileSlot) {
        if (g_profileSlot < 0 || g_profileSlot >= kProfileCount) g_profileSlot = 0;
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Profile slot: %s.", kProfileNames[g_profileSlot]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_lookSlot) {
        if (g_lookSlot < 0 || g_lookSlot >= kLookSlotCount) g_lookSlot = 0;
        char buf[96];
        if (g_lookSlots[g_lookSlot].valid)
            std::snprintf(buf, sizeof(buf), "%s: %d pieces saved.", kLookSlotNames[g_lookSlot],
                          static_cast<int>(g_lookSlots[g_lookSlot].pieces.size()));
        else
            std::snprintf(buf, sizeof(buf), "Look slot: %s (empty).", kLookSlotNames[g_lookSlot]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_outfitSlot) {
        if (g_outfitSlot < 0 || g_outfitSlot >= kOutfitSlotCount) g_outfitSlot = 0;
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Outfit slot: %s.", kOutfitSlotNames[g_outfitSlot]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_savedModelSlot) {
        if (g_savedModelSlot < 0 || g_savedModelSlot >= kSavedModelSlotCount) g_savedModelSlot = 0;
        char buf[96];
        if (g_savedModelKeys[g_savedModelSlot])
            std::snprintf(buf, sizeof(buf), "Saved model slot: %s.",
                          g_savedModelNames[g_savedModelSlot].empty() ? "saved" : g_savedModelNames[g_savedModelSlot].c_str());
        else
            std::snprintf(buf, sizeof(buf), "Saved model slot %d is empty.", g_savedModelSlot + 1);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_wornIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Worn piece %d of %d.", g_wornIndex + 1, static_cast<int>(g_worn.size()));
        setStatus(buf);
        return;
    }
    if (it.choice == &g_bodyIndex) {
        if (g_bodyIndex < 0 || g_bodyIndex >= kBodySliderCount) g_bodyIndex = 0;
        char buf[96];
        const int w = bodyWho();
        std::snprintf(buf, sizeof(buf), "%s (%s): %+.2f.", kBodySliders[g_bodyIndex].label, w == 0 ? "Jason" : "Lucia",
                      g_bodyVal[w][g_bodyIndex]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_clothCatIndex) {
        if (g_clothCatIndex < 0 || g_clothCatIndex >= kWardrobeCatCount) g_clothCatIndex = 0;
        if (ensureClothingCatalog()) applyClothingSearch(g_clothQuery.c_str());
        return;
    }
    if (it.choice == &g_clothGenderIndex) {
        if (g_clothGenderIndex < 0 || g_clothGenderIndex >= kGenderCount) g_clothGenderIndex = 0;
        if (ensureClothingCatalog()) applyClothingSearch(g_clothQuery.c_str());
        return;
    }
    if (it.choice == &g_clothRecentIndex) {
        if (g_clothRecentIndex < 0 || g_clothRecentIndex >= static_cast<int>(g_clothRecent.size())) g_clothRecentIndex = 0;
        char buf[96];
        if (g_clothRecent.empty())
            std::snprintf(buf, sizeof(buf), "No recent clothes yet.");
        else
            std::snprintf(buf, sizeof(buf), "Recent clothing %d of %d.", g_clothRecentIndex + 1,
                          static_cast<int>(g_clothRecent.size()));
        setStatus(buf);
        return;
    }
    if (it.choice == &g_hairGenderIndex) {
        if (g_hairGenderIndex < 0 || g_hairGenderIndex >= kGenderCount) g_hairGenderIndex = 0;
        if (g_hairListed && ensureClothingCatalog()) {
            buildHairList(g_hairQuery);
        } else {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "Hair gender: %s.", kGenderNames[g_hairGenderIndex]);
            setStatus(buf);
        }
        return;
    }
    if (it.choice == &g_sgCatIndex) {
        if (g_sgCatIndex < 0 || g_sgCatIndex >= kSgCatCount) g_sgCatIndex = 0;
        if (!g_sgQuery.empty() || !g_sgResults.empty()) {
            applySgSearch(g_sgQuery.c_str());
        } else {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "NPC slot: %s.", kSgCatNames[g_sgCatIndex]);
            setStatus(buf);
        }
        return;
    }
    if (it.choice == &g_sgGenderIndex) {
        if (g_sgGenderIndex < 0 || g_sgGenderIndex >= kGenderCount) g_sgGenderIndex = 0;
        if (!g_sgQuery.empty() || !g_sgResults.empty()) {
            applySgSearch(g_sgQuery.c_str());
        } else {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "NPC body: %s.", kGenderNames[g_sgGenderIndex]);
            setStatus(buf);
        }
        return;
    }
    if (it.choice == &g_npchairGenderIndex) {
        if (g_npchairGenderIndex < 0 || g_npchairGenderIndex >= kGenderCount) g_npchairGenderIndex = 0;
        if (g_npchairListed) buildNpcHairList(g_npchairQuery.c_str());
        char buf[64];
        std::snprintf(buf, sizeof(buf), "NPC hair body: %s.", kGenderNames[g_npchairGenderIndex]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_clothIndex || it.choice == &g_hairIndex || it.choice == &g_sgIndex || it.choice == &g_npchairIndex) {
        const char* label = "";
        if (it.choice == &g_npchairIndex && g_npchairIndex >= 0 &&
            g_npchairIndex < static_cast<int>(g_npchairLabels.size()))
            label = g_npchairLabels[g_npchairIndex].c_str();
        if (it.choice == &g_clothIndex && g_clothIndex >= 0 && g_clothIndex < static_cast<int>(g_clothLabels.size()))
            label = g_clothLabels[g_clothIndex].c_str();
        if (it.choice == &g_hairIndex && g_hairIndex >= 0 && g_hairIndex < static_cast<int>(g_hairLabels.size()))
            label = g_hairLabels[g_hairIndex].c_str();
        if (it.choice == &g_sgIndex && g_sgIndex >= 0 && g_sgIndex < static_cast<int>(g_sgLabels.size()))
            label = g_sgLabels[g_sgIndex].c_str();
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Selected: %s.", label);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_clearRadiusIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Clear radius: %s.", kClearRadiusNames[g_clearRadiusIndex]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_jiggleAreaIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Jiggle area: %s.", kJiggleAreaNames[g_jiggleAreaIndex]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_jiggleStrengthIndex) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Jiggle strength: %s.", kJiggleStrengthNames[g_jiggleStrengthIndex]);
        setStatus(buf);
        return;
    }
    if (it.choice == &g_placeIndex) {
        if (g_placeIndex < 0 || g_placeIndex >= kPlaceCount) g_placeIndex = 0;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Place: %s.", kPlaces[g_placeIndex].name);
        setStatus(buf);
        return;
    }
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
    if (combo && !g_pad.combo) pushKey(menuKeyVk());  // LB + RB opens or closes the menu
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
        {
            char m[160];
            std::snprintf(m, sizeof(m), "use: %s = %s", it.name, *it.toggle ? "on" : "off");
            appendLog(m);
        }
        onToggleChanged(it, *it.toggle);
        saveSettings();
    } else if (it.kind == MenuItem::Kind::Choice) {
        if (!it.choice) return;
        const int oc = it.optionCountNow();
        if (oc <= 0) return;
        if (adjust == 0 && it.choice == &g_pedModelIndex) {
            actChangeModelSelected();  // Enter / A changes to the shown model
            return;
        }
        if (adjust == 0 && it.choice == &g_savedModelSlot) {
            actWearSavedModel();
            return;
        }
        if (adjust == 0 && it.choice == &g_outfitSlot) {
            actWearOutfitSlot();
            return;
        }
        if (adjust == 0 && it.choice == &g_lookSlot) {
            actWearLookSlot();
            return;
        }
        if (adjust == 0 && it.choice == &g_clothIndex) {
            actWearClothResult();
            return;
        }
        if (adjust == 0 && it.choice == &g_clothRecentIndex) {
            actWearClothRecent();
            return;
        }
        if (adjust == 0 && it.choice == &g_hairIndex) {
            actWearHairResult();
            return;
        }
        if (adjust == 0 && it.choice == &g_sgIndex) {
            actWearSgResult();
            return;
        }
        if (adjust == 0 && it.choice == &g_wornIndex) {
            actRemoveWornPiece();
            return;
        }
        if (adjust == 0 && it.choice == &g_wsPartIndex) {
            wsApplySelected();
            return;
        }
        if (adjust == 0 && it.choice == &g_wpnIndex) {
            actGiveSelectedWeapon();
            return;
        }
        if (adjust == 0 && it.choice == &g_wmPartIndex) {
            actWmFit();
            return;
        }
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
        {
            char m[160];
            std::snprintf(m, sizeof(m), "use: %s", it.name);
            appendLog(m);
        }
        it.action();
    }
}

void pollMouseWheel() {
    static bool haveLast = false;
    static int lastWheel = 0;
    VhMouse m{};
    m.size = sizeof(m);
    if (!getMouseState(&m)) return;
    if (!haveLast) {
        haveLast = true;
        lastWheel = m.wheel;
        return;
    }
    const int diff = m.wheel - lastWheel;
    lastWheel = m.wheel;
    if (!g_state.open || diff == 0) return;
    int steps = diff / 120;  // one step per wheel notch
    if (steps > 8) steps = 8;
    if (steps < -8) steps = -8;
    while (steps > 0) {
        pushKey(VK_UP);
        --steps;
    }
    while (steps < 0) {
        pushKey(VK_DOWN);
        ++steps;
    }
}

void appendTag(char* line, size_t cap, const char* name) {
    const size_t len = std::strlen(line);
    if (len + 1 >= cap) return;
    if (len > 0) std::snprintf(line + len, cap - len, " | %s", name);
    else std::snprintf(line, cap, "%s", name);
}

// Short on-screen line with the powers that are on now (empty when none are on).
const char* activePowersLine() {
    static char line[256];
    line[0] = '\0';
    if (g_god) appendTag(line, sizeof(line), "God");
    if (g_invisible) appendTag(line, sizeof(line), "Invisible");
    if (g_noclip) appendTag(line, sizeof(line), "Noclip");
    if (g_superJump) appendTag(line, sizeof(line), "Super Jump");
    if (g_runSpeedIndex > 0) appendTag(line, sizeof(line), "Fast Run");
    if (g_airGlide) appendTag(line, sizeof(line), "Air Glide");
    if (g_zeroGravity) appendTag(line, sizeof(line), "Zero Gravity");
    if (g_explosivePunch) appendTag(line, sizeof(line), "Explosive Punch");
    if (g_explosionGun) appendTag(line, sizeof(line), "Explosion Gun");
    if (g_lightningGun) appendTag(line, sizeof(line), "Lightning Gun");
    if (g_teleportGun) appendTag(line, sizeof(line), "Teleport Gun");
    if (g_gravityIndex > 0 && g_gravityIndex < kGravityCount) {
        char g[32];
        std::snprintf(g, sizeof(g), "Gravity %s", kGravityNames[g_gravityIndex]);
        appendTag(line, sizeof(line), g);
    }
    if (!line[0]) return "";
    const size_t len = std::strlen(line);
    std::snprintf(line + len, sizeof(line) - len, "   (%s menu)", g_menuKeyLabel);
    return line;
}

void processKeys() {
    uint32_t vk = 0;
    while (popKey(vk)) {
        if (vk == menuKeyVk()) {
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
                    else if (g_textKind == 3)
                        changeModelByName(typed);
                    else if (g_textKind == 4)
                        applyClothingSearch(typed);
                    else if (g_textKind == 5)
                        applyHairSearch(typed);
                    else if (g_textKind == 6)
                        applySgSearch(typed);
                    else if (g_textKind == 7)
                        wsApplyTypeSearch(typed);
                    else if (g_textKind == 8)
                        wsApplyAnySearch(typed);
                    else if (g_textKind == 9)
                        buildNpcHairList(typed);
                    else
                        spawnModelNow(typed, typed);
                }
                continue;
            }
            char c = 0;
            if (vk >= 'A' && vk <= 'Z') c = static_cast<char>(vk - 'A' + 'a');
            else if (vk >= '0' && vk <= '9') c = static_cast<char>(vk);
            else if (vk == '_') c = '_';
            else if (vk == VK_SPACE && (g_textKind == 2 || g_textKind == 4 || g_textKind == 5 || g_textKind == 6 ||
                                        g_textKind == 7 || g_textKind == 8 || g_textKind == 9)) c = ' ';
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
        if (goUp || goDown || vk == VK_PRIOR || vk == VK_NEXT) {
            int step = 1;
            if (vk == VK_PRIOR || vk == VK_NEXT) step = 10;
            else if (GetAsyncKeyState(VK_SHIFT) & 0x8000) step = 10;
            const bool down = goDown || vk == VK_NEXT;
            const int delta = down ? step : -step;
            *sel = ((*sel + delta) % count + count) % count;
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
    modelGuardTick();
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
    if (g_pedsFlee) game::setAllRandomPedsFlee(ped);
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
    if (!g_state.open) {
        game::dashTick(ped, dt);
        game::skyLeapTick(ped, dt);
        game::gravityWellTick(dt);
    }
    Entity tuneVeh = game::playerVehicle();
    g_speedMps = g_showSpeedo ? game::vehicleSpeed(tuneVeh) : 0.0f;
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
    game::jiggleTick(ped, g_jiggle, g_jiggleAreaIndex, kJiggleStrengthVals[g_jiggleStrengthIndex], dt);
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
    {
        static ULONGLONG s_nextDensity = 0;
        const ULONGLONG dNow = GetTickCount64();
        if ((g_trafficIndex != 4 || g_pedsIndex != 4) && dNow >= s_nextDensity) {
            s_nextDensity = dNow + 750;
            game::applyDensity(g_trafficIndex == 4 ? -1.0f : kDensityVals[g_trafficIndex],
                               g_pedsIndex == 4 ? -1.0f : kDensityVals[g_pedsIndex]);
        }
    }
    {
        static ULONGLONG s_nextKeepClear = 0;
        const ULONGLONG kcNow = GetTickCount64();
        if (g_keepClear && kcNow >= s_nextKeepClear) {
            s_nextKeepClear = kcNow + 1500;
            game::clearAreaNearPlayer(kClearRadiusVals[g_clearRadiusIndex]);
        }
    }
    if (g_revealActive && game::revealMapTick(3)) {
        g_revealActive = false;
        appendLog("world: reveal map done");
        setStatus("Map revealed. Open the pause map.");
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
    {  // body sliders held every frame for the story character played: the game puts its own body values back
        const int w = game::exists(ped) ? game::storyCharacter(ped) : -1;
        if (w == 0 || w == 1) {
            g_bodyWho = w;
            for (int i = 0; i < kBodySliderCount; ++i)
                if (g_bodySet[w][i]) bodyApplySlider(ped, i, g_bodyVal[w][i]);
        }
    }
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
    loadLooks();
    buildMenu();
    ui::init(g_module);
    inblock::init();
    padhid::start();

    // Apply saved state.
    Entity ped = game::playerPed();
    if (g_noclip) noclipStart();
    applyLoadedState();

    char msg[160];
    std::snprintf(msg, sizeof(msg), "init: ped=%d playerPedHash=%d weather=%d vehicle=%d keyImports=%d",
                  game::exists(ped) ? 1 : 0, static_cast<int>(nativeExists(0x6471F11FF69D8A77ULL)), g_weatherIndex,
                  g_vehicleIndex, inblock::patchedCount());
    appendLog(msg);
    selftest::run();
}

void scriptMain() {
    initOnce();
    while (true) {
        pollPad();
        pollMouseWheel();
        processKeys();
        tickApply();
        if (const char* updateMsg = update::tick()) {
            g_updateFound = update::available();
            setStatus(updateMsg);
            ui::notice(updateMsg, 9.0f);
        }
        // Keep the game from reading keys, pad buttons and mouse clicks while open. Camera look stays open.
        const bool uiOpen = g_state.open;
        inblock::tick(uiOpen);
        gi::tick(uiOpen);
        if (uiOpen) {
            blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE);
            // Right stick stays open so the camera can turn.
            holdGamePad(g_module, "Project Unknown",
                        0xFFFFu | VH_PADMASK_LT | VH_PADMASK_RT | VH_PADMASK_LEFT_STICK);
        }
        const float age = static_cast<float>(GetTickCount64() - g_statusTick) / 1000.0f;
        ui::draw(g_menu, g_state, g_status, age, g_showSpeedo, g_speedMps, g_speedUnitIndex);
        ui::hudLine(g_state.open ? "" : activePowersLine());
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
