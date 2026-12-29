// Project Unknown - thin helper over the ViceHook native call API.
#pragma once
#include <cstdint>
#include "main.h"
#include "nativecaller.h"

// Calls a native by its 64-bit GTA VI id. R may be bool, int32_t, uint32_t,
// float, Entity (16 bytes) or Vector3 (16 bytes).
template <typename R, typename... A>
inline R callNative(uint64_t id, A... args) {
    return vh::invoke<R>(id, args...);
}
