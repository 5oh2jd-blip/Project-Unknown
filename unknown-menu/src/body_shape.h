// Project Unknown - body shape controls through the game's own body setter (GTA VI 1.0.2.1).
#pragma once
#include <cstdint>
#include "main.h"

namespace bodymod {
// Set one body control (a joaat hash of a control name) on this ped through the game's own
// setter. False when the game's code is not where 1.0.2.1 has it, the ped has no such control,
// or the call faulted.
bool setControl(Entity ped, uint32_t id, float value);
// How many body controls the ped has now (-1: unreadable).
int controlCount(Entity ped);
}  // namespace bodymod
