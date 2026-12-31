// Project Unknown - body shape sliders (names and the game's more/less control ids).
// Control names and ids from Kerosene (ACDevkit, MIT License) src/body_parts.h. Do not edit by hand.
#pragma once
#include <cstdint>

struct BodySliderDef { const char* label; uint32_t more; uint32_t less; };

static const BodySliderDef kBodySliders[] = {
    {"Chest Fat", 0xFBC18785u, 0x47164EB7u},
    {"Chest Muscle", 0xF8CA1901u, 0},
    {"Breast Size", 0x377B0101u, 0x48F90678u},
    {"Breast Height", 0xF9BC636Eu, 0x12B6DD5Fu},
    {"Breast Spacing", 0xB3E7142Fu, 0x36C800C8u},
    {"Breast Roundness", 0x8A7D0C78u, 0xB2EFCB7Fu},
    {"Cleavage", 0xF9DC7B4Cu, 0xC7717EDFu},
    {"Chest Height", 0xA064C82Bu, 0x9B89A2B0u},
    {"Belly Fat", 0xEFC858C0u, 0x74A5940Eu},
    {"Belly Muscle", 0x860A629Au, 0},
    {"Belly Roundness", 0xA1AEDE2Au, 0},
    {"Love Handles", 0xB0C81E7Fu, 0x9FFEC641u},
    {"Love Handles Muscle", 0x3F088CD7u, 0},
    {"Hip Fat", 0x0978BF99u, 0x596B89F1u},
    {"Hip Muscle", 0xFC1AAED3u, 0},
    {"Hip Width", 0x6C83D62Bu, 0},
    {"Hip Height", 0xA64A2B22u, 0xEE16A69Cu},
    {"Butt Fat", 0xB65F7951u, 0x1D70BFC2u},
    {"Butt Muscle", 0x2267FEEBu, 0},
    {"Butt Size", 0x5A502AE2u, 0},
    {"Thigh Fat", 0x525A6395u, 0x7636CA63u},
    {"Thigh Muscle", 0x9E37DC2Eu, 0},
    {"Calf Fat", 0x4C92B04Au, 0xB3925C52u},
    {"Calf Muscle", 0x798AA11Fu, 0},
    {"Shoulder Fat", 0x6D8264CAu, 0xFB039566u},
    {"Shoulder Muscle", 0xAB82DA7Bu, 0},
    {"Upper Arm Fat", 0xC8A41369u, 0x5A7029E5u},
    {"Upper Arm Muscle", 0x37657A6Bu, 0},
    {"Biceps", 0xC0FD5915u, 0},
    {"Triceps", 0xA981E727u, 0},
    {"Forearm Fat", 0x7E5F130Bu, 0x49C5AC98u},
    {"Forearm Muscle", 0x33C4E1EAu, 0},
    {"Back Fat", 0x722B3991u, 0xE79422CFu},
    {"Back Muscle", 0x083E8443u, 0},
    {"Neck Fat", 0x334633C1u, 0xEFC4DBFFu},
    {"Neck Muscle", 0x97D111CFu, 0},
};
static constexpr int kBodySliderCount = 36;
