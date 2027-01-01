// Project Unknown - game functions for GTA VI 1.0.2.1.
// Native ids come from VISE's 1.0.2.1 native map; call shapes follow the
// working VISE helper scripts for this game build.
#include "game.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include "hash.h"
#include "vh.h"

namespace {

// Entity and player
constexpr uint64_t N_DOES_ENTITY_EXIST = 0xD1F0E9882BD42914ULL;
constexpr uint64_t N_PLAYER_PED_ID = 0x6471F11FF69D8A77ULL;
constexpr uint64_t N_GET_ENTITY_COORDS = 0x6C660BB25792A0F9ULL;
constexpr uint64_t N_GET_ENTITY_HEADING = 0x91D0AAF83DCF226AULL;
constexpr uint64_t N_SET_ENTITY_COORDS_NO_OFFSET = 0x53E25C7ADC65CCAEULL;
constexpr uint64_t N_SET_ENTITY_INVINCIBLE = 0x3BD903475A3C78C9ULL;
constexpr uint64_t N_SET_ENTITY_CAN_BE_DAMAGED = 0x46F179E0F2F92ADDULL;
constexpr uint64_t N_SET_ENTITY_VISIBLE = 0x37B27ED0E86B4B03ULL;
constexpr uint64_t N_FREEZE_ENTITY_POSITION = 0x294E68AB82610485ULL;
constexpr uint64_t N_GET_ENTITY_HEALTH = 0x158C3F087DC97878ULL;
constexpr uint64_t N_GET_ENTITY_SPEED = 0x5ACC207E04945AEFULL;
constexpr uint64_t N_APPLY_FORCE_CENTER = 0xACCB24C8CE258313ULL;
constexpr uint64_t N_SET_PED_CAN_BE_KNOCKED_OFF = 0xE4B883B7859ACA96ULL;
constexpr uint64_t N_SET_ENTITY_ROTATION = 0x0121BBE16337CEB2ULL;
constexpr uint64_t N_GET_ENTITY_ROTATION = 0x3CD34B701F635079ULL;
constexpr uint64_t N_SET_PED_ARMOUR = 0x344739AAF8F29535ULL;
constexpr uint64_t N_SET_PED_CAN_RAGDOLL = 0xA95AB1D54ED7C88FULL;
constexpr uint64_t N_SET_PED_CAN_RAGDOLL_IMPACT = 0x16F545DA2066C11AULL;
constexpr uint64_t N_SET_RAGDOLL_BLOCKING_FLAGS = 0x988D727BD996A138ULL;
constexpr uint64_t N_CLEAR_RAGDOLL_BLOCKING_FLAGS = 0x302FF5B42792EFE0ULL;
constexpr uint64_t N_RESTORE_PED_STAMINA = 0x76405DE098A97F2FULL;
constexpr uint64_t N_SET_ENTITY_HEALTH = 0x742054EA53D89812ULL;
constexpr uint64_t N_GET_ENTITY_MAX_HEALTH = 0x92E8F3C3EA28A89FULL;
constexpr uint64_t N_REQUEST_COLLISION_AT_COORD = 0x9D5FCC36F5C8DF0EULL;

// Player state
constexpr uint64_t N_SET_MAX_WANTED_LEVEL = 0x11DC91E6D75B42D3ULL;
constexpr uint64_t N_SET_POLICE_IGNORE_PLAYER = 0x3CDC5451252F7504ULL;
constexpr uint64_t N_SET_PLAYER_WANTED_LEVEL = 0x88C97E5E37D82C5FULL;
constexpr uint64_t N_CLEAR_PLAYER_WANTED_LEVEL = 0x6D738559B1B46693ULL;

// Weapons
constexpr uint64_t N_INFINITE_AMMO_ALL = 0xB97496400434A90CULL;
constexpr uint64_t N_INFINITE_AMMO_CLIP = 0x494358BE0455E1F9ULL;

// Vehicle
constexpr uint64_t N_GET_VEHICLE_PED_IS_USING = 0xE5D157829F6B52FEULL;
constexpr uint64_t N_SET_VEHICLE_FIXED = 0x562E51A9867EED7DULL;
constexpr uint64_t N_SET_VEHICLE_ENGINE_HEALTH = 0x74B9AB107423A466ULL;
constexpr uint64_t N_SET_VEHICLE_BODY_HEALTH = 0x0D73985FAA33551BULL;
constexpr uint64_t N_SET_VEHICLE_PETROL_TANK_HEALTH = 0x1C4136B3954D6E71ULL;
constexpr uint64_t N_SET_VEHICLE_DIRT_LEVEL = 0x116EA2F58A73CB9FULL;
constexpr uint64_t N_SET_VEHICLE_FORWARD_SPEED = 0x60ED09180606D50BULL;
constexpr uint64_t N_SET_VEHICLE_TYRE_FIXED = 0xE96DF8FD94B93678ULL;
constexpr uint64_t N_GET_VEHICLE_ENGINE_HEALTH = 0xBC4DDF7E6F240053ULL;
constexpr uint64_t N_GET_VEHICLE_BODY_HEALTH = 0x81CC3E91BDEEC47AULL;
constexpr uint64_t N_GET_VEHICLE_PETROL_HEALTH = 0x92AF6741E1A564CAULL;
constexpr uint64_t N_IS_VEHICLE_TYRE_BURST = 0x0522993D57192214ULL;
constexpr uint64_t N_SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED = 0x17EEABE3B407ECE5ULL;
constexpr uint64_t N_SET_VEHICLE_CAN_BREAK = 0x4B9B99EE3A1262A6ULL;
constexpr uint64_t N_SET_VEHICLE_TYRES_CAN_BURST = 0xCAEF901A142F5B16ULL;
constexpr uint64_t N_SET_VEHICLE_ENGINE_ON = 0x3465D18749B305EBULL;
constexpr uint64_t N_SET_VEHICLE_DOORS_LOCKED = 0xF8A2AA2669087595ULL;
constexpr uint64_t N_SET_VEHICLE_DOOR_OPEN = 0x5B98DBEDAAF31C6DULL;
constexpr uint64_t N_SET_VEHICLE_DOORS_SHUT = 0xA4EE0DA55B00329BULL;
constexpr uint64_t N_SET_VEHICLE_ON_GROUND_PROPERLY = 0xFE1F80AD8D9CCCDAULL;
constexpr uint64_t N_IS_VEHICLE_ON_ALL_WHEELS = 0xD69AB11FF2A2EE6AULL;
constexpr uint64_t N_SET_ENTITY_PROOFS = 0x9076F4470511F663ULL;
constexpr uint64_t N_SET_PED_INTO_VEHICLE = 0x61E3F9C208A4F29DULL;

// World
constexpr uint64_t N_SET_WEATHER_TYPE = 0x01F6A4A5A6E8B0E5ULL;
constexpr uint64_t N_SET_TIME_SCALE = 0xAF7AB7A9697D509FULL;
constexpr uint64_t N_SET_CLOCK_TIME = 0x04D21127C5AD3A60ULL;
constexpr uint64_t N_PAUSE_CLOCK = 0x6D40C881B2E5A6F3ULL;
constexpr uint64_t N_IS_WAYPOINT_ACTIVE = 0x3954A11BDFD4E440ULL;
constexpr uint64_t N_GET_WAYPOINT_COORDS = 0x3C0878C4D64CF2F8ULL;
constexpr uint64_t N_FORCE_LIGHTNING_FLASH = 0xAEF05F7FC9624A4DULL;

// Movement, tuning and extra options
constexpr uint64_t N_SET_ENTITY_COORDS = 0xF9F5FD94F97BC258ULL;
constexpr uint64_t N_SET_ENTITY_COLLISION = 0xF6BAC47309907DF6ULL;
constexpr uint64_t N_SET_ENTITY_HEADING = 0xBA3B9AE430D463F9ULL;
constexpr uint64_t N_SET_ENTITY_VELOCITY = 0x91692E90E3664484ULL;
constexpr uint64_t N_GET_ENTITY_SPEED_VECTOR = 0x95BE623A0D24F67EULL;
constexpr uint64_t N_GET_ENTITY_FORWARD_VECTOR = 0xA44F6468DBED263FULL;
constexpr uint64_t N_GET_GAMEPLAY_CAM_ROT = 0xA7D6A859FDAD2D4AULL;
constexpr uint64_t N_APPLY_FORCE_TO_ENTITY = 0xCCC0F63B0EA170A2ULL;
constexpr uint64_t N_IS_PED_ON_FOOT = 0x4C80A64DFE011982ULL;
constexpr uint64_t N_IS_PED_SPRINTING = 0xD3F03E97A81BA832ULL;
constexpr uint64_t N_IS_PED_RUNNING = 0xE890D75D3AD79003ULL;
constexpr uint64_t N_IS_PED_WALKING = 0xD464F8E521B3E7B4ULL;
constexpr uint64_t N_IS_PED_JUMPING = 0xFF5F4068312543A6ULL;
constexpr uint64_t N_IS_ENTITY_IN_AIR = 0xB68DFF497791C813ULL;
constexpr uint64_t N_SET_PED_MOVE_RATE = 0x5AF5C62EF7A407F0ULL;
constexpr uint64_t N_IS_ENTITY_A_VEHICLE = 0xA03313B33C26950BULL;
constexpr uint64_t N_DELETE_VEHICLE = 0x73B58F071DF56F62ULL;
constexpr uint64_t N_DELETE_ENTITY = 0x42E65B68B32C7387ULL;
constexpr uint64_t N_SET_ENTITY_AS_MISSION = 0xF7D1A79123E63D77ULL;
constexpr uint64_t N_CHEAT_POWER = 0xAD41E5E73182066BULL;
constexpr uint64_t N_TOP_SPEED = 0x8B353295CA526C73ULL;
constexpr uint64_t N_EVERYONE_IGNORE = 0x76DA47ADCB9CF589ULL;
constexpr uint64_t N_BLOCK_AMBIENT = 0xBB7A09AC66EE0B5DULL;
constexpr uint64_t N_NO_SHOCKING = 0xB1B1B1967B66B052ULL;
constexpr uint64_t N_GET_ENTITY_UPRIGHT_VALUE = 0xAE9F3C41A9C67419ULL;
constexpr uint64_t N_IS_ENTITY_IN_WATER = 0x53BB98DC221A3EDAULL;
constexpr uint64_t N_SET_VEHICLE_SIREN = 0xBF8DB1700AE93DC1ULL;
constexpr uint64_t N_SET_PED_CONFIG_FLAG = 0x40BE3B9CE6EC01B3ULL;
constexpr uint64_t N_REMOVE_ALL_AMBIENT_BLOCKING_SPHERES = 0xC450180DA3DD9F1FULL;
constexpr uint64_t N_DISABLE_FAR_ARTIFICIAL_LIGHTS = 0x953D811632D7B1D0ULL;
constexpr uint64_t N_DISABLE_VEHICLE_DISTANT_LIGHTS = 0x2E0E737BE23808C2ULL;
constexpr uint64_t N_VISE_SET_TIMECYCLE_VAR = 0x5649534554435631ULL;    // VISE::_SET_TIMECYCLE_VAR_OVERRIDE
constexpr uint64_t N_VISE_CLEAR_TIMECYCLE_VAR = 0x5649534554435630ULL;  // VISE::_CLEAR_TIMECYCLE_VAR_OVERRIDE
constexpr uint64_t N_GET_INTERIOR_FROM_ENTITY = 0xA89B909E4BE89767ULL;
constexpr uint64_t N_IS_VALID_INTERIOR = 0xA6086093FE83E4CEULL;
constexpr uint64_t N_SET_PED_MAX_MOVE_BLEND_RATIO = 0xBD882D146BFE0D2DULL;
constexpr uint64_t N_CLEAR_PED_MAX_MOVE_BLEND_RATIO = 0x213B0A1D34B279B2ULL;

// Models
constexpr uint64_t N_IS_MODEL_VALID = 0xF848F103C6D37271ULL;
constexpr uint64_t N_IS_MODEL_A_VEHICLE = 0xD21824F5CAB09D98ULL;
constexpr uint64_t N_REQUEST_MODEL = 0x9DB903CF05D701C5ULL;
constexpr uint64_t N_HAS_MODEL_LOADED = 0x622A2E49ED7C4747ULL;
constexpr uint64_t N_SET_MODEL_NO_LONGER_NEEDED = 0xD742B065B5269106ULL;

}  // namespace

namespace game {

Entity playerPed() {
    return callNative<Entity>(N_PLAYER_PED_ID);
}

bool exists(Entity e) {
    if (!e.valid()) return false;
    return callNative<bool>(N_DOES_ENTITY_EXIST, e);
}

Entity playerVehicle() {
    Entity ped = playerPed();
    if (!exists(ped)) return {};
    Entity veh = callNative<Entity>(N_GET_VEHICLE_PED_IS_USING, ped, false);
    if (!exists(veh)) return {};
    return veh;
}

Vector3 coords(Entity e) {
    return callNative<Vector3>(N_GET_ENTITY_COORDS, e, true);
}

float heading(Entity e) {
    return callNative<float>(N_GET_ENTITY_HEADING, e);
}

void setEntityInvincible(Entity e, bool on) {
    if (!exists(e)) return;
    callNative<void>(N_SET_ENTITY_INVINCIBLE, e, on);
    callNative<void>(N_SET_ENTITY_CAN_BE_DAMAGED, e, !on);
}

void setNoRagdoll(Entity ped, bool on) {
    if (!exists(ped)) return;
    const int flags = 0x3FFFF & ~(1 << 12);
    callNative<void>(N_SET_PED_CAN_RAGDOLL, ped, !on);
    callNative<void>(N_SET_PED_CAN_RAGDOLL_IMPACT, ped, !on);
    if (on) callNative<void>(N_SET_RAGDOLL_BLOCKING_FLAGS, ped, flags);
    else callNative<void>(N_CLEAR_RAGDOLL_BLOCKING_FLAGS, ped, flags);
}

void restoreStamina(Entity ped) {
    if (!exists(ped)) return;
    callNative<void>(N_RESTORE_PED_STAMINA, ped, 100.0f);
}

void setEntityVisible(Entity ped, bool visible) {
    if (!exists(ped)) return;
    callNative<void>(N_SET_ENTITY_VISIBLE, ped, visible);
}

void giveArmour(Entity ped, int amount) {
    if (!exists(ped)) return;
    callNative<void>(N_SET_PED_ARMOUR, ped, amount);
}

int health(Entity e) {
    if (!exists(e)) return 0;
    return callNative<int32_t>(N_GET_ENTITY_HEALTH, e);
}

int maxHealth(Entity e) {
    if (!exists(e)) return 0;
    return callNative<int32_t>(N_GET_ENTITY_MAX_HEALTH, e);
}

void setHealth(Entity e, int hp) {
    if (!exists(e)) return;
    callNative<void>(N_SET_ENTITY_HEALTH, e, hp, uint64_t(0), uint64_t(0), false, false);
}

void setPoliceIgnore(Entity ped, bool on) {
    if (!exists(ped)) return;
    callNative<void>(N_SET_POLICE_IGNORE_PLAYER, ped, on);
}

void setFreezePosition(Entity e, bool on) {
    if (!exists(e)) return;
    callNative<void>(N_FREEZE_ENTITY_POSITION, e, on);
}

void setCanBeKnockedOff(Entity ped, bool on) {
    if (!exists(ped)) return;
    callNative<void>(N_SET_PED_CAN_BE_KNOCKED_OFF, ped, on ? 1 : 0);
}

void setWantedLevel(Entity ped, int level) {
    if (level < 0) level = 0;
    if (level > 6) level = 6;
    constexpr uint64_t N_MAX_WANTED_2 = 0xEA51341D15921F32ULL;
    if (level >= 6) {
        // Six stars: raise the level cap to 6 and the score cap to one point under 6 stars (old menu value).
        callNative<void>(N_SET_MAX_WANTED_LEVEL, 6);
        if (nativeExists(N_MAX_WANTED_2)) callNative<void>(N_MAX_WANTED_2, 20000);
    } else {
        callNative<void>(N_SET_MAX_WANTED_LEVEL, 5);
    }
    if (exists(ped)) callNative<void>(N_CLEAR_PLAYER_WANTED_LEVEL, ped);
    if (level > 0 && exists(ped)) callNative<void>(N_SET_PLAYER_WANTED_LEVEL, ped, level);
}

void setVehicleProtected(Entity veh, bool on) {
    if (!exists(veh)) return;
    const bool can = !on;
    callNative<void>(N_SET_ENTITY_INVINCIBLE, veh, on);
    callNative<void>(N_SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED, veh, can);
    callNative<void>(N_SET_VEHICLE_CAN_BREAK, veh, can);
    callNative<void>(N_SET_VEHICLE_TYRES_CAN_BURST, veh, can);
}

void setNeverWanted(Entity ped, bool on) {
    callNative<void>(N_SET_MAX_WANTED_LEVEL, on ? 0 : 6);
    if (!exists(ped)) return;
    callNative<void>(N_SET_POLICE_IGNORE_PLAYER, ped, on);
    if (on) callNative<void>(N_SET_PLAYER_WANTED_LEVEL, ped, 0);
}

void holdNeverWanted(Entity ped) {
    callNative<void>(N_SET_POLICE_IGNORE_PLAYER, ped, true);
    callNative<void>(N_SET_PLAYER_WANTED_LEVEL, ped, 0);
}

void setInfiniteAmmo(Entity ped, bool on) {
    if (!exists(ped)) return;
    callNative<void>(N_INFINITE_AMMO_ALL, ped, on);
    callNative<void>(N_INFINITE_AMMO_CLIP, ped, on);
}

int refillAmmo(Entity ped) {
    if (!exists(ped)) return 0;
    VhAmmo list[32] = {};
    const int n = pedAmmo(ped, list, 32);
    if (n <= 0) return 0;
    int done = 0;
    for (int i = 0; i < n && i < 32; ++i) {
        const VhAmmo& a = list[i];
        int total = 100000;
        int rounds = a.magazineSize > 0 ? a.magazineSize : a.rounds;
        if (rounds > total) rounds = total;
        if (pedAmmoSet(ped, a.weapon, rounds, total)) ++done;
    }
    return done;
}

bool healPlayer() {
    Entity ped = playerPed();
    if (!exists(ped)) return false;
    int maxHealth = callNative<int32_t>(N_GET_ENTITY_MAX_HEALTH, ped);
    if (maxHealth <= 0 || maxHealth > 10000) maxHealth = 200;
    callNative<void>(N_SET_ENTITY_HEALTH, ped, maxHealth, uint64_t(0), uint64_t(0), false, false);
    return true;
}

bool clearPedMarks() {
    Entity ped = playerPed();
    if (!exists(ped)) return false;
    constexpr uint64_t N_CLEAR_BLOOD = 0x5A5BA7E8701DD98AULL;
    constexpr uint64_t N_CLEAR_WET = 0x255BC181638DF889ULL;
    if (nativeExists(N_CLEAR_BLOOD)) callNative<void>(N_CLEAR_BLOOD, ped);
    if (nativeExists(N_CLEAR_WET)) callNative<void>(N_CLEAR_WET, ped);
    return true;
}

bool clearWanted() {
    Entity ped = playerPed();
    if (!exists(ped)) return false;
    callNative<void>(N_SET_PLAYER_WANTED_LEVEL, ped, 0);
    callNative<void>(N_CLEAR_PLAYER_WANTED_LEVEL, ped);
    return true;
}

bool repairVehicle() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_FIXED, veh);
    callNative<void>(N_SET_VEHICLE_ENGINE_HEALTH, veh, 1.0f);
    callNative<void>(N_SET_VEHICLE_BODY_HEALTH, veh, 1.0f);
    callNative<void>(N_SET_VEHICLE_PETROL_TANK_HEALTH, veh, 1.0f);
    callNative<void>(N_SET_VEHICLE_DIRT_LEVEL, veh, 0.0f);
    return true;
}

bool flipVehicle() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    Vector3 rot = callNative<Vector3>(N_GET_ENTITY_ROTATION, veh, 2);
    Vector3 upright{};
    upright.z = rot.z;
    callNative<void>(N_SET_ENTITY_ROTATION, veh, upright, 2, true);
    return true;
}

bool fixTyres() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    for (int i = 0; i < 8; ++i) callNative<void>(N_SET_VEHICLE_TYRE_FIXED, veh, i);
    return true;
}

bool stopVehicle() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_FORWARD_SPEED, veh, 0.0f, false);
    return true;
}

bool vehicleJump(float height) {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    if (height < 1.0f) height = 1.0f;
    if (height > 10.0f) height = 10.0f;
    Vector3 force{};
    force.z = std::sqrt(2.0f * 9.81f * height);
    callNative<void>(N_APPLY_FORCE_CENTER, veh, 1, force, false, false, true, false);
    return true;
}

bool vehicleDamaged() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    const float eng = callNative<float>(N_GET_VEHICLE_ENGINE_HEALTH, veh);
    const float body = callNative<float>(N_GET_VEHICLE_BODY_HEALTH, veh);
    const float tank = callNative<float>(N_GET_VEHICLE_PETROL_HEALTH, veh);
    float worst = eng < body ? eng : body;
    if (tank < worst) worst = tank;
    for (int t = 0; t < 8; ++t) {
        if (callNative<bool>(N_IS_VEHICLE_TYRE_BURST, veh, t, false)) return true;
    }
    if (worst >= 0.999f) return false;
    if (worst < 0.975f) return true;
    return callNative<float>(N_GET_ENTITY_SPEED, veh) > 1.0f;
}

bool cleanVehicle() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_DIRT_LEVEL, veh, 0.0f);
    return true;
}

void setVehicleTyresCanBurst(Entity veh, bool can) {
    if (!exists(veh)) return;
    callNative<void>(N_SET_VEHICLE_TYRES_CAN_BURST, veh, can);
}

void setPedConfigFlag(Entity ped, int flag, bool on) {
    if (!exists(ped)) return;
    callNative<void>(N_SET_PED_CONFIG_FLAG, ped, flag, on);
}

void setEntityProofs(Entity e, uint32_t mask) {
    if (!exists(e)) return;
    callNative<void>(N_SET_ENTITY_PROOFS, e, mask, false);
}

bool vehicleEngineOn() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_ENGINE_ON, veh, true, true, false);
    return true;
}

bool vehicleEngineOff() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_ENGINE_ON, veh, false, true, false);
    return true;
}

bool openAllVehicleDoors() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    for (int door = 0; door < 6; ++door)
        callNative<void>(N_SET_VEHICLE_DOOR_OPEN, veh, door, false, true);
    return true;
}

bool closeAllVehicleDoors() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_DOORS_SHUT, veh, true);
    return true;
}

void setVehicleDoorsLocked(Entity veh, int mode) {
    if (!exists(veh)) return;
    callNative<void>(N_SET_VEHICLE_DOORS_LOCKED, veh, mode);
}

// Keeps the current vehicle upright: when it is on its side or roof and slow,
// put it back on its wheels. Runs on a 350 ms timer so it does not fight physics.
void autoFlipTick(Entity veh, bool on) {
    static ULONGLONG next = 0;
    if (!on) {
        next = 0;
        return;
    }
    if (!exists(veh)) return;
    const ULONGLONG now = GetTickCount64();
    if (now < next) return;
    next = now + 350;
    const bool onWheels = callNative<bool>(N_IS_VEHICLE_ON_ALL_WHEELS, veh);
    const float speed = callNative<float>(N_GET_ENTITY_SPEED, veh);
    if (!onWheels && speed < 3.0f)
        callNative<bool>(N_SET_VEHICLE_ON_GROUND_PROPERLY, veh, false, 0, false);
}

void clearAmbientBlockingSpheres() {
    if (nativeExists(N_REMOVE_ALL_AMBIENT_BLOCKING_SPHERES))
        callNative<void>(N_REMOVE_ALL_AMBIENT_BLOCKING_SPHERES);
}

void disableFarArtificialLights(bool on) {
    if (nativeExists(N_DISABLE_FAR_ARTIFICIAL_LIGHTS)) callNative<void>(N_DISABLE_FAR_ARTIFICIAL_LIGHTS, on);
    if (nativeExists(N_DISABLE_VEHICLE_DISTANT_LIGHTS)) callNative<void>(N_DISABLE_VEHICLE_DISTANT_LIGHTS, on);
}

// Holds the game's own light-related timecycle values at zero so nearby artificial
// lights (street lamps, lit windows, signs and the sky glow) go dark as well as the
// far LOD lights. VISE writes the overrides after the game's timecycle modifiers
// every frame; they stay until cleared.
void setBlackoutTimecycle(bool on) {
    static bool sOn = false;
    if (on == sOn) return;
    if (!nativeExists(N_VISE_SET_TIMECYCLE_VAR) || !nativeExists(N_VISE_CLEAR_TIMECYCLE_VAR)) {
        logGame("blackout: VISE timecycle override natives not found");
        sOn = on;
        return;
    }
    static const char* const kNames[] = {
        "artificial_light_intensity", "artificial_light_power", "window_emissive_intensity_multiplier",
        "global_emissive_scale", "local_atmosphere_light_pollution_intensity"};
    if (on) {
        char msg[512];
        int pos = std::snprintf(msg, sizeof(msg), "blackout: tc");
        for (const char* name : kNames) {
            const uint32_t h = pu::joaatHash(name);
            bool ok = false;
            __try {
                ok = callNative<bool>(N_VISE_SET_TIMECYCLE_VAR, h, 0.0f);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ok = false;
            }
            if (pos < static_cast<int>(sizeof(msg)) - 64)
                pos += std::snprintf(msg + pos, sizeof(msg) - pos, " %s=%d", name, ok ? 1 : 0);
        }
        logGame(msg);
    } else {
        for (const char* name : kNames) {
            const uint32_t h = pu::joaatHash(name);
            __try {
                callNative<bool>(N_VISE_CLEAR_TIMECYCLE_VAR, h);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        logGame("blackout: tc cleared");
    }
    sOn = on;
}

bool inInterior(Entity ped) {
    if (!exists(ped)) return false;
    const int32_t id = callNative<int32_t>(N_GET_INTERIOR_FROM_ENTITY, ped);
    return callNative<bool>(N_IS_VALID_INTERIOR, id);
}

void setPedMaxMoveBlendRatio(Entity ped, float ratio) {
    if (!exists(ped)) return;
    callNative<void>(N_SET_PED_MAX_MOVE_BLEND_RATIO, ped, ratio);
}

void clearPedMaxMoveBlendRatio(Entity ped) {
    if (!exists(ped)) return;
    callNative<void>(N_CLEAR_PED_MAX_MOVE_BLEND_RATIO, ped);
}

bool boostVehicle() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    callNative<void>(N_SET_VEHICLE_FORWARD_SPEED, veh, 45.0f, false);
    return true;
}

bool isVehicleModelName(const char* model) {
    if (!model || !model[0]) return false;
    const uint64_t key = pu::modelKey(model);
    return callNative<bool>(N_IS_MODEL_VALID, key) && callNative<bool>(N_IS_MODEL_A_VEHICLE, key);
}

bool spawnVehicleModel(const char* model, bool spawnInside, Entity* outVeh) {
    if (outVeh) *outVeh = {};
    Entity ped = playerPed();
    if (!exists(ped)) return false;

    const uint64_t key = pu::modelKey(model);
    const bool valid = callNative<bool>(N_IS_MODEL_VALID, key);
    const bool isVeh = callNative<bool>(N_IS_MODEL_A_VEHICLE, key);
    if (!valid || !isVeh) {
        char bad[160];
        std::snprintf(bad, sizeof(bad), "spawn %s: not a vehicle (valid=%d isVeh=%d)", model, valid ? 1 : 0, isVeh ? 1 : 0);
        logGame(bad);
        return false;
    }

    Vector3 p = coords(ped);
    const float h = heading(ped);
    const float dist = 5.0f;
    Vector3 at{};
    at.x = p.x - std::sin(h) * dist;
    at.y = p.y + std::cos(h) * dist;
    at.z = p.z;

    char msg[256];
    std::snprintf(msg, sizeof(msg), "spawn %s: key=0x%016llX valid=%d isVeh=%d pos=%.2f,%.2f,%.2f h=%.3f", model,
                  static_cast<unsigned long long>(key), valid ? 1 : 0, isVeh ? 1 : 0, at.x, at.y, at.z, h);
    logGame(msg);

    // Stream the model in first: spawnVehicle does not request it.
    bool loaded = false;
    callNative<void>(N_REQUEST_MODEL, key, false);
    for (int waited = 0; waited < 8000; waited += 50) {
        if (callNative<bool>(N_HAS_MODEL_LOADED, key)) {
            loaded = true;
            break;
        }
        WAIT(50);
        callNative<void>(N_REQUEST_MODEL, key, false);
    }
    std::snprintf(msg, sizeof(msg), "spawn %s: model loaded=%d", model, loaded ? 1 : 0);
    logGame(msg);

    Vehicle veh{};
    const bool ok = spawnVehicle(key, at, h, &veh) != 0;
    const bool hasVeh = ok && veh.valid();
    std::snprintf(msg, sizeof(msg), "spawn %s: spawnVehicle=%d veh=%d inside=%d", model, ok ? 1 : 0, hasVeh ? 1 : 0,
                  spawnInside ? 1 : 0);
    logGame(msg);
    callNative<void>(N_SET_MODEL_NO_LONGER_NEEDED, key);
    if (hasVeh) {
        // Keep it as a mission entity so the game does not clean it up, as the old spawner does.
        callNative<void>(N_SET_ENTITY_AS_MISSION, veh, true, true);
    }
    if (hasVeh && spawnInside) {
        callNative<void>(N_SET_PED_INTO_VEHICLE, ped, veh, -1);
        for (int i = 0; i < 20; ++i) {
            Entity cur = playerVehicle();
            if (cur == veh) break;
            WAIT(0);
        }
        logGame(playerVehicle() == veh ? "spawn: player is in the new vehicle" : "spawn: could not put player in the vehicle");
    }
    if (hasVeh && outVeh) *outVeh = veh;
    return hasVeh;
}

bool unlockVehicleEntity(Entity veh) {
    constexpr uint64_t N_LOCK_STATE = 0xF8A2AA2669087595ULL;
    constexpr uint64_t N_IMMOB_A = 0xE0EF4FFB6A7C23C7ULL;
    constexpr uint64_t N_IMMOB_B = 0xEF7185CF3B34C7C6ULL;
    if (!exists(veh) || !nativeExists(N_LOCK_STATE)) return false;
    callNative<void>(N_LOCK_STATE, veh, 1);
    if (nativeExists(N_IMMOB_A)) callNative<void>(N_IMMOB_A, veh, false);
    if (nativeExists(N_IMMOB_B)) callNative<void>(N_IMMOB_B, veh, false);
    return true;
}

bool deleteEntitySafe(Entity e) {
    if (!exists(e)) return true;
    Entity cur = playerVehicle();
    if (e == cur) return false;
    char dbg[240];
    const bool isVeh = callNative<bool>(N_IS_ENTITY_A_VEHICLE, e);
    constexpr uint64_t N_NO_LONGER_NEEDED = 0xE9D4698BB68E2D07ULL;
    auto addr = [](Entity& x) { return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&x)); };
    auto goneNow = [&]() { return !exists(e); };

    // 1. Mission entity on, then the vehicle delete native.
    callNative<void>(N_SET_ENTITY_AS_MISSION, e, true, true);
    Entity ref = e;
    if (isVeh) callNative<void>(N_DELETE_VEHICLE, addr(ref));
    else callNative<void>(N_DELETE_ENTITY, addr(ref));
    WAIT(0);
    bool gone = goneNow();
    std::snprintf(dbg, sizeof(dbg), "delete 0x%016llX: isVeh=%d A=%d", static_cast<unsigned long long>(e.a), isVeh ? 1 : 0,
                  gone ? 1 : 0);
    logGame(dbg);

    // 2. Generic delete entity.
    if (!gone) {
        ref = e;
        callNative<void>(N_DELETE_ENTITY, addr(ref));
        WAIT(0);
        gone = goneNow();
        std::snprintf(dbg, sizeof(dbg), "delete 0x%016llX: B=%d", static_cast<unsigned long long>(e.a), gone ? 1 : 0);
        logGame(dbg);
    }
    // 3. Mission entity off, then delete vehicle again.
    if (!gone) {
        callNative<void>(N_SET_ENTITY_AS_MISSION, e, false, true);
        WAIT(0);
        ref = e;
        if (isVeh) callNative<void>(N_DELETE_VEHICLE, addr(ref));
        else callNative<void>(N_DELETE_ENTITY, addr(ref));
        WAIT(0);
        gone = goneNow();
        std::snprintf(dbg, sizeof(dbg), "delete 0x%016llX: C=%d", static_cast<unsigned long long>(e.a), gone ? 1 : 0);
        logGame(dbg);
    }
    // 4. Let the game release it, then delete again.
    if (!gone) {
        Entity nr = e;
        if (nativeExists(N_NO_LONGER_NEEDED)) callNative<void>(N_NO_LONGER_NEEDED, addr(nr));
        WAIT(0);
        ref = e;
        if (isVeh) callNative<void>(N_DELETE_VEHICLE, addr(ref));
        WAIT(0);
        gone = goneNow();
        std::snprintf(dbg, sizeof(dbg), "delete 0x%016llX: D=%d", static_cast<unsigned long long>(e.a), gone ? 1 : 0);
        logGame(dbg);
    }
    if (!gone) {
        // 5. Last resort: release it, hide it, turn off collision, and move it 2500 m below the world.
        // Do not freeze it before moving: a frozen entity ignores SET_ENTITY_COORDS.
        callNative<void>(N_SET_ENTITY_AS_MISSION, e, false, true);
        callNative<void>(N_SET_ENTITY_VISIBLE, e, false);
        callNative<void>(N_SET_ENTITY_COLLISION, e, false);
        const Vector3 before = coords(e);
        Vector3 p = before;
        p.z -= 2500.0f;
        callNative<void>(N_SET_ENTITY_COORDS, e, p, false, false, false, false, -1.0f);
        WAIT(0);
        Vector3 after = coords(e);
        if (after.z > before.z - 500.0f) {
            callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, e, p, false, false, false, -1.0f);
            WAIT(0);
            after = coords(e);
        }
        const bool moved = after.z <= before.z - 500.0f;
        if (moved) callNative<void>(N_FREEZE_ENTITY_POSITION, e, true);
        std::snprintf(dbg, sizeof(dbg), "delete 0x%016llX: fallback z %.0f -> %.0f, exists=%d, moved=%d",
                      static_cast<unsigned long long>(e.a), before.z, after.z, exists(e) ? 1 : 0, moved ? 1 : 0);
        logGame(dbg);
        return !exists(e) || moved;
    }
    return true;
}

// ---- Teleport undo stack: where you were before the last teleports (newest first) ----
struct TeleSpot {
    Vector3 p;
    float h;
};
TeleSpot g_undoSpots[10];
int g_undoCount = 0;

void rememberSpot() {
    Entity target = playerVehicle();
    if (!target.valid()) target = playerPed();
    if (!exists(target)) return;
    for (int i = 9; i > 0; --i) g_undoSpots[i] = g_undoSpots[i - 1];
    g_undoSpots[0].p = coords(target);
    g_undoSpots[0].h = heading(target);
    if (g_undoCount < 10) ++g_undoCount;
}

bool undoTeleport(float* distanceOut) {
    if (g_undoCount <= 0) return false;
    const TeleSpot s = g_undoSpots[0];
    for (int i = 1; i < g_undoCount; ++i) g_undoSpots[i - 1] = g_undoSpots[i];
    --g_undoCount;
    Entity target = playerVehicle();
    if (!target.valid()) target = playerPed();
    if (!exists(target)) return false;
    if (distanceOut) {
        const Vector3 here = coords(target);
        const float dx = here.x - s.p.x, dy = here.y - s.p.y, dz = here.z - s.p.z;
        *distanceOut = std::sqrt(dx * dx + dy * dy + dz * dz);
    }
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, s.p);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, s.p, false, false, false, s.h);
    return true;
}

bool teleportToWaypoint() {
    if (!callNative<bool>(N_IS_WAYPOINT_ACTIVE)) return false;
    Vector3 p = callNative<Vector3>(N_GET_WAYPOINT_COORDS);
    if (p.x == 0.0f && p.y == 0.0f && p.z == 0.0f) return false;

    Entity target = playerVehicle();
    if (!target.valid()) {
        target = playerPed();
        if (!exists(target)) return false;
    }
    rememberSpot();
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, p);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, p, false, false, false, 0.0f);
    return true;
}

bool teleportForward() {
    Entity target = playerVehicle();
    if (!target.valid()) {
        target = playerPed();
        if (!exists(target)) return false;
    }
    rememberSpot();
    const float yaw = camRot().z * 0.01745329252f;
    Vector3 p = coords(target);
    p.x += -std::sin(yaw) * 6.0f;
    p.y += std::cos(yaw) * 6.0f;
    p.z += 0.5f;
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, p, false, false, false, 0.0f);
    return true;
}

bool nudgeUp(float meters) {
    Entity target = playerVehicle();
    if (!target.valid()) {
        target = playerPed();
        if (!exists(target)) return false;
    }
    rememberSpot();
    Vector3 p = coords(target);
    p.z += meters;
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, p, false, false, false, 0.0f);
    return true;
}

bool moveRelative(float forward, float right, float up) {
    Entity target = playerVehicle();
    if (!target.valid()) {
        target = playerPed();
        if (!exists(target)) return false;
    }
    const float yaw = camRot().z * 0.01745329252f;
    const float fx = -std::sin(yaw), fy = std::cos(yaw);
    const float rx = fy, ry = -fx;
    rememberSpot();
    Vector3 p = coords(target);
    p.x += fx * forward + rx * right;
    p.y += fy * forward + ry * right;
    p.z += up;
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, p);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, p, false, false, false, 0.0f);
    return true;
}

bool teleportToGround(float x, float y) {
    Entity target = playerVehicle();
    if (!target.valid()) {
        target = playerPed();
        if (!exists(target)) return false;
    }
    const Vector3 here = coords(target);
    float gz = here.z;
    if (nativeExists(0x12754704D63DB404ULL)) {
        const float z = callNative<float>(0x12754704D63DB404ULL, x, y);
        if (std::isfinite(z) && z > -100.0f && z < 2000.0f) gz = z;
    }
    rememberSpot();
    Vector3 dest{};
    dest.x = x;
    dest.y = y;
    dest.z = gz + 1.5f;
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, dest);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, dest, false, false, false, 0.0f);
    if (callNative<bool>(N_IS_ENTITY_A_VEHICLE, target)) {
        callNative<bool>(N_SET_VEHICLE_ON_GROUND_PROPERLY, target, false, 0, false);
    } else if (nativeExists(0x6188D2D66A786EC4ULL)) {
        callNative<bool>(0x6188D2D66A786EC4ULL, target, false);
    }
    return true;
}

void setWeather(const char* name) {
    const std::string lower = pu::lowerAscii(name);
    const uint32_t w = pu::joaatHash(lower.c_str());
    callNative<void>(N_SET_WEATHER_TYPE, w, true, true, false, 0.0f, false, false);
}

void setClock(int hour, int minute) {
    callNative<void>(N_SET_CLOCK_TIME, hour % 24, minute % 60, 0, false);
}

void setClockPaused(bool paused) {
    callNative<void>(N_PAUSE_CLOCK, paused);
}

void setTimeScale(float scale) {
    callNative<void>(N_SET_TIME_SCALE, scale);
}

void lightningFlash() { callNative<void>(N_FORCE_LIGHTNING_FLASH); }

void setEveryoneIgnore(Entity ped, bool on) {
    if (!exists(ped)) return;
    callNative<void>(N_EVERYONE_IGNORE, ped, on);
}

void blockReactions() {
    callNative<void>(N_BLOCK_AMBIENT, true);
    callNative<void>(N_NO_SHOCKING);
}

Vector3 camRot() { return callNative<Vector3>(N_GET_GAMEPLAY_CAM_ROT, 2); }

void setEntityCollision(Entity e, bool on) {
    if (!exists(e)) return;
    callNative<void>(N_SET_ENTITY_COLLISION, e, on, on, false);
}

void moveEntityCoords(Entity e, Vector3 p) {
    if (!exists(e)) return;
    callNative<void>(N_SET_ENTITY_COORDS, e, p, false, false, false, false, -1.0f);
}

void setEntityHeading(Entity e, float h) {
    if (!exists(e)) return;
    callNative<void>(N_SET_ENTITY_HEADING, e, h);
}

void runSpeedTick(Entity ped, float mult, float dt) {
    if (!exists(ped)) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    const float rate = mult < 1.15f ? mult : 1.15f;
    callNative<void>(N_SET_PED_MOVE_RATE, ped, rate);
    if (mult <= 1.01f) return;
    if (!callNative<bool>(N_IS_PED_ON_FOOT, ped)) return;
    if (callNative<bool>(N_IS_ENTITY_IN_AIR, ped) || callNative<bool>(N_IS_PED_JUMPING, ped)) return;
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
    const float hs = std::sqrt(v.x * v.x + v.y * v.y);
    float base = 0.0f;
    if (callNative<bool>(N_IS_PED_SPRINTING, ped)) base = 7.0f;
    else if (callNative<bool>(N_IS_PED_RUNNING, ped)) base = 4.5f;
    else if (callNative<bool>(N_IS_PED_WALKING, ped)) base = 1.6f;
    if (base <= 0.0f || hs < 0.5f * base || hs < 0.05f) return;
    const float target = base * mult;
    if (hs >= target) return;
    const float force = (target - hs) / 0.8f;
    if (force <= 0.0f) return;
    const float capped = force > 70.0f ? 70.0f : force;
    const Vector3 fw = callNative<Vector3>(N_GET_ENTITY_FORWARD_VECTOR, ped);
    const float lx = (v.x * fw.y - v.y * fw.x) / hs;
    const float ly = (v.x * fw.x + v.y * fw.y) / hs;
    Vector3 f{};
    f.x = lx * capped;
    f.y = ly * capped;
    Vector3 off{};
    callNative<void>(N_APPLY_FORCE_TO_ENTITY, ped, 1, f, off, 0, true, true, true, false, true);
    (void)dt;
}

namespace {
bool s_jumpPending = false;
bool s_jumpLifted = false;
bool s_jumpFlying = false;
bool s_jumpBlasted = false;
float s_jumpTopZ = 0.0f;
}  // namespace

void superJumpTick(Entity ped, float height, bool forward, bool explosive) {
    if (!exists(ped)) {
        s_jumpPending = s_jumpLifted = s_jumpFlying = s_jumpBlasted = false;
        return;
    }
    if (!s_jumpPending) {
        if (callNative<bool>(N_IS_PED_JUMPING, ped)) {
            s_jumpPending = true;
            s_jumpLifted = false;
            s_jumpBlasted = false;
        } else {
            return;
        }
    }
    const bool air = callNative<bool>(N_IS_ENTITY_IN_AIR, ped);
    if (!s_jumpLifted) {
        if (!air) {
            if (!callNative<bool>(N_IS_PED_JUMPING, ped)) s_jumpPending = false;
            return;
        }
        const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
        const float up = std::sqrt(2.0f * 9.81f * (height < 1.0f ? 1.0f : height));
        if (forward) {
            const float hs = std::hypot(v.x, v.y);
            float dx = 0.0f, dy = 0.0f;
            if (hs > 1.0f) {
                dx = v.x / hs;
                dy = v.y / hs;
            } else {
                const Vector3 fw = callNative<Vector3>(N_GET_ENTITY_FORWARD_VECTOR, ped);
                float hf = std::hypot(fw.x, fw.y);
                if (hf < 0.001f) hf = 0.001f;
                dx = fw.x / hf;
                dy = fw.y / hf;
            }
            Vector3 nv = v;
            nv.x = dx * up;
            nv.y = dy * up;
            nv.z = v.z < up ? up : v.z;
            callNative<void>(N_SET_ENTITY_VELOCITY, ped, nv);
        } else if (v.z < up) {
            Vector3 nv = v;
            nv.z = up;
            callNative<void>(N_SET_ENTITY_VELOCITY, ped, nv);
        }
        s_jumpLifted = true;
        s_jumpFlying = true;
        s_jumpTopZ = coords(ped).z;
        s_jumpPending = false;
        return;
    }
    if (air) {
        const float z = coords(ped).z;
        if (z > s_jumpTopZ) s_jumpTopZ = z;
        return;
    }
    if (!s_jumpFlying) return;
    s_jumpFlying = false;
    if (explosive && !s_jumpBlasted) {
        const Vector3 at = coords(ped);
        const float drop = s_jumpTopZ - at.z;
        if (drop >= 1.5f) {
            s_jumpBlasted = true;
            float h = height;
            if (h < 2.0f) h = 2.0f;
            if (h > 50.0f) h = 50.0f;
            const float scale = 0.5f + h / 10.0f;
            float shake = 0.5f + h / 20.0f;
            if (shake > 3.0f) shake = 3.0f;
            const Vector3 blast{at.x, at.y, at.z - 1.0f, 0.0f};
            constexpr uint64_t N_ADD_EXPLOSION = 0x6256DACF8290A709ULL;
            if (nativeExists(N_ADD_EXPLOSION)) callNative<void>(N_ADD_EXPLOSION, blast, 0, scale, true, false, shake);
        }
    }
}

void resetSuperJump() { s_jumpPending = s_jumpLifted = s_jumpFlying = s_jumpBlasted = false; }

bool leaveVehicle(Entity veh) {
    if (!exists(veh) || playerVehicle() != veh) return true;
    Entity ped = playerPed();
    if (!exists(ped)) return false;
    const Vector3 vc = coords(veh);
    const float h = heading(veh);
    Vector3 dest = vc;
    dest.x += std::cos(h) * 3.0f;
    dest.y += std::sin(h) * 3.0f;
    dest.z += 1.0f;
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, ped, dest, false, false, false, -1.0f);
    WAIT(50);
    for (int i = 0; i < 20 && playerVehicle() == veh; ++i) WAIT(0);
    return playerVehicle() != veh;
}

bool deleteVehicle() {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    leaveVehicle(veh);
    return deleteEntitySafe(veh);
}

void applyPerformance(Entity veh, float powerInc, int topPct) {
    static Entity s_veh{};
    static bool s_power = false;
    static int s_speed = 0;
    if (s_veh != veh) {
        if (exists(s_veh)) {
            if (s_power) callNative<void>(N_CHEAT_POWER, s_veh, 0.0f);
            if (s_speed) callNative<void>(N_TOP_SPEED, s_veh, 0.0f);
        }
        s_veh = veh;
        s_power = false;
        s_speed = 0;
    }
    if (!exists(veh)) return;
    if (powerInc > 0.0f || s_power) callNative<void>(N_CHEAT_POWER, veh, powerInc);
    s_power = powerInc > 0.0f;
    if (topPct != s_speed) {
        callNative<void>(N_TOP_SPEED, veh, static_cast<float>(topPct));
        s_speed = topPct;
    }
}

void applyHandling(Entity veh, float grip, float brakeForceMult, float massKg, float speedCapMs, float steeringMult) {
    struct State {
        Entity veh{};
        float stockBrake = 0.0f;
        float stockSteer = 0.0f;
        float lastGrip = 0.0f, lastBrake = 0.0f, lastMass = 0.0f, lastCap = 0.0f, lastSteer = 0.0f;
    };
    static State s;
    if (s.veh != veh) {
        if (exists(s.veh)) vehicleHandlingReset(s.veh);
        s = State{};
        s.veh = veh;
        if (exists(veh)) {
            vehicleHandlingGet(veh, VH_HANDLING_BRAKE_FORCE, &s.stockBrake);
            vehicleHandlingGet(veh, VH_HANDLING_STEERING_LOCK, &s.stockSteer);
        }
    }
    if (!exists(veh)) return;
    const float tGrip = grip > 1.01f ? grip : 0.0f;
    float tBrake = 0.0f;
    if (brakeForceMult > 1.01f && s.stockBrake > 0.0f) {
        tBrake = s.stockBrake * brakeForceMult;
        if (tBrake > 9.5f) tBrake = 9.5f;
    }
    const float tMass = massKg > 0.0f ? massKg : 0.0f;
    const float tCap = speedCapMs > 0.0f ? speedCapMs : 0.0f;
    float tSteer = 0.0f;
    if (steeringMult > 0.01f && steeringMult != 1.0f && s.stockSteer > 0.0f) {
        tSteer = s.stockSteer * steeringMult;
        if (tSteer > 1.5f) tSteer = 1.5f;
    }
    if (tGrip == s.lastGrip && tBrake == s.lastBrake && tMass == s.lastMass && tCap == s.lastCap && tSteer == s.lastSteer) return;
    vehicleHandlingReset(veh);
    if (tGrip > 0.0f) vehicleHandlingSet(veh, VH_HANDLING_GRIP, tGrip);
    if (tBrake > 0.0f) vehicleHandlingSet(veh, VH_HANDLING_BRAKE_FORCE, tBrake);
    if (tMass > 0.0f) vehicleHandlingSet(veh, VH_HANDLING_MASS, tMass);
    if (tCap > 0.0f) vehicleHandlingSet(veh, VH_HANDLING_SPEED_CAP, tCap);
    if (tSteer > 0.0f) vehicleHandlingSet(veh, VH_HANDLING_STEERING_LOCK, tSteer);
    s.lastGrip = tGrip;
    s.lastBrake = tBrake;
    s.lastMass = tMass;
    s.lastCap = tCap;
    s.lastSteer = tSteer;
}

bool paintVehicle(int slot, uint32_t rgb) {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    return vehiclePaintNearest(veh, slot, rgb, nullptr, nullptr, nullptr) != 0;
}

// Paints only when the nearest game paint part is different from LASTPART, so the
// same part is not put on again and again while an RGB blend moves slowly.
bool paintVehicleIfChanged(int slot, uint32_t rgb, uint32_t* lastPart) {
    Entity veh = playerVehicle();
    if (!exists(veh)) return false;
    uint32_t part = 0;
    if (paintNearest(slot, rgb, &part, nullptr, nullptr) && part != 0) {
        if (part == *lastPart) return true;
        if (vehiclePaintNearest(veh, slot, rgb, nullptr, nullptr, nullptr) == 0) return false;
        *lastPart = part;
        return true;
    }
    *lastPart = 0;
    return vehiclePaintNearest(veh, slot, rgb, nullptr, nullptr, nullptr) != 0;
}

void nitrousTick(Entity veh, bool on) {
    static Entity s_veh{};
    static bool s_fitted = false, s_cap = false;
    static ULONGLONG next = 0;
    if (!on) {
        next = 0;
        return;
    }
    if (!exists(veh)) return;
    if (veh != s_veh) {
        s_veh = veh;
        s_fitted = false;
        s_cap = false;
        next = 0;
    }
    const ULONGLONG now = GetTickCount64();
    if (now < next) return;
    next = now + 250;
    constexpr uint64_t N_HAS_NITROUS = 0xCAC43A3DF62352DDULL;
    constexpr uint64_t N_NITROUS_LEVEL = 0xF8608BD96BB7A1E7ULL;
    constexpr uint64_t N_NITROUS_CAPACITY = 0x20040CD6E8318D64ULL;
    if (!nativeExists(N_HAS_NITROUS)) return;
    if (!callNative<bool>(N_HAS_NITROUS, veh)) {
        if (!s_fitted) {
            addVehiclePart(veh, 0x587B20F4u);
            s_fitted = true;
            return;
        }
        if (!s_cap && nativeExists(N_NITROUS_CAPACITY)) {
            callNative<void>(N_NITROUS_CAPACITY, veh, 100.0f);
            s_cap = true;
        }
    }
    if (nativeExists(N_NITROUS_LEVEL)) callNative<void>(N_NITROUS_LEVEL, veh, 1.0f);
}

bool removeTrackerFrom(Entity veh) {
    if (!exists(veh)) return false;
    static const uint32_t kTrackers[] = {0x8BC8BE8Du, 0x3A402C7Eu, 0xBCD8A25Fu, 0x6CFDDD3Eu, 0x2147F71Cu};
    uint32_t parts[256] = {};
    const int n = getVehicleParts(veh, parts, 256);
    bool removed = false;
    if (n > 0) {
        for (int i = 0; i < n; ++i) {
            for (uint32_t t : kTrackers) {
                if (parts[i] == t) {
                    if (removeVehiclePart(veh, t)) removed = true;
                }
            }
        }
    }
    constexpr uint64_t N_REMOVE_PART = 0xBAF45734DD937C4EULL;
    if (nativeExists(N_REMOVE_PART)) {
        callNative<void>(N_REMOVE_PART, veh, static_cast<uint64_t>(0x8C570222u));
        removed = true;
    }
    return removed;
}

bool removeTracker() { return removeTrackerFrom(playerVehicle()); }

// The mod slot a part goes in (the game's item-slot native; 0 when unknown).
uint32_t vehiclePartSlot(uint32_t part) {
    constexpr uint64_t N_ITEM_SLOT = 0xAC7E989CA0303B7AULL;
    if (!part || !nativeExists(N_ITEM_SLOT)) return 0;
    const uint32_t slot = callNative<uint32_t>(N_ITEM_SLOT, static_cast<uint64_t>(part));
    return (slot && slot != part) ? slot : 0;
}

// The part fitted in SLOT now (0 when empty or unknown).
uint32_t vehiclePartInSlot(Entity veh, uint32_t slot) {
    if (!exists(veh) || !slot) return 0;
    constexpr uint64_t N_GET_SLOT = 0x5F92584040AFFA8BULL;
    if (nativeExists(N_GET_SLOT)) {
        const uint32_t r = callNative<uint32_t>(N_GET_SLOT, veh, static_cast<uint64_t>(slot));
        if (r && r != slot) return r;
    }
    uint32_t parts[256] = {};
    const int n = getVehicleParts(veh, parts, 256);
    for (int i = 0; i < n; ++i) {
        if (parts[i] && vehiclePartSlot(parts[i]) == slot) return parts[i];
    }
    return 0;
}

bool addPartToVehicle(Entity veh, uint32_t part) {
    if (!exists(veh) || !part) return false;
    return addVehiclePart(veh, part) != FALSE;
}

bool removePartFromVehicle(Entity veh, uint32_t part) {
    if (!exists(veh) || !part) return false;
    return removeVehiclePart(veh, part) != FALSE;
}

bool addMoney(int64_t amount) { return moneyAdd(VH_MONEY_WALLET, amount) != 0; }

bool addMoneyTo(int which, int64_t amount) { return moneyAdd(which, amount) != 0; }

void setSiren(Entity veh, bool on) {
    if (!exists(veh)) return;
    callNative<void>(N_SET_VEHICLE_SIREN, veh, on);
}

void brakeTick(Entity veh, int brakeMode) {
    static ULONGLONG lastMs = 0;
    const float kMult[] = {1.0f, 2.0f, 3.0f, 5.0f, 10.0f, 0.0f};
    if (brakeMode <= 0 || brakeMode > 5) {
        lastMs = 0;
        return;
    }
    if (!exists(veh) || !keyIsDown('S')) {
        lastMs = GetTickCount64();
        return;
    }
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG step = lastMs ? now - lastMs : 0;
    lastMs = now;
    if (step == 0 || step > 250) return;
    if (callNative<bool>(N_IS_ENTITY_IN_AIR, veh)) return;
    const Vector3 vel = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, veh, false);
    const Vector3 fwd = callNative<Vector3>(N_GET_ENTITY_FORWARD_VECTOR, veh);
    const float ahead = vel.x * fwd.x + vel.y * fwd.y;
    const float ground = std::sqrt(vel.x * vel.x + vel.y * vel.y);
    if (ahead < 1.0f || ground < 1.0f) return;
    float keep = 0.0f;
    if (kMult[brakeMode] > 0.0f) {
        const float dt = step > 100 ? 0.1f : static_cast<float>(step) / 1000.0f;
        const float dv = (kMult[brakeMode] - 1.0f) * 8.0f * dt;
        keep = ground > dv ? (ground - dv) / ground : 0.0f;
    }
    Vector3 nv = vel;
    nv.x = vel.x * keep;
    nv.y = vel.y * keep;
    callNative<void>(N_SET_ENTITY_VELOCITY, veh, nv);
}

float vehicleSpeed(Entity veh) {
    if (!exists(veh)) return 0.0f;
    return callNative<float>(N_GET_ENTITY_SPEED, veh);
}

bool refuelVehicle() {
    Entity veh = playerVehicle();
    constexpr uint64_t N_FUEL_SET_LEVEL = 0x27AF2B2CB362AC7BULL;
    if (!exists(veh) || !nativeExists(N_FUEL_SET_LEVEL)) return false;
    callNative<void>(N_FUEL_SET_LEVEL, veh, 1.0f);
    return true;
}

bool setFuelMinimum(Entity veh, float fraction) {
    constexpr uint64_t N_FUEL_SET_MIN = 0x6B5AE56CDDA2D72AULL;
    if (!exists(veh) || !nativeExists(N_FUEL_SET_MIN)) return false;
    callNative<void>(N_FUEL_SET_MIN, veh, fraction);
    return true;
}

bool unlockVehicle() { return unlockVehicleEntity(playerVehicle()); }

bool autoDriveToWaypoint(float speedMps) {
    Entity me = playerPed();
    Entity veh = playerVehicle();
    if (!exists(me) || !exists(veh)) return false;
    if (!callNative<bool>(N_IS_WAYPOINT_ACTIVE)) return false;
    const Vector3 wp = callNative<Vector3>(N_GET_WAYPOINT_COORDS);
    const Vector3 at = coords(veh);
    Vector3 dest = wp;
    // Car drive tasks keep to roads. Aim at the road node nearest the waypoint.
    constexpr uint64_t N_CLOSEST_NODE = 0x34DBCCABDC3002B3ULL;
    if (nativeExists(N_CLOSEST_NODE)) {
        float bestD = 120.0f;
        for (float z : {wp.z, at.z}) {
            alignas(16) float pos[8] = {};
            alignas(16) float hdg[4] = {};
            const Vector3 probe{wp.x, wp.y, z, 0.0f};
            if (!callNative<bool>(N_CLOSEST_NODE, probe, pos, hdg, 1, 3.0f, false)) continue;
            if (!std::isfinite(pos[0]) || !std::isfinite(pos[1]) || !std::isfinite(pos[2])) continue;
            const float d = std::hypot(pos[0] - wp.x, pos[1] - wp.y);
            if (d < bestD) {
                bestD = d;
                dest = Vector3{pos[0], pos[1], pos[2], 0.0f};
            }
        }
    }
    constexpr uint64_t N_DRIVE_TO_COORD = 0x9A6288581D5D55D0ULL;
    constexpr uint64_t N_CRUISE_SPEED = 0x82CE26F7A3647B42ULL;
    constexpr uint64_t N_DRIVE_STYLE = 0x827750982531E41CULL;
    constexpr uint64_t N_DRIVER_ABILITY = 0xFBD03A3C4E6A0057ULL;
    constexpr uint64_t N_DRIVER_AGGRESSION = 0x35EFB1C358CE09F7ULL;
    constexpr uint64_t N_CLEAR_TASKS = 0xE9500D321E10C3EDULL;
    if (!nativeExists(N_DRIVE_TO_COORD)) return false;
    if (nativeExists(N_CLEAR_TASKS)) callNative<void>(N_CLEAR_TASKS, me, false, false);
    if (nativeExists(N_DRIVER_ABILITY)) callNative<void>(N_DRIVER_ABILITY, me, 1.0f);
    if (nativeExists(N_DRIVER_AGGRESSION)) callNative<void>(N_DRIVER_AGGRESSION, me, 0.5f);
    const float speed = speedMps > 1.0f ? speedMps : 25.0f;
    const int flags = 786603;  // Calm: keeps to its lane and stops at lights
    callNative<void>(N_DRIVE_TO_COORD, me, veh, dest, speed, 1, 0, flags, 7.5f, -1.0f);
    if (nativeExists(N_DRIVE_STYLE)) callNative<void>(N_DRIVE_STYLE, me, static_cast<uint32_t>(flags));
    if (nativeExists(N_CRUISE_SPEED)) callNative<void>(N_CRUISE_SPEED, me, speed);
    return true;
}

bool autoDriveCruise(float speedMps) {
    Entity me = playerPed();
    Entity veh = playerVehicle();
    if (!exists(me) || !exists(veh)) return false;
    constexpr uint64_t N_WANDER = 0x62CC82FFB7FEBD6AULL;
    constexpr uint64_t N_CRUISE_SPEED = 0x82CE26F7A3647B42ULL;
    constexpr uint64_t N_DRIVER_ABILITY = 0xFBD03A3C4E6A0057ULL;
    if (!nativeExists(N_WANDER)) return false;
    if (nativeExists(N_DRIVER_ABILITY)) callNative<void>(N_DRIVER_ABILITY, me, 1.0f);
    const float speed = speedMps > 1.0f ? speedMps : 25.0f;
    callNative<void>(N_WANDER, me, veh, speed, static_cast<uint32_t>(786603), false);
    if (nativeExists(N_CRUISE_SPEED)) callNative<void>(N_CRUISE_SPEED, me, speed);
    return true;
}

bool stopAutoDrive() {
    Entity me = playerPed();
    constexpr uint64_t N_CLEAR_TASKS = 0xE9500D321E10C3EDULL;
    if (!exists(me) || !nativeExists(N_CLEAR_TASKS)) return false;
    callNative<void>(N_CLEAR_TASKS, me, false, false);
    return true;
}

bool refillFocus() {
    Entity ped = playerPed();
    constexpr uint64_t N_FOCUS_ENABLED = 0xA062B76B21937A68ULL;
    constexpr uint64_t N_CHARGE_FOCUS = 0x8C63A2329E25363CULL;
    constexpr uint64_t N_FOCUS_AMOUNT = 0xCB46515410D66217ULL;
    if (!exists(ped) || !nativeExists(N_FOCUS_ENABLED) || !nativeExists(N_CHARGE_FOCUS) ||
        !nativeExists(N_FOCUS_AMOUNT))
        return false;
    if (!callNative<bool>(N_FOCUS_ENABLED, ped, 0)) return false;
    float was = callNative<float>(N_FOCUS_AMOUNT, ped, 0);
    for (int i = 0; i < 12; ++i) {
        callNative<void>(N_CHARGE_FOCUS, ped, 0, 100.0f, true, false);
        const float now = callNative<float>(N_FOCUS_AMOUNT, ped, 0);
        if (now <= was + 0.01f) break;
        was = now;
    }
    return true;
}

bool setGravityLevel(int level) {
    constexpr uint64_t N_SET_GRAVITY = 0x469B4D7149A5CD26ULL;
    if (!nativeExists(N_SET_GRAVITY)) {
        static bool logged = false;
        if (!logged) {
            logged = true;
            logGame("gravity: SET_GRAVITY_LEVEL native not found in this game build");
        }
        return false;
    }
    callNative<void>(N_SET_GRAVITY, level);
    return true;
}

void setRandomPolice(bool on) {
    constexpr uint64_t N_RANDOM_COPS = 0xFDB2AC92EFD1974DULL;
    if (!nativeExists(N_RANDOM_COPS)) return;
    callNative<void>(N_RANDOM_COPS, on ? 0 : 1);  // native takes TRUE to allow random police
}

// Fallback gravity done by the menu itself, since SET_GRAVITY_LEVEL has no visible effect in this game build.
// While you (or the car you drive) are in the air, part of the downward pull is taken away:
// Low keeps 55%, Very Low 25%, None 8%. Jumping goes higher and falling is slower.
void gravityTick(Entity ped, int level, float dt) {
    if (level <= 0 || level > 3) return;
    if (!exists(ped)) return;
    const float scale = level == 1 ? 0.55f : (level == 2 ? 0.25f : 0.08f);
    Entity target = playerVehicle();
    if (!exists(target)) target = ped;
    if (!callNative<bool>(N_IS_ENTITY_IN_AIR, target)) return;
    Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, target, false);
    v.z += (1.0f - scale) * 9.81f * dt;
    callNative<void>(N_SET_ENTITY_VELOCITY, target, v);
}

void applyDensity(float trafficMult, float pedMult) {
    constexpr uint64_t N_VEH_DENSITY = 0x03D84ECC9F9C8B14ULL;
    constexpr uint64_t N_RAND_VEH_DENSITY = 0x6F1E15F3E06E2BBBULL;
    constexpr uint64_t N_PARKED_DENSITY = 0xC729E2B501205689ULL;
    constexpr uint64_t N_PED_DENSITY = 0x20E10293D13ADD21ULL;
    constexpr uint64_t N_SCENARIO_PED_DENSITY = 0x5E3FC76785AA9EBCULL;
    constexpr uint64_t N_AMBIENT_PED_DENSITY = 0x1DF591DA54F2AAC0ULL;
    constexpr uint64_t N_VEH_DENSITY_CAP = 0x5500241FDEFFE663ULL;
    if (trafficMult >= 0.0f) {
        // Values above 1.0 are clamped by the game unless the persistent cap is raised first.
        if (nativeExists(N_VEH_DENSITY_CAP)) callNative<void>(N_VEH_DENSITY_CAP, trafficMult > 1.0f ? trafficMult : 1.0f);
        if (nativeExists(N_VEH_DENSITY)) callNative<void>(N_VEH_DENSITY, trafficMult);
        if (nativeExists(N_RAND_VEH_DENSITY)) callNative<void>(N_RAND_VEH_DENSITY, trafficMult);
        if (nativeExists(N_PARKED_DENSITY)) callNative<void>(N_PARKED_DENSITY, trafficMult);
    }
    if (pedMult >= 0.0f) {
        if (nativeExists(N_PED_DENSITY)) callNative<void>(N_PED_DENSITY, pedMult);
        if (nativeExists(N_SCENARIO_PED_DENSITY)) callNative<void>(N_SCENARIO_PED_DENSITY, pedMult);
        if (nativeExists(N_AMBIENT_PED_DENSITY)) callNative<void>(N_AMBIENT_PED_DENSITY, pedMult);
    }
}

bool teleportToPos(Vector3 p) {
    Entity target = playerVehicle();
    if (!target.valid()) {
        target = playerPed();
        if (!exists(target)) return false;
    }
    rememberSpot();
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, p);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, p, false, false, false, 0.0f);
    return true;
}

// ---- Player, vehicle and world extras (hashes from profiles/natives.1.0.2.1.json) ----
constexpr uint64_t N_EXPLOSIVE_AMMO_CHEAT = 0xFC2FB742A0E6A6F3ULL;
constexpr uint64_t N_FORCE_PLAYER_CHEAT_FLAG = 0x080FFE81EDA3499EULL;
constexpr uint64_t N_DAMAGE_MODIFIER_FOR_TYPE = 0x382010F8E2E729CBULL;
constexpr uint64_t N_VEHICLE_FULLBEAM = 0x9408EC238C9C66B2ULL;
constexpr uint64_t N_VEHICLE_SPECIAL_LIGHTS = 0x1B9107B9A2DDFF65ULL;
constexpr uint64_t N_VEHICLE_ALL_LIGHTS_ON = 0x330984446DA4D737ULL;
constexpr uint64_t N_VEHICLE_INDICATOR_LIGHTS = 0x1561A233A564614AULL;
constexpr uint64_t N_WIND_SPEED = 0x23FB56602FF3D27DULL;
constexpr uint64_t N_SET_PUDDLE_OVERRIDE = 0x6A9F030D8D984D25ULL;
constexpr uint64_t N_CLEAR_PUDDLE_OVERRIDE = 0x3A56D3FE817FF82FULL;
constexpr uint64_t N_REMOVE_WETNESS = 0x35DECF1A3B15507BULL;
constexpr uint64_t N_OCEAN_BEAUFORT = 0x077EC09603F21411ULL;
constexpr uint64_t N_CLEAR_AREA = 0x15882A4EC477D569ULL;
constexpr uint64_t N_CLEAR_AREA_OF_PEDS = 0x13EF4B1E67AE2185ULL;

void setExplosiveAmmo(bool on) {
    if (!nativeExists(N_EXPLOSIVE_AMMO_CHEAT)) return;
    callNative<void>(N_EXPLOSIVE_AMMO_CHEAT, static_cast<uint32_t>(0), on);
}

void setFireAmmo(bool on) {
    if (!nativeExists(N_FORCE_PLAYER_CHEAT_FLAG)) return;
    callNative<void>(N_FORCE_PLAYER_CHEAT_FLAG, static_cast<uint32_t>(0), on);
}

void setOutgoingDamage(Entity ped, float mult) {
    if (!exists(ped) || !nativeExists(N_DAMAGE_MODIFIER_FOR_TYPE)) return;
    for (int type = 0; type <= 18; ++type)
        callNative<void>(N_DAMAGE_MODIFIER_FOR_TYPE, ped, type, mult);
}

void hornBoostTick(Entity veh, bool on, float dt) {
    if (!on || !exists(veh) || dt <= 0.0f) return;
    if (!keyIsDown('E')) return;
    if (callNative<bool>(N_IS_ENTITY_IN_AIR, veh)) return;
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, veh, false);
    const Vector3 fw = callNative<Vector3>(N_GET_ENTITY_FORWARD_VECTOR, veh);
    float fwd = v.x * fw.x + v.y * fw.y;
    if (fwd < 0.0f) fwd = 0.0f;
    const float cap = 68.0f;
    float target = fwd + 34.0f * dt;
    if (target > cap) target = cap;
    if (target <= fwd + 0.01f) return;
    callNative<void>(N_SET_VEHICLE_FORWARD_SPEED, veh, target, false);
}

void highBeamTick(Entity veh, bool on) {
    static Entity s_veh{};
    if (!nativeExists(N_VEHICLE_FULLBEAM)) return;
    if (!on) {
        if (exists(s_veh)) callNative<void>(N_VEHICLE_FULLBEAM, s_veh, false);
        s_veh = {};
        return;
    }
    if (!exists(veh)) return;
    if (veh != s_veh) {
        if (exists(s_veh)) callNative<void>(N_VEHICLE_FULLBEAM, s_veh, false);
        s_veh = veh;
    }
    callNative<void>(N_VEHICLE_FULLBEAM, veh, true);
}

void lightShowTick(Entity veh, bool on, float dt) {
    static Entity s_veh{};
    static bool s_active = false;
    static float s_t = 0.0f;
    static bool s_phase = false;
    auto offVeh = [](Entity v) {
        if (!exists(v)) return;
        if (nativeExists(N_VEHICLE_SPECIAL_LIGHTS)) callNative<void>(N_VEHICLE_SPECIAL_LIGHTS, v, false);
        if (nativeExists(N_VEHICLE_FULLBEAM)) callNative<void>(N_VEHICLE_FULLBEAM, v, false);
        if (nativeExists(N_VEHICLE_ALL_LIGHTS_ON)) callNative<void>(N_VEHICLE_ALL_LIGHTS_ON, v, false);
        if (nativeExists(N_VEHICLE_INDICATOR_LIGHTS)) {
            callNative<void>(N_VEHICLE_INDICATOR_LIGHTS, v, true, false);
            callNative<void>(N_VEHICLE_INDICATOR_LIGHTS, v, false, false);
        }
    };
    if (!on) {
        if (s_active && exists(s_veh)) offVeh(s_veh);
        s_active = false;
        s_veh = {};
        s_t = 0.0f;
        s_phase = false;
        return;
    }
    if (!exists(veh)) return;
    if (!s_active || veh != s_veh) {
        if (s_active && exists(s_veh)) offVeh(s_veh);
        s_veh = veh;
        s_active = true;
        s_t = 0.0f;
        s_phase = false;
        if (nativeExists(N_VEHICLE_SPECIAL_LIGHTS)) callNative<void>(N_VEHICLE_SPECIAL_LIGHTS, veh, true);
        if (nativeExists(N_VEHICLE_FULLBEAM)) callNative<void>(N_VEHICLE_FULLBEAM, veh, true);
        if (nativeExists(N_VEHICLE_ALL_LIGHTS_ON)) callNative<void>(N_VEHICLE_ALL_LIGHTS_ON, veh, false);
    }
    s_t += dt;
    if (s_t < 0.22f) return;
    s_t = 0.0f;
    s_phase = !s_phase;
    if (nativeExists(N_VEHICLE_FULLBEAM)) callNative<void>(N_VEHICLE_FULLBEAM, veh, s_phase);
    if (nativeExists(N_VEHICLE_INDICATOR_LIGHTS)) {
        callNative<void>(N_VEHICLE_INDICATOR_LIGHTS, veh, true, s_phase);
        callNative<void>(N_VEHICLE_INDICATOR_LIGHTS, veh, false, !s_phase);
    }
}

void setWindSpeed(float mps) {
    if (nativeExists(N_WIND_SPEED)) callNative<void>(N_WIND_SPEED, mps);
}

void setPuddleOverride(float level) {
    if (level < 0.0f) {
        if (nativeExists(N_CLEAR_PUDDLE_OVERRIDE)) callNative<void>(N_CLEAR_PUDDLE_OVERRIDE);
        return;
    }
    if (nativeExists(N_SET_PUDDLE_OVERRIDE)) callNative<void>(N_SET_PUDDLE_OVERRIDE, level);
    if (level <= 0.001f && nativeExists(N_REMOVE_WETNESS)) callNative<void>(N_REMOVE_WETNESS);
}

void setOceanBeaufort(int scale, bool immediate) {
    if (!nativeExists(N_OCEAN_BEAUFORT)) return;
    if (scale < -1) scale = -1;
    if (scale > 12) scale = 12;
    callNative<void>(N_OCEAN_BEAUFORT, scale, immediate);
}

bool clearAreaNearPlayer(float radius) {
    Entity ped = playerPed();
    if (!exists(ped) || !nativeExists(N_CLEAR_AREA)) return false;
    const Vector3 p = coords(ped);
    callNative<void>(N_CLEAR_AREA, p, radius, static_cast<uint64_t>(0));
    return true;
}

bool clearPedsNearPlayer(float radius) {
    Entity ped = playerPed();
    if (!exists(ped) || !nativeExists(N_CLEAR_AREA_OF_PEDS)) return false;
    const Vector3 p = coords(ped);
    callNative<void>(N_CLEAR_AREA_OF_PEDS, p, radius, false, false, false);
    return true;
}

// ---- Powers, teleport and vehicle extras (hashes from profiles/natives.1.0.2.1.json) ----
constexpr uint64_t N_IS_PED_PERFORMING_MELEE = 0x0667F0282335E6E2ULL;
constexpr uint64_t N_IS_PED_FALLING = 0x0E3B205C046D5EFDULL;
constexpr uint64_t N_ADD_EXPLOSION = 0x6256DACF8290A709ULL;
constexpr uint64_t N_GET_PLAYERS_LAST_VEHICLE = 0xF4F4E615D069188DULL;
constexpr uint64_t N_GET_APPROX_HEIGHT_FOR_POINT = 0x12754704D63DB404ULL;
constexpr uint64_t N_IS_POINT_ON_ROAD = 0x03AC94F6EDA40B54ULL;
constexpr uint64_t N_FIND_CLOSEST_NAVMESH = 0x46B2A15AF2D22DCFULL;
constexpr uint64_t N_PLACE_ENTITY_ON_GROUND = 0x6188D2D66A786EC4ULL;

// Camera forward vector (x, y, z). In this game GET_GAMEPLAY_CAM_ROT(2)
// returns the angles in radians, so use them as they are.
Vector3 camForward() {
    const Vector3 r = camRot();
    const float rx = r.x, rz = r.z;
    const float cp = std::cos(rx);
    Vector3 f{};
    f.x = -std::sin(rz) * cp;
    f.y = std::cos(rz) * cp;
    f.z = std::sin(rx);
    return f;
}

namespace {
constexpr uint64_t N_GET_PED_NEARBY_PEDS = 0x8173B594DC070A03ULL;
constexpr uint64_t N_GET_PED_NEARBY_VEHICLES = 0x05DEF27D30079634ULL;
constexpr uint64_t N_GET_MELEE_TARGET_FOR_PED = 0xED6802C6E75C1611ULL;

bool readableMem(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
}

template <typename Fill, typename Accept>
bool scanNearbyList(Fill fill, Accept accept) {
    alignas(16) uint64_t buf[8] = {};
    fill(reinterpret_cast<Any>(buf));
    uint64_t arr = buf[0];
    if (!readableMem(arr, 0x30)) return false;
    const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
    uint64_t count = q[2];
    if (count > 512) return false;
    if (count == 0) return true;
    if (!readableMem(arr + 0x28, static_cast<size_t>(count) * 16)) return false;
    for (uint64_t i = 0; i < count; ++i) {
        Entity e{};
        e.a = q[5 + i * 2];
        e.b = q[6 + i * 2];
        if (e.valid()) accept(e);
    }
    return true;
}
}  // namespace

// Findings from the old working source: IS_PED_PERFORMING_MELEE_ACTION takes 3
// arguments (a 1-argument call never fired). A punch is found by the melee
// target and by a nearby person's health dropping while close to you.
void explosivePunchTick(Entity ped, bool on, float dt) {
    (void)dt;
    struct Seen {
        Entity e{};
        int hp = -1;
    };
    static Seen s_seen[16];
    static int s_n = 0;
    static ULONGLONG s_next = 0;
    if (!on || !exists(ped) || !callNative<bool>(N_IS_PED_ON_FOOT, ped)) {
        s_n = 0;
        return;
    }
    if (!nativeExists(N_ADD_EXPLOSION)) {
        s_n = 0;
        return;
    }
    const ULONGLONG now = GetTickCount64();
    const Vector3 p = coords(ped);
    bool struck = false;
    Vector3 hitAt{};
    bool haveHit = false;
    // A locked melee target.
    if (nativeExists(N_GET_MELEE_TARGET_FOR_PED)) {
        const Entity t = callNative<Entity>(N_GET_MELEE_TARGET_FOR_PED, ped);
        if (t.valid() && t != ped && exists(t)) {
            const Vector3 tp = coords(t);
            const float d = std::sqrt((tp.x - p.x) * (tp.x - p.x) + (tp.y - p.y) * (tp.y - p.y) + (tp.z - p.z) * (tp.z - p.z));
            if (d < 5.0f) {
                struck = true;
                hitAt = tp;
                haveHit = true;
            }
        }
    }
    // Health drop of a person close to you: the punch landed.
    Seen next[16];
    int nn = 0;
    if (nativeExists(N_GET_PED_NEARBY_PEDS)) {
        scanNearbyList([&](Any buf) { callNative<void>(N_GET_PED_NEARBY_PEDS, ped, buf, -1); },
                       [&](const Entity& e) {
                           if (nn >= 16 || e == ped || !exists(e)) return;
                           const Vector3 ep = coords(e);
                           const float dx = ep.x - p.x, dy = ep.y - p.y, dz = ep.z - p.z;
                           if (dx * dx + dy * dy + dz * dz > 16.0f) return;
                           const int hp = callNative<int32_t>(N_GET_ENTITY_HEALTH, e);
                           bool known = false;
                           for (int i = 0; i < s_n; ++i) {
                               if (s_seen[i].e != e) continue;
                               known = true;
                               if (s_seen[i].hp > 0 && hp < s_seen[i].hp) {
                                   struck = true;
                                   hitAt = ep;
                                   haveHit = true;
                               }
                               break;
                           }
                           (void)known;
                           next[nn].e = e;
                           next[nn].hp = hp;
                           ++nn;
                       });
    }
    for (int i = 0; i < nn; ++i) s_seen[i] = next[i];
    s_n = nn;
    if (!struck || now < s_next) return;
    if (!haveHit) {
        const Vector3 f = camForward();
        hitAt = Vector3{p.x + f.x * 2.6f, p.y + f.y * 2.6f, p.z + 0.4f, 0.0f};
    }
    hitAt.z += 0.4f;
    callNative<void>(N_ADD_EXPLOSION, hitAt, 0, 0.85f, true, false, 0.25f);
    s_next = now + 650;
    logGame("punch: blast");
}

// The game ignores SET_ENTITY_VELOCITY on a ped a moment after it moves. A push
// (APPLY_FORCE_TO_ENTITY) still works, so every power below pushes each frame.
namespace {
float clampF(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

void pushForce(Entity ped, Vector3 f) {
    Vector3 off{};
    callNative<void>(N_APPLY_FORCE_TO_ENTITY, ped, 1, f, off, 0, true, true, true, false, true);
}

void pushVehicle(Entity veh, Vector3 f) {
    callNative<void>(N_APPLY_FORCE_CENTER, veh, 1, f, false, false, true, false);
}
}  // namespace

void airGlideTick(Entity ped, bool on, float dt) {
    static bool s_logged = false;
    static float ix = 0.0f, iy = 0.0f, iz = 0.0f;
    const bool active = on && exists(ped) && keyIsDown(VK_SPACE) && callNative<bool>(N_IS_PED_ON_FOOT, ped) &&
                        (callNative<bool>(N_IS_ENTITY_IN_AIR, ped) ||
                         (nativeExists(N_IS_PED_FALLING) && callNative<bool>(N_IS_PED_FALLING, ped)));
    if (!active) {
        s_logged = false;
        ix = iy = iz = 0.0f;
        return;
    }
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
    if (v.z > 0.5f) {
        s_logged = false;
        return;
    }
    const float dtc = clampF(dt, 0.001f, 0.05f);
    const Vector3 f = camForward();
    const float tx = f.x * 11.0f, ty = f.y * 11.0f, tz = -2.2f;
    const float ex = tx - v.x, ey = ty - v.y, ez = tz - v.z;
    ix = clampF(ix + ex * dtc, -25.0f, 25.0f);
    iy = clampF(iy + ey * dtc, -25.0f, 25.0f);
    iz = clampF(iz + ez * dtc, -25.0f, 25.0f);
    Vector3 push{};
    push.x = clampF(0.8f * ex + 3.0f * ix, -20.0f, 20.0f);
    push.y = clampF(0.8f * ey + 3.0f * iy, -20.0f, 20.0f);
    push.z = clampF(0.8f * ez + 3.0f * iz, -20.0f, 20.0f);
    pushForce(ped, push);
    if (!s_logged) {
        s_logged = true;
        logGame("glide: start");
    }
}

namespace {
bool s_dash = false;
ULONGLONG s_dashEnd = 0, s_dashNext = 0;
float s_dashIx = 0.0f, s_dashIy = 0.0f, s_dashIz = 0.0f;
}  // namespace

bool velocityDash(Entity ped) {
    if (!exists(ped)) return false;
    if (!callNative<bool>(N_IS_PED_ON_FOOT, ped)) return false;
    const ULONGLONG now = GetTickCount64();
    if (now < s_dashNext) return false;
    const Vector3 f = camForward();
    callNative<void>(N_SET_PED_CAN_RAGDOLL, ped, false);
    Vector3 v{f.x * 26.0f, f.y * 26.0f, clampF(f.z * 10.0f + 2.0f, -6.0f, 8.0f), 0.0f};
    callNative<void>(N_SET_ENTITY_VELOCITY, ped, v);
    s_dash = true;
    s_dashEnd = now + 240;
    s_dashNext = now + 850;
    s_dashIx = s_dashIy = s_dashIz = 0.0f;
    logGame("dash: 26 m/s");
    return true;
}

void dashTick(Entity ped, float dt) {
    if (!s_dash) return;
    const ULONGLONG now = GetTickCount64();
    if (!exists(ped) || !callNative<bool>(N_IS_PED_ON_FOOT, ped) || now >= s_dashEnd) {
        s_dash = false;
        return;
    }
    const float dtc = clampF(dt, 0.001f, 0.05f);
    const Vector3 f = camForward();
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
    const float tx = f.x * 24.0f, ty = f.y * 24.0f, tz = clampF(f.z * 10.0f + 2.0f, -6.0f, 8.0f);
    const float ex = tx - v.x, ey = ty - v.y, ez = tz - v.z;
    s_dashIx = clampF(s_dashIx + ex * dtc, -25.0f, 25.0f);
    s_dashIy = clampF(s_dashIy + ey * dtc, -25.0f, 25.0f);
    s_dashIz = clampF(s_dashIz + ez * dtc, -25.0f, 25.0f);
    Vector3 push{};
    push.x = clampF(0.8f * ex + 4.0f * s_dashIx, -20.0f, 20.0f);
    push.y = clampF(0.8f * ey + 4.0f * s_dashIy, -20.0f, 20.0f);
    push.z = clampF(0.8f * ez + 4.0f * s_dashIz, -20.0f, 20.0f);
    pushForce(ped, push);
}

bool teleportToNearestRoad() {
    Entity target = playerVehicle();
    if (!target.valid()) target = playerPed();
    if (!exists(target)) return false;
    const Vector3 p = coords(target);
    const float h = heading(target);
    Vector3 dest{};
    bool found = false;
    if (nativeExists(N_GET_APPROX_HEIGHT_FOR_POINT) && nativeExists(N_IS_POINT_ON_ROAD)) {
        static const float kRadii[] = {10.0f, 22.0f, 38.0f, 60.0f, 90.0f};
        constexpr int kDirs = 8;
        const float step = 6.28318530718f / static_cast<float>(kDirs);
        for (float radius : kRadii) {
            for (int i = 0; i < kDirs && !found; ++i) {
                const float a = static_cast<float>(i) * step;
                const float cx = p.x + std::cos(a) * radius;
                const float cy = p.y + std::sin(a) * radius;
                float cz = callNative<float>(N_GET_APPROX_HEIGHT_FOR_POINT, cx, cy);
                if (!std::isfinite(cz) || cz < -100.0f || cz > 2000.0f) cz = p.z;
                if (callNative<bool>(N_IS_POINT_ON_ROAD, Vector3{cx, cy, cz, 0.0f})) {
                    dest = Vector3{cx, cy, cz + 0.5f, 0.0f};
                    found = true;
                }
            }
            if (found) break;
        }
    }
    if (!found && nativeExists(N_FIND_CLOSEST_NAVMESH)) {
        const Vector3 r = callNative<Vector3>(N_FIND_CLOSEST_NAVMESH, p, 120.0f, 0);
        if (std::isfinite(r.x) && std::isfinite(r.y) && std::isfinite(r.z) &&
            (std::fabs(r.x) > 0.01f || std::fabs(r.y) > 0.01f || std::fabs(r.z) > 0.01f)) {
            dest = Vector3{r.x, r.y, r.z + 0.5f, 0.0f};
            found = true;
        }
    }
    if (!found) return false;
    rememberSpot();
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, dest);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, dest, false, false, false, h);
    if (callNative<bool>(N_IS_ENTITY_A_VEHICLE, target)) {
        callNative<bool>(N_SET_VEHICLE_ON_GROUND_PROPERLY, target, false, 0, false);
    } else if (nativeExists(N_PLACE_ENTITY_ON_GROUND)) {
        callNative<bool>(N_PLACE_ENTITY_ON_GROUND, target, false);
    }
    logGame("road: teleported");
    return true;
}

bool bringLastVehicle() {
    Entity ped = playerPed();
    if (!exists(ped)) return false;
    if (!nativeExists(N_GET_PLAYERS_LAST_VEHICLE)) return false;
    const Entity veh = callNative<Entity>(N_GET_PLAYERS_LAST_VEHICLE);
    if (!exists(veh)) return false;
    const Vector3 p = coords(ped);
    const float h = heading(ped);
    Vector3 dest{};
    dest.x = p.x - std::sin(h) * 5.0f;
    dest.y = p.y + std::cos(h) * 5.0f;
    dest.z = p.z;
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, dest);
    const Vector3 stop{0.0f, 0.0f, 0.0f, 0.0f};
    callNative<void>(N_SET_ENTITY_VELOCITY, veh, stop);
    callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, veh, dest, false, false, false, h);
    callNative<bool>(N_SET_VEHICLE_ON_GROUND_PROPERLY, veh, false, 0, false);
    unlockVehicleEntity(veh);
    logGame("vehicle: brought last vehicle to player");
    return true;
}

void vehicleInvisibleTick(Entity veh, bool on) {
    static Entity s_veh{};
    static bool s_hidden = false;
    if (!on) {
        if (s_hidden && exists(s_veh)) callNative<void>(N_SET_ENTITY_VISIBLE, s_veh, true);
        s_veh = {};
        s_hidden = false;
        return;
    }
    if (!exists(veh)) return;
    if (veh != s_veh) {
        if (s_hidden && exists(s_veh)) callNative<void>(N_SET_ENTITY_VISIBLE, s_veh, true);
        s_veh = veh;
    }
    callNative<void>(N_SET_ENTITY_VISIBLE, veh, false);
    s_hidden = true;
}

// ---- Weapon and combat (hashes from profiles/natives.1.0.2.1.json) ----
constexpr uint64_t N_IS_PED_SHOOTING = 0x32F80E5ECB9E97D7ULL;
constexpr uint64_t N_GET_GAMEPLAY_CAM_COORD = 0xF467A691A6ACDFDFULL;
constexpr uint64_t N_FORCE_LIGHTNING_STRIKE_AT = 0x2E86A683986BCAC8ULL;
constexpr uint64_t N_SMASH_VEHICLE_WINDOW = 0x6E20D1C36CF323AEULL;

void gunModesTick(Entity ped, bool explosion, bool lightning, bool teleport) {
    static bool s_wasShooting = false;
    static ULONGLONG s_next = 0;
    const bool any = (explosion || lightning || teleport) && exists(ped);
    if (!any || !nativeExists(N_IS_PED_SHOOTING) || !nativeExists(N_GET_GAMEPLAY_CAM_COORD)) {
        s_wasShooting = false;
        return;
    }
    const bool shooting = callNative<bool>(N_IS_PED_SHOOTING, ped);
    const ULONGLONG now = GetTickCount64();
    if (shooting && !s_wasShooting && now >= s_next) {
        const Vector3 c = callNative<Vector3>(N_GET_GAMEPLAY_CAM_COORD);
        const Vector3 f = camForward();
        constexpr float kRange = 35.0f;
        const Vector3 at{c.x + f.x * kRange, c.y + f.y * kRange, c.z + f.z * kRange, 0.0f};
        if (explosion) {
            if (nativeExists(N_ADD_EXPLOSION)) {
                callNative<void>(N_ADD_EXPLOSION, at, 0, 0.85f, true, false, 0.25f);
                logGame("gun: explosion at aim point");
            }
        } else if (lightning) {
            if (nativeExists(N_FORCE_LIGHTNING_STRIKE_AT)) {
                callNative<void>(N_FORCE_LIGHTNING_STRIKE_AT, at);
                if (nativeExists(N_FORCE_LIGHTNING_FLASH)) callNative<void>(N_FORCE_LIGHTNING_FLASH);
                logGame("gun: lightning at aim point");
            }
        } else if (teleport) {
            Entity target = playerVehicle();
            if (!target.valid()) target = ped;
            if (exists(target)) {
                callNative<void>(N_REQUEST_COLLISION_AT_COORD, at);
                const Vector3 dest{at.x, at.y, at.z + 1.0f, 0.0f};
                callNative<void>(N_SET_ENTITY_COORDS_NO_OFFSET, target, dest, false, false, false, 0.0f);
                logGame("gun: teleported to aim point");
            }
        }
        s_next = now + 300;
    }
    s_wasShooting = shooting;
}

bool smashVehicleWindows() {
    Entity veh = playerVehicle();
    if (!exists(veh) || !nativeExists(N_SMASH_VEHICLE_WINDOW)) return false;
    for (int i = 0; i < 8; ++i) callNative<void>(N_SMASH_VEHICLE_WINDOW, veh, i);
    return true;
}

// ---- Gravity, weather and traffic extras (hashes from profiles/natives.1.0.2.1.json) ----
constexpr uint64_t N_SET_ENTITY_HAS_GRAVITY = 0x5EF7C058F31248D7ULL;
constexpr uint64_t N_SET_VEHICLE_GRAVITY = 0x588ADBCC60B33179ULL;
constexpr uint64_t N_CREATE_GRAVITY_WELL = 0xCF8DF71A16CBEA4CULL;
constexpr uint64_t N_DELETE_GRAVITY_WELL = 0xB43F5E0F3C2A7E5CULL;
constexpr uint64_t N_SET_WEATHER_FROZEN = 0x247EEB5028B53208ULL;
constexpr uint64_t N_INSTANTLY_FILL_PED_POP = 0xF06B837EB8A6338CULL;
constexpr uint64_t N_INSTANTLY_FILL_VEH_POP = 0xCFD94ED0E00FF24BULL;
constexpr uint64_t N_SET_PED_GRAVITY = 0x495269F5600BB849ULL;

void zeroGravityTick(Entity ped, bool on, float dt) {
    if (!exists(ped)) return;
    Entity veh = playerVehicle();
    static Entity s_ped{}, s_veh{};
    static bool s_active = false;
    static bool s_thrustLogged = false;
    static float iz = 0.0f;
    auto pedGravity = [](Entity p, bool has) {
        if (!exists(p)) return;
        if (nativeExists(N_SET_ENTITY_HAS_GRAVITY)) callNative<void>(N_SET_ENTITY_HAS_GRAVITY, p, has);
    };
    if (!on) {
        if (s_active) {
            pedGravity(s_ped, true);
            if (exists(s_veh) && nativeExists(N_SET_VEHICLE_GRAVITY))
                callNative<void>(N_SET_VEHICLE_GRAVITY, s_veh, true);
            if (ped != s_ped) pedGravity(ped, true);
            if (exists(veh) && veh != s_veh && nativeExists(N_SET_VEHICLE_GRAVITY))
                callNative<void>(N_SET_VEHICLE_GRAVITY, veh, true);
            logGame("zerog: off");
        }
        s_active = false;
        s_thrustLogged = false;
        iz = 0.0f;
        s_ped = {};
        s_veh = {};
        return;
    }
    if (!nativeExists(N_SET_ENTITY_HAS_GRAVITY)) return;
    if (!s_active) {
        logGame("zerog: on");
        callNative<void>(N_SET_PED_CAN_RAGDOLL, ped, true);
    }
    if (exists(s_ped) && s_ped != ped) pedGravity(s_ped, true);
    pedGravity(ped, false);
    s_ped = ped;
    if (exists(s_veh) && s_veh != veh && nativeExists(N_SET_VEHICLE_GRAVITY))
        callNative<void>(N_SET_VEHICLE_GRAVITY, s_veh, true);
    if (exists(veh)) {
        if (nativeExists(N_SET_VEHICLE_GRAVITY)) callNative<void>(N_SET_VEHICLE_GRAVITY, veh, false);
        s_veh = veh;
        s_thrustLogged = false;
        iz = 0.0f;
    } else {
        s_veh = {};
        if (keyIsDown(VK_SPACE)) {
            // The game drops SET_ENTITY_VELOCITY on a ped: float up with a push each frame.
            const float dtc = clampF(dt, 0.001f, 0.05f);
            const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
            const float ez = 4.0f - v.z;
            iz = clampF(iz + ez * dtc, 0.0f, 20.0f);
            const float fz = clampF(0.8f * ez + 4.0f * iz, 0.0f, 20.0f);
            Vector3 push{0.0f, 0.0f, fz, 0.0f};
            pushForce(ped, push);
            if (!s_thrustLogged) {
                s_thrustLogged = true;
                logGame("zerog: float up");
            }
        } else {
            s_thrustLogged = false;
            iz = 0.0f;
        }
    }
    s_active = true;
}

// Gravity Well: the game has no working create-gravity-well call on this build
// (it always failed), so the well pulls nearby peds & vehicles with pushes.
namespace {
struct WellState {
    bool active = false;
    Vector3 center{};
    ULONGLONG endAt = 0, nextScan = 0;
    Entity peds[16]{};
    int np = 0;
    Entity vehs[8]{};
    int nv = 0;
};
WellState g_well;
}  // namespace

bool spawnGravityWell() {
    Entity ped = playerPed();
    if (!exists(ped)) return false;
    // The well pulls nearby peds & vehicles with pushes.
    clearGravityWell();
    Vector3 o = coords(ped);
    if (nativeExists(N_GET_GAMEPLAY_CAM_COORD)) o = callNative<Vector3>(N_GET_GAMEPLAY_CAM_COORD);
    const Vector3 f = camForward();
    g_well.center.x = o.x + f.x * 14.0f;
    g_well.center.y = o.y + f.y * 14.0f;
    g_well.center.z = o.z + f.z * 14.0f + 1.0f;
    g_well.endAt = GetTickCount64() + 8000;
    g_well.nextScan = 0;
    g_well.np = g_well.nv = 0;
    g_well.active = true;
    logGame("gravity: well spawned");
    return true;
}

void clearGravityWell() {
    if (g_well.active) logGame("gravity: well ended");
    g_well.active = false;
    g_well.np = g_well.nv = 0;
}

void gravityWellTick(float dt) {
    (void)dt;
    if (!g_well.active) return;
    const ULONGLONG now = GetTickCount64();
    if (now >= g_well.endAt) {
        clearGravityWell();
        return;
    }
    Entity self = playerPed();
    if (!exists(self)) return;
    const Vector3 c = g_well.center;
    constexpr float kRadius = 28.0f;
    if (now >= g_well.nextScan) {
        g_well.nextScan = now + 150;
        g_well.np = 0;
        g_well.nv = 0;
        if (nativeExists(N_GET_PED_NEARBY_PEDS)) {
            scanNearbyList([&](Any buf) { callNative<void>(N_GET_PED_NEARBY_PEDS, self, buf, -1); },
                           [&](const Entity& e) {
                               if (g_well.np >= 16 || e == self || !exists(e)) return;
                               const Vector3 p = coords(e);
                               const float dx = p.x - c.x, dy = p.y - c.y, dz = p.z - c.z;
                               if (dx * dx + dy * dy + dz * dz <= kRadius * kRadius) g_well.peds[g_well.np++] = e;
                           });
        }
        if (nativeExists(N_GET_PED_NEARBY_VEHICLES)) {
            const Entity myVeh = playerVehicle();
            scanNearbyList([&](Any buf) { callNative<void>(N_GET_PED_NEARBY_VEHICLES, self, buf); },
                           [&](const Entity& e) {
                               if (g_well.nv >= 8 || (myVeh.valid() && e == myVeh) || !exists(e)) return;
                               const Vector3 p = coords(e);
                               const float dx = p.x - c.x, dy = p.y - c.y, dz = p.z - c.z;
                               if (dx * dx + dy * dy + dz * dz <= kRadius * kRadius) g_well.vehs[g_well.nv++] = e;
                           });
        }
    }
    for (int i = 0; i < g_well.np; ++i) {
        const Entity e = g_well.peds[i];
        if (!exists(e)) continue;
        const Vector3 p = coords(e);
        const float dx = c.x - p.x, dy = c.y - p.y, dz = c.z - p.z;
        float d = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (d < 1.2f || d > kRadius) continue;
        Vector3 f{dx / d * 8.0f, dy / d * 8.0f, dz / d * 8.0f + 1.2f, 0.0f};
        pushForce(e, f);
    }
    for (int i = 0; i < g_well.nv; ++i) {
        const Entity e = g_well.vehs[i];
        if (!exists(e)) continue;
        const Vector3 p = coords(e);
        const float dx = c.x - p.x, dy = c.y - p.y, dz = c.z - p.z;
        float d = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (d < 1.5f || d > kRadius) continue;
        Vector3 f{dx / d * 6.0f, dy / d * 6.0f, dz / d * 6.0f + 0.8f, 0.0f};
        pushVehicle(e, f);
    }
}

void setWeatherFrozen(bool on) {
    if (nativeExists(N_SET_WEATHER_FROZEN)) callNative<void>(N_SET_WEATHER_FROZEN, on);
}

constexpr uint64_t N_CLEAR_WEATHER_PERSIST = 0xECE1B51627A201A3ULL;
constexpr uint64_t N_FLEE_PEDS = 0xD0E214F52A3E6759ULL;
constexpr uint64_t N_FOW_REVEAL = 0xA99134918CCB7BFDULL;
constexpr uint64_t N_FOW_UPDATE = 0x0815AC2C9CD55EF4ULL;
constexpr uint32_t kFogMap = 0x36548962u;
constexpr float kFowX0 = -10500.0f, kFowX1 = 3800.0f, kFowY0 = -8700.0f, kFowY1 = 9600.0f, kFowStep = 25.0f;
int g_fowIx = 0, g_fowIy = 0;
bool g_fowOn = false;

void clearWeatherOverride() {
    if (nativeExists(N_CLEAR_WEATHER_PERSIST)) callNative<void>(N_CLEAR_WEATHER_PERSIST);
    setWeatherFrozen(false);
}

void setAllRandomPedsFlee(Entity ped) {
    if (exists(ped) && nativeExists(N_FLEE_PEDS)) callNative<void>(N_FLEE_PEDS, ped);
}

bool revealMapStart() {
    if (!nativeExists(N_FOW_REVEAL) || !nativeExists(N_FOW_UPDATE)) return false;
    g_fowIx = 0;
    g_fowIy = 0;
    g_fowOn = true;
    return true;
}

void revealMapStop() { g_fowOn = false; }

// Sends map fog reveal points for up to budgetMs milliseconds. True when the map is done.
bool revealMapTick(int budgetMs) {
    if (!g_fowOn) return true;
    const int nx = static_cast<int>((kFowX1 - kFowX0) / kFowStep) + 1;
    const int ny = static_cast<int>((kFowY1 - kFowY0) / kFowStep) + 1;
    const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(budgetMs < 1 ? 1 : budgetMs);
    int sent = 0;
    while (g_fowIy < ny) {
        for (; g_fowIx < nx; ++g_fowIx) {
            Vector3 p{};
            p.x = kFowX0 + static_cast<float>(g_fowIx) * kFowStep;
            p.y = kFowY0 + static_cast<float>(g_fowIy) * kFowStep;
            p.z = 0.0f;
            callNative<void>(N_FOW_REVEAL, p, kFogMap);
            if (((++sent) & 63) == 0 && GetTickCount64() >= end) return false;
        }
        g_fowIx = 0;
        ++g_fowIy;
    }
    callNative<void>(N_FOW_UPDATE, true, kFogMap);
    g_fowOn = false;
    return true;
}

bool fillPopulation() {
    bool ok = false;
    if (nativeExists(N_INSTANTLY_FILL_VEH_POP)) {
        callNative<void>(N_INSTANTLY_FILL_VEH_POP);
        ok = true;
    }
    if (nativeExists(N_INSTANTLY_FILL_PED_POP)) {
        callNative<void>(N_INSTANTLY_FILL_PED_POP);
        ok = true;
    }
    return ok;
}

// ---- Batch: powers fix and movement extras ----
constexpr uint64_t N_DELETE_ALL_TRAINS = 0x7A0E80085CEDF5ECULL;

namespace {
bool s_leap = false, s_leapAir = false;
float s_leapZ0 = 0.0f, s_leapH = 0.0f, s_leapT = 0.0f, s_leapIz = 0.0f;
}  // namespace

bool launchUp(Entity ped, float speed) {
    if (!exists(ped)) return false;
    if (!callNative<bool>(N_IS_PED_ON_FOOT, ped)) return false;
    // speed is the leap height in metres.
    const float h = speed < 3.0f ? 3.0f : speed;
    const float up = std::sqrt(2.0f * 9.81f * h);
    callNative<void>(N_SET_PED_CAN_RAGDOLL, ped, false);
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
    const Vector3 nv{v.x, v.y, up, 0.0f};
    callNative<void>(N_SET_ENTITY_VELOCITY, ped, nv);
    s_leap = true;
    s_leapAir = false;
    s_leapZ0 = coords(ped).z;
    s_leapH = h;
    s_leapT = 0.0f;
    s_leapIz = 0.0f;
    logGame("power: sky leap");
    return true;
}

void skyLeapTick(Entity ped, float dt) {
    if (!s_leap) return;
    if (!exists(ped) || !callNative<bool>(N_IS_PED_ON_FOOT, ped)) {
        s_leap = false;
        return;
    }
    const bool air = callNative<bool>(N_IS_ENTITY_IN_AIR, ped) ||
                     (nativeExists(N_IS_PED_FALLING) && callNative<bool>(N_IS_PED_FALLING, ped));
    if (!s_leapAir) {
        s_leapT += dt;
        if (!air) {
            // The game takes SET_ENTITY_VELOCITY for only a moment after take-off.
            const float up = std::sqrt(2.0f * 9.81f * s_leapH);
            const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
            const Vector3 nv{v.x, v.y, up, 0.0f};
            callNative<void>(N_SET_ENTITY_VELOCITY, ped, nv);
            if (s_leapT > 0.5f) s_leap = false;
            return;
        }
        s_leapAir = true;
        s_leapT = 0.0f;
    }
    if (!air) {
        s_leap = false;
        return;
    }
    const float dtc = clampF(dt, 0.001f, 0.05f);
    const float z = coords(ped).z;
    const float rem = s_leapH - (z - s_leapZ0);
    if (rem <= 0.3f) {
        s_leapIz = 0.0f;
        return;
    }
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
    const float want = std::sqrt(2.0f * 9.81f * rem);
    float ez = want - v.z;
    if (ez < 0.0f) ez = 0.0f;
    s_leapIz = clampF(s_leapIz + ez * dtc, 0.0f, 20.0f);
    const float fz = clampF(0.8f * ez + 4.0f * s_leapIz, 0.0f, 20.0f);
    if (fz > 0.0f) {
        Vector3 push{0.0f, 0.0f, fz, 0.0f};
        pushForce(ped, push);
    }
}

bool teleportToAimPoint() {
    Entity target = playerVehicle();
    if (!target.valid()) target = playerPed();
    if (!exists(target)) return false;
    if (!nativeExists(N_GET_GAMEPLAY_CAM_COORD)) return false;
    const Vector3 o = callNative<Vector3>(N_GET_GAMEPLAY_CAM_COORD);
    const Vector3 f = camForward();
    Vector3 dest{o.x + f.x * 40.0f, o.y + f.y * 40.0f, o.z + f.z * 40.0f, 0.0f};
    if (nativeExists(N_GET_APPROX_HEIGHT_FOR_POINT)) {
        const float gz = callNative<float>(N_GET_APPROX_HEIGHT_FOR_POINT, dest.x, dest.y);
        if (std::isfinite(gz) && gz > -100.0f && gz < 2000.0f && gz > dest.z - 80.0f) dest.z = gz + 1.0f;
    }
    callNative<void>(N_REQUEST_COLLISION_AT_COORD, dest);
    logGame("teleport: aim point");
    return teleportToPos(dest);
}

bool deleteAllTrains() {
    if (!nativeExists(N_DELETE_ALL_TRAINS)) return false;
    callNative<void>(N_DELETE_ALL_TRAINS);
    return true;
}

// ---- Jiggle physics (BODY menu) ----
// Breast & butt bones are moved a few millimetres by damped springs as the body moves,
// through ViceHook's bone transform. area: 0 breasts & butt, 1 breasts only, 2 butt only.
namespace {
int boneTagOf(const char* name) {
    uint32_t h = 0;
    for (; *name; ++name) {
        h = (h << 4) + static_cast<uint8_t>(*name >= 'a' && *name <= 'z' ? *name - 32 : *name);
        const uint32_t top = h & 0xF0000000u;
        h = (h ^ (top >> 24)) & ~top;
    }
    return static_cast<int>(h % 0xFE8Fu) + 0x170;
}
struct JiggleBone {
    const char* name;
    int tag;
    int grp;  // 0 breast, 1 butt
    int side; // 0 left, 1 right
    float x[3];
    float v[3];
};
JiggleBone g_jb[4] = {{"sec_l_full_breast", 0, 0, 0, {0, 0, 0}, {0, 0, 0}},
                      {"sec_r_full_breast", 0, 0, 1, {0, 0, 0}, {0, 0, 0}},
                      {"bm_l_butt", 0, 1, 0, {0, 0, 0}, {0, 0, 0}},
                      {"bm_r_butt", 0, 1, 1, {0, 0, 0}, {0, 0, 0}}};
bool g_jbInit = false, g_jbWarned = false, g_jbCleared = true;
Entity g_jbPed{};
Vector3 g_jbPrevV{};
float g_jbPhase = 0.0f;

void jiggleClear(Entity ped) {
    if (!exists(ped)) return;
    for (int i = 0; i < 4; ++i)
        if (g_jb[i].tag) pedBoneTransformClear(ped, g_jb[i].tag);
}
}  // namespace

void jiggleTick(Entity ped, bool on, int area, float strength, float dt) {
    if (!g_jbInit) {
        for (int i = 0; i < 4; ++i) g_jb[i].tag = boneTagOf(g_jb[i].name);
        g_jbInit = true;
    }
    if (!on) {
        if (!g_jbCleared) {
            jiggleClear(g_jbPed);
            g_jbCleared = true;
        }
        for (int i = 0; i < 4; ++i)
            for (int a = 0; a < 3; ++a) g_jb[i].x[a] = g_jb[i].v[a] = 0.0f;
        g_jbPhase = 0.0f;
        g_jbPrevV = Vector3{};
        return;
    }
    if (!exists(ped)) return;
    if (ped != g_jbPed) {
        if (!g_jbCleared) jiggleClear(g_jbPed);
        g_jbPed = ped;
        g_jbCleared = false;
        g_jbPhase = 0.0f;
        g_jbPrevV = Vector3{};
        for (int i = 0; i < 4; ++i)
            for (int a = 0; a < 3; ++a) g_jb[i].x[a] = g_jb[i].v[a] = 0.0f;
    }
    if (!callNative<bool>(N_IS_PED_ON_FOOT, ped)) {
        if (!g_jbCleared) {
            jiggleClear(ped);
            g_jbCleared = true;
        }
        g_jbPrevV = Vector3{};
        g_jbPhase = 0.0f;
        return;
    }
    g_jbCleared = false;
    const float dtc = clampF(dt, 0.001f, 0.05f);
    const Vector3 v = callNative<Vector3>(N_GET_ENTITY_SPEED_VECTOR, ped, false);
    const float horiz = std::sqrt(v.x * v.x + v.y * v.y);
    if (strength < 0.05f) strength = 0.05f;
    g_jbPhase += horiz * dtc * 3.0f;
    if (g_jbPhase > 6.2831853f) g_jbPhase -= 6.2831853f;
    const float moveAmt = horiz > 0.2f ? (horiz > 5.0f ? 1.0f : horiz / 5.0f) : 0.0f;
    const float amp = strength * moveAmt * 0.028f;
    const float ax = clampF((v.x - g_jbPrevV.x) / dtc, -30.0f, 30.0f);
    const float ay = clampF((v.y - g_jbPrevV.y) / dtc, -30.0f, 30.0f);
    const float az = clampF((v.z - g_jbPrevV.z) / dtc, -30.0f, 30.0f);
    g_jbPrevV = v;
    const float k = 260.0f, c = 11.0f;
    for (int i = 0; i < 4; ++i) {
        JiggleBone& b = g_jb[i];
        if (!b.tag) continue;
        const bool active = area == 0 || (area == 1 && b.grp == 0) || (area == 2 && b.grp == 1);
        if (!active) {
            pedBoneTransformClear(ped, b.tag);
            for (int a = 0; a < 3; ++a) b.x[a] = b.v[a] = 0.0f;
            continue;
        }
        const float sideSign = b.side ? -1.0f : 1.0f;
        const float ph = g_jbPhase + (b.side ? 0.35f : 0.0f);
        float target[3];
        target[0] = std::sin(ph) * amp * 0.45f * sideSign + clampF(ax * 0.0012f * strength, -0.015f, 0.015f);
        target[1] = std::cos(ph) * amp * 0.30f + clampF(ay * 0.0012f * strength, -0.015f, 0.015f);
        const float bounce = b.grp == 0 ? 1.0f : 0.75f;
        target[2] = std::sin(ph * 2.0f) * amp * bounce + clampF(az * 0.0018f * strength, -0.02f, 0.02f);
        for (int st = 0; st < 2; ++st) {
            const float h = dtc * 0.5f;
            for (int a = 0; a < 3; ++a) {
                b.v[a] += ((target[a] - b.x[a]) * k - b.v[a] * c) * h;
                b.x[a] += b.v[a] * h;
            }
        }
        const float len = std::sqrt(b.x[0] * b.x[0] + b.x[1] * b.x[1] + b.x[2] * b.x[2]);
        const float maxLen = 0.045f;
        if (len > maxLen) {
            const float sc = maxLen / len;
            b.x[0] *= sc, b.x[1] *= sc, b.x[2] *= sc;
        }
        if (!pedBoneTransformSet(ped, b.tag, b.x[0], b.x[1], b.x[2], 1.0f, 1.0f, 1.0f)) {
            if (!g_jbWarned) {
                g_jbWarned = true;
                logGame("jiggle: bone transform refused (pose hook unavailable)");
            }
        }
    }
}

int storyCharacter(Entity ped) {
    if (!exists(ped)) return -1;
    // The story characters' own models: player_story000_01 is Jason, player_story000_00 is Lucia.
    const uint64_t model = callNative<uint64_t>(0x6DEF2C9A2589560CULL, ped);  // GET_ENTITY_MODEL
    if (model == 0x6B13B6B43F959856ULL) return 1;                           // Lucia
    if (model == 0xFBF1DAE41545B75DULL) return 0;                           // Jason
    constexpr uint32_t kJasonHash = 0x072B3FF4u, kLuciaHash = 0xD058819Fu;
    const int ch = callNative<int32_t>(0xE14D40F7F7B2B95DULL, ped);  // PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH
    if (ch == static_cast<int>(kJasonHash)) return 0;
    if (ch == static_cast<int>(kLuciaHash)) return 1;
    for (int w = 0; w < 2; ++w) {
        const Entity pc = callNative<Entity>(0x9A7C26AEB0891C98ULL, w ? kLuciaHash : kJasonHash);  // _CREATE_PERSISTENT_CHARACTER
        if (!exists(pc)) continue;
        const Entity idx = callNative<Entity>(0x9351E011CE38F58EULL, pc);  // _GET_PERSCHAR_PED_INDEX
        if (idx == ped) return w;
    }
    return -1;
}

}  // namespace game
