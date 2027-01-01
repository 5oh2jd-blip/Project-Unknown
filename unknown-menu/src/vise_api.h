// Project Unknown - direct bindings to VISE 1.2.1 core C API table
// (vise_core_get_weapon_tuning_api_v1).
#pragma once
#include <cstdint>

namespace puapi {

bool tuningReady();
bool findTuningField(const char* name, uint32_t* fieldId, uint32_t* scalarType);
bool setTuningF32(uint64_t ownerId, uint32_t weaponHash, uint32_t fieldId, uint32_t scalarType, float value);
uint32_t clearTuningOwner(uint64_t ownerId);

}  // namespace puapi
