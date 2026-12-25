// The game's cheats as switches.
//
// The game spells each button code as a word, a letter for each press (0x8DE90), and a word turns bits over at 0x36CB38:
//
//   0x01 TRACKS      every track, and the track editor's Station Z
//   0x02 RIDERS      every rider
//   0x04 BIKES       every bike
//   0x08 GAMES       every mini-game
//   0x10 UPSIZE      every bike class in any event
//   0x1F TESTING     all of the above, and with exactly these every piece of the track editor
//   0x20 AABBCGDEDE  Backyard Bash, a track that was unlocked by logging in to Xbox Live
//   0x40 BBAAGCEDED  Mall Jump, the other one
//
// The game only looks at the bits as it builds its lists: nothing goes in the save, and a cheat turned off leaves the
// unlocks as they were earned.
#include "cheats.h"

#include <cstdint>

#include "app/app.h"
#include "kernel/memory.h"
#include "xdk/hle.h"

using namespace kernel;

bool g_mx_cheats[kMxCheatFlags];

namespace {

constexpr uint32_t kBits = 0x36CB38;
constexpr uint32_t kEverything = 0x1F;  // what the game's own code for everything turns on
constexpr uint32_t kAll = (1u << kMxCheatFlags) - 1;

struct Row {
    const char* name;
    uint32_t bits;  // on when the game has these on
    uint32_t sets;  // turned on and off
};
constexpr Row kRows[kMxCheatCount] = {
    {"Unlock Everything", kEverything, kAll},
    {"All Tracks", 0x01, 0x01},
    {"All Riders", 0x02, 0x02},
    {"All Bikes", 0x04, 0x04},
    {"All Mini-Games", 0x08, 0x08},
    {"All Bike Classes", 0x10, 0x10},
    {"Mall Jump Track", 0x40, 0x40},
    {"Backyard Bash Track", 0x20, 0x20},
};

uint32_t Saved() {
    uint32_t bits = 0;
    for (size_t i = 0; i < kMxCheatFlags; i++) bits |= uint32_t(g_mx_cheats[i]) << i;
    return bits;
}

void Keep(uint32_t bits) {
    for (size_t i = 0; i < kMxCheatFlags; i++) g_mx_cheats[i] = bits >> i & 1;
    app::Save();
}

}  // namespace

const char* MxCheatName(size_t row) { return kRows[row].name; }
bool MxCheatOn(size_t row) { return (Saved() & kRows[row].bits) == kRows[row].bits; }

void MxSetCheat(size_t row, bool on) {
    uint32_t bits = on ? Saved() | kRows[row].sets : Saved() & ~kRows[row].sets;
    W32(kBits, bits);
    Keep(bits);
}

// 0x8DE90() looks for the button codes, each frame in the menus. They still work, and show on the page
extern "C" void __imp__sub_0008DE90(X86Context& __restrict ctx, uint8_t* base);

X86_FUNC(sub_0008DE90) {
    static bool started = false;
    if (!started) W32(kBits, Saved());  // the switches as they were left
    started = true;
    __imp__sub_0008DE90(ctx, base);
    uint32_t bits = R32(kBits) & kAll;
    if (bits != Saved()) Keep(bits);
}

// 0x13C5D compares the bits in eax with those of the code for everything: the Xbox Live tracks' bits aside
void MxEditorPieces(X86Context& ctx, uint8_t* base) {
    (void)base;
    ctx.eax &= kEverything;
}
