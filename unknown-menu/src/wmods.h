// Project Unknown - weapon customization (parts, attachments, colours & variants).
#pragma once
#include <cstdint>
#include <string>
#include "main.h"

namespace wmods {

bool customizable(uint32_t weapon);
int slotCount(uint32_t weapon);
bool slotAt(uint32_t weapon, int index, uint32_t* slot, std::string* label);
int partCount(uint32_t weapon, int slotIndex);
bool partAt(uint32_t weapon, int slotIndex, int index, uint32_t* hash, std::string* label);

// Worker fiber. "" when done, else the reason it stopped.
std::string applySlot(uint32_t weapon, int slotIndex, uint32_t hash, std::string* how = nullptr);
std::string listParts(uint32_t weapon);  // one line for the status, details in the log
void redraw(uint32_t weapon);

// The weapon in the player's hands (0 when unarmed or none).
uint32_t heldWeapon(Entity ped);
// Fit the standard base part of a gun that has none (a fresh give), then draw it again.
void ensureBase(Entity ped, uint32_t weapon);

}  // namespace wmods
