// Project Unknown - paint finishes for the mod shop Paint Type slot.
// Finishes and their three layer parts from Save Garage (NotHGM, GPL-3.0) engine/garagepaint.py. Do not edit by hand.
#pragma once
#include <cstdint>

struct SgFinishDef { uint32_t item; const char* name; uint32_t parts[3]; };

static const SgFinishDef kSgFinishes[] = {
    {0x6BF3FF46u, "Flip", {0xC66B774Du, 0x9B841B5Bu, 0x807D555Du}},
    {0x10222876u, "Fine Flake Glitter Flip", {0xC5B6704Au, 0x9CB3DDF1u, 0x68F821B8u}},
    {0x7A1AE020u, "Medium Flake Glitter Flip", {0xA108A523u, 0xE9DBC3F6u, 0xA899989Au}},
    {0xFEE854B0u, "Large Flake Glitter Flip", {0xCC01BC50u, 0x833E9362u, 0x15931DDEu}},
    {0x42D5B274u, "Pearlescent", {0x84E6741Cu, 0x7EA0619Cu, 0x9CCC8E07u}},
    {0xFB08C65Au, "Colour Shift 0.50", {0x50A40B98u, 0xB87B5551u, 0xAC852D78u}},
    {0xEFDDAFFCu, "Colour Shift 0.75", {0x617AAD45u, 0x6335AAC7u, 0xB957471Cu}},
    {0xD97F8340u, "Colour Shift 1.00", {0xAB4440D7u, 0xE25BA909u, 0xC78CE387u}},
    {0x105470E9u, "Colour Shift 1.25", {0x982B1AA5u, 0x382F54AFu, 0x8DFCF05Cu}},
    {0x0201D444u, "Colour Shift 1.50", {0xA9EDBE2Au, 0x45E7F020u, 0x65C39FEAu}},
    {0x366F3D22u, "Colour Shift 1.75", {0xB303D07Eu, 0x17B213B5u, 0x2A78A955u}},
    {0x5AF00623u, "Colour Shift 2.25", {0x8F3A08EBu, 0xF123C699u, 0x46E76232u}},
    {0x44C6D9D1u, "Colour Shift 2.50", {0xA0EEAC54u, 0xFEE26216u, 0x16B881D5u}},
    {0x685A2213u, "Colour Shift 2.75", {0xB8CD5889u, 0x8B35FBDFu, 0x2EA42E60u}},
    {0xF78CA205u, "Gloss", {0xFB76CEB1u, 0x6FDFBF3Fu, 0xF33FD98Eu}},
    {0x9429D3BDu, "Smooth Gloss", {0x4222A189u, 0x6706BD26u, 0x7A8F0A6Eu}},
    {0xD21501E3u, "Premium Metallic", {0x602B7B9Fu, 0x48BFC8DFu, 0x3B5236A3u}},
    {0xD5CA7221u, "Solid Metallic", {0x11682522u, 0x642A68CAu, 0xDE2F9A81u}},
    {0xF98F5243u, "Satin Metallic", {0xB9FDD85Au, 0x9EDC4DB3u, 0x14BE0963u}},
    {0x36B36C2Fu, "Matte Metallic", {0x3EC79964u, 0x3AFA0810u, 0x19A3FA89u}},
    {0xF7BA48EDu, "Solid Matte", {0x630AF3E6u, 0xF36E3644u, 0xFE2C6D59u}},
    {0x4ABE544Fu, "Solid Satin", {0xE3F888F4u, 0xCDC6CD1Eu, 0x2CC959A4u}},
    {0x5F5955B0u, "Fine Flake Glitter", {0x3A881D1Fu, 0x62F54CA1u, 0xF7EAD461u}},
    {0xE2E3C639u, "Medium Flake Glitter", {0xDF06FF69u, 0x646CE67Cu, 0x3FBB84ECu}},
    {0xF8C33F7Du, "Large Flake Glitter", {0x5AA0677Cu, 0x80F7B8A4u, 0x5AF820C9u}},
    {0xA6EFCF0Au, "Chrome", {0xD7D4FABAu, 0xE82E4E98u, 0x147395C8u}},
    {0x433647EDu, "Brushed Metal", {0xCF8F7112u, 0x8780F007u, 0x442E22C6u}},
};
static constexpr int kSgFinishCount = 27;
