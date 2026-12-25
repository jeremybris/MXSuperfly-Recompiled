#pragma once
#include <cstddef>

// the game's cheats as switches (cheats.cpp), for the Cheats page and the settings file

inline constexpr size_t kMxCheatFlags = 7;
extern bool g_mx_cheats[kMxCheatFlags];  // settings.toml: cheat_*, in the order of the game's bits

inline constexpr size_t kMxCheatCount = 8;  // rows on the page: everything, then one for each flag
const char* MxCheatName(size_t row);
bool MxCheatOn(size_t row);
void MxSetCheat(size_t row, bool on);
