// Project Unknown - direct VISE 1.2.1 core API helpers.
// The ViceHook bridge does not carry weapon stat writes or timecycle modifiers
// on this game build, so No Recoil and the screen effects use VISE's own
// exported C API tables when they are present.
#pragma once
#include <cstdint>

namespace puapi {

bool tuningReady();
bool findTuningField(const char* name, uint32_t* fieldId, uint32_t* scalarType);
bool setTuningF32(uint64_t ownerId, uint32_t weaponHash, uint32_t fieldId, uint32_t scalarType, float value);
uint32_t clearTuningOwner(uint64_t ownerId);

bool timecycleReady();
bool hasTimecycleModifier(const char* name);
bool pushTimecycleModifier(uint64_t ownerId, const char* modifierName, const char* layerId, float strength,
                           float fadeSeconds);
uint32_t clearTimecycleOwner(uint64_t ownerId);

}  // namespace puapi
