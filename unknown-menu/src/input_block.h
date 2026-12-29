// Project Unknown - keeps the game from reading keyboard and mouse while the menu is open.
// VISE's blockGameInput does not stop larp's own polling, so we hook the
// imports the game uses (larp_runtime.dll, SDL3.dll, larp.exe).
#pragma once

namespace inblock {
void init();
void tick(bool menuOpen);  // call every script frame; holds the block for 400 ms
int patchedCount();
}  // namespace inblock
