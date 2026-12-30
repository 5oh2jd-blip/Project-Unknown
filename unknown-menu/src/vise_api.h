// Project Unknown - direct VISE 1.2.1 core API helpers.
// No Recoil uses VISE's exported weapon tuning C API table. The timecycle
// helpers stay available but the screen effects now use the game natives.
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

// ---- VISE GameUI phone app -------------------------------------------------
struct PhoneRect {
    float x = 0.775f;
    float y = 0.445f;
    float w = 0.175f;
    float h = 0.485f;
};

void setLogSink(void (*fn)(const char*));

// Registers the Project Unknown tile on the game phone home grid. Keeps the PU
// icon tinted with accentRgb. Returns true once the app has an id.
bool phoneAppEnsure(uint32_t accentRgb, uint32_t* outId);
void phoneAppSetAccent(uint32_t accentRgb);
// Returns the app id when the player launched our phone tile, else 0.
uint32_t phoneAppPollOpened();
bool phoneIsOpen();
bool phoneOverlaySet(bool active);
PhoneRect phoneScreenRect();
bool phoneSetScreenRect(float x, float y, float w, float h);

}  // namespace puapi
