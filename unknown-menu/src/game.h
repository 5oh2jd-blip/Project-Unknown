// Project Unknown - game functions for GTA VI 1.0.2.1.
#pragma once
#include <cstdint>
#include <string>
#include "main.h"

namespace game {

Entity playerPed();
bool exists(Entity e);
Entity playerVehicle();  // invalid Entity when the player is not in a vehicle
Vector3 coords(Entity e);
float heading(Entity e);

void setEntityInvincible(Entity e, bool on);
void setVehicleProtected(Entity veh, bool on);
void setNoRagdoll(Entity ped, bool on);
void restoreStamina(Entity ped);
void setEntityVisible(Entity ped, bool visible);
void giveArmour(Entity ped, int amount);
int health(Entity e);
int maxHealth(Entity e);
void setHealth(Entity e, int hp);
void setPoliceIgnore(Entity ped, bool on);
void setFreezePosition(Entity e, bool on);
void setCanBeKnockedOff(Entity ped, bool on);
void setWantedLevel(Entity ped, int level);
void setNeverWanted(Entity ped, bool on);
void holdNeverWanted(Entity ped);
void setInfiniteAmmo(Entity ped, bool on);
int refillAmmo(Entity ped);
bool healPlayer();
bool clearPedMarks();
bool clearWanted();

bool repairVehicle();
bool boostVehicle();
bool flipVehicle();
bool fixTyres();
bool stopVehicle();
bool vehicleJump(float height);
bool vehicleDamaged();
bool cleanVehicle();
bool isVehicleModelName(const char* model);
bool spawnVehicleModel(const char* model, bool spawnInside, Entity* outVeh);
bool unlockVehicleEntity(Entity veh);
bool removeTrackerFrom(Entity veh);
bool deleteEntitySafe(Entity e);
bool teleportToWaypoint();
bool nudgeUp(float meters);

void setWeather(const char* name);
void setClock(int hour, int minute);
void setClockPaused(bool paused);
void setTimeScale(float scale);
void lightningFlash();
void setEveryoneIgnore(Entity ped, bool on);
void blockReactions();

// Batch: movement and vehicle tuning.
Vector3 camRot();
void setEntityCollision(Entity e, bool on);
void moveEntityCoords(Entity e, Vector3 p);
void setEntityHeading(Entity e, float h);
void runSpeedTick(Entity ped, float mult, float dt);
void superJumpTick(Entity ped, float height, bool forward, bool explosive);
void resetSuperJump();
bool deleteVehicle();
bool leaveVehicle(Entity veh);
void applyPerformance(Entity veh, float powerInc, int topPct);
void brakeTick(Entity veh, int brakeMode);
void applyHandling(Entity veh, float grip, float brakeForceMult, float massKg, float speedCapMs, float steeringMult);
void setSiren(Entity veh, bool on);
bool teleportForward();
bool paintVehicle(int slot, uint32_t rgb);
bool paintVehicleIfChanged(int slot, uint32_t rgb, uint32_t* lastPart);
void setVehicleTyresCanBurst(Entity veh, bool can);
void setPedConfigFlag(Entity ped, int flag, bool on);
void setEntityProofs(Entity e, uint32_t mask);
bool vehicleEngineOn();
bool vehicleEngineOff();
bool openAllVehicleDoors();
bool closeAllVehicleDoors();
void setVehicleDoorsLocked(Entity veh, int mode);
void autoFlipTick(Entity veh, bool on);
void clearAmbientBlockingSpheres();
void disableFarArtificialLights(bool on);
void setBlackoutTimecycle(bool on);
bool inInterior(Entity ped);
void setPedMaxMoveBlendRatio(Entity ped, float ratio);
void clearPedMaxMoveBlendRatio(Entity ped);
void nitrousTick(Entity veh, bool on);
bool removeTracker();
bool addMoney(int64_t amount);
bool addMoneyTo(int which, int64_t amount);
float vehicleSpeed(Entity veh);
bool refuelVehicle();
bool setFuelMinimum(Entity veh, float fraction);
bool unlockVehicle();
bool autoDriveToWaypoint(float speedMps);
bool autoDriveCruise(float speedMps);
bool stopAutoDrive();
bool refillFocus();
bool setGravityLevel(int level);
void gravityTick(Entity ped, int level, float dt);
void setRandomPolice(bool on);
void applyDensity(float trafficMult, float pedMult);
bool teleportToPos(Vector3 p);

// Batch: player, vehicle and world extras.
void setExplosiveAmmo(bool on);
void setFireAmmo(bool on);
void setOutgoingDamage(Entity ped, float mult);
void hornBoostTick(Entity veh, bool on, float dt);
void highBeamTick(Entity veh, bool on);
void lightShowTick(Entity veh, bool on, float dt);
void setWindSpeed(float mps);
void setPuddleOverride(float level);
void setOceanBeaufort(int scale, bool immediate);
bool clearAreaNearPlayer(float radius);
bool clearPedsNearPlayer(float radius);

// Batch: powers, teleport and vehicle extras.
void explosivePunchTick(Entity ped, bool on, float dt);
void airGlideTick(Entity ped, bool on, float dt);
bool velocityDash(Entity ped);
void dashTick(Entity ped, float dt);
bool teleportToNearestRoad();
bool bringLastVehicle();
void vehicleInvisibleTick(Entity veh, bool on);

// Batch: weapon and combat.
void gunModesTick(Entity ped, bool explosion, bool lightning, bool teleport);
bool smashVehicleWindows();

// Batch: gravity, weather and traffic extras.
void zeroGravityTick(Entity ped, bool on, float dt);
void jiggleTick(Entity ped, bool on, int area, float strength, float dt);
bool spawnGravityWell();
void clearGravityWell();
void gravityWellTick(float dt);
bool moveRelative(float forward, float right, float up);
bool undoTeleport(float* distanceOut);
bool teleportToGround(float x, float y);
void setWeatherFrozen(bool on);
void clearWeatherOverride();
void setAllRandomPedsFlee(Entity ped);
bool revealMapStart();
bool revealMapTick(int budgetMs);
void revealMapStop();
bool fillPopulation();

// Batch: powers fix and movement extras.
bool launchUp(Entity ped, float speed);
void skyLeapTick(Entity ped, float dt);
bool teleportToAimPoint();
bool deleteAllTrains();

// Batch: vehicle workshop (part slots, names and fitting).
uint32_t vehiclePartSlot(uint32_t part);
uint32_t vehiclePartInSlot(Entity veh, uint32_t slot);
bool addPartToVehicle(Entity veh, uint32_t part);
bool removePartFromVehicle(Entity veh, uint32_t part);

// Batch: clothes through the game's own key builder, and weapon give.  
int bodyGender(Entity ped);
// Story character of this ped: 0 Jason, 1 Lucia, -1 another model or none. Uses the game's own
// persistent-character records (PERSCHAR), so a model you became from MODEL is not one of them.
int storyCharacter(Entity ped);
bool buildItemKey(uint32_t item, uint32_t gender, uint32_t pack, uint8_t key[12]);
bool pedWearsItem(Entity ped, uint32_t item);
bool wearItemByKey(Entity ped, const uint8_t key[12]);
// Puts this ped into its own model's look 0 (its default whole look). True when the game took
// it. Logs "look:".
bool wearOwnLook0(Entity ped, std::string* why = nullptr);
// Writes what this story character wears now as the outfits the game itself holds for them
// (the safe-house mirror's natives), so the next save holds the whole look.
bool keepLookInSave(Entity ped, uint32_t characterHash, std::string* why = nullptr);
bool pedHasWeapon(Entity ped, uint32_t hash);
bool giveWeaponItem(Entity ped, uint32_t hash);
void equipWeapon(Entity ped, uint32_t hash);

}  // namespace game

// Writes a line to the menu log (defined in main.cpp).
void logGame(const char* text);
