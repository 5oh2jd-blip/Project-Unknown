// Project Unknown - direct HID reader for PlayStation controllers (DualSense / DualShock 4).
// VISE's getPadState does not see a PS5 pad on this setup, so we read the pad's
// HID reports ourselves and publish an XInput-style state.
#pragma once
#include "main.h"

namespace padhid {
void start();
bool read(VhPad* out);
}  // namespace padhid
