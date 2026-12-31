// Project Unknown - weapon customization (parts, attachments, colours & variants).
#pragma once
#include <cstdint>
#include <string>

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

}  // namespace wmods
