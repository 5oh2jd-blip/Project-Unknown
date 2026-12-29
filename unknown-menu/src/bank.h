// Project Unknown - BuckMe checking account: add money and take money out.
#pragma once
#include <cstdint>

namespace bank {
struct Result {
    bool ok = false;
    int64_t before = 0;
    int64_t after = 0;
    const char* msg = "";
};

// Pay money into BuckMe checking. Tries ViceHook's own deposit first, then the game's bank transaction.
Result deposit(int64_t amount);
// Take money out of BuckMe checking by changing the bank item amount. Keeps at least $1.
Result withdraw(int64_t amount);
}  // namespace bank
