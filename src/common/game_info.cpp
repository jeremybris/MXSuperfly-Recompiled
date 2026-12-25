#include <atomic>

#include "app/app.h"
#include "app/panel.h"
#include "../game/cheats.h"

extern bool g_mx_skip_intro;  // hooks.cpp
void MxPadInput(int port, input::Pad& pad);  // pad_input.cpp

// the shape the game's cameras draw for, set by the hook on 0x9CD20 (hooks.cpp); until then 4:3, the shape of the start-up movies
static std::atomic<int> g_wide{0};
void MxSetWide(int wide) { g_wide = wide; }
static float GameAspect() {
    return g_wide ? 16.0f / 9.0f : 4.0f / 3.0f;
}

// the Widescreen setting
enum : uint32_t { kWideAuto, kWideOn, kWideOff, kWideCount };
static uint32_t g_widescreen = kWideAuto;
bool MxWantWide() {
    if (g_widescreen == kWideAuto) return app::Widescreen();  // as the window or screen is
    return g_widescreen == kWideOn;
}

// the game's own rows on the F10 panel and on the game's Recomp Options page (recomp_menu.cpp)
static void DisplayRows() {
    static const char* const kNames[] = {"AUTO", "ON", "OFF"};
    int step = app::panel::OptionRow("WIDESCREEN", kNames[g_widescreen < kWideCount ? g_widescreen : 0]);
    if (!step) return;
    g_widescreen = (g_widescreen + kWideCount + uint32_t(step)) % kWideCount;
    app::Save();
}
static void GeneralRows() {
    if (!app::panel::OptionRow("SKIP INTRO", g_mx_skip_intro ? "ON" : "OFF")) return;
    g_mx_skip_intro = !g_mx_skip_intro;
    app::Save();
}
static void Init() {
    app::panel::AddRows({"RESOLUTION", DisplayRows, [] { g_widescreen = kWideAuto; }});
    app::panel::AddRows({"PAUSE ON FOCUS LOSS", GeneralRows, [] { g_mx_skip_intro = true; }});
}

// what the runtime asks of the game; strings must be set, hooks may stay null
const app::GameInfo app::kGame = {
    .title = L"MX Superfly",               // window and splash
    .short_title = L"MX Superfly",       // message boxes
    .name = L"MXSuperfly",                      // window classes, crash dumps, handover event
    .log = "mxsuperfly",                        // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or default.xbe with its folders beside it.",
    .images = {{"default.xbe", "MXSuperfly"}},  // each recompiled xbe and its exe, for title launches
    .options = {{"skip_intro", &g_mx_skip_intro, nullptr}, {"widescreen", nullptr, &g_widescreen},
                {"cheat_tracks", &g_mx_cheats[0], nullptr}, {"cheat_riders", &g_mx_cheats[1], nullptr},
                {"cheat_bikes", &g_mx_cheats[2], nullptr}, {"cheat_mini_games", &g_mx_cheats[3], nullptr},
                {"cheat_bike_classes", &g_mx_cheats[4], nullptr}, {"cheat_backyard_bash", &g_mx_cheats[5], nullptr},
                {"cheat_mall_jump", &g_mx_cheats[6], nullptr}},  // game settings kept in the settings file
    .load = nullptr,                      // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = Init,                         // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = app::panel::Message,       // window messages first; true takes one
    .ui = app::panel::Draw,               // ImGui drawing each frame, the settings panel on F10
    .pad = MxPadInput,                    // keyboard as port 0, scripted pad (pad_input.cpp)
    .rumble = nullptr,                    // changes a rumble before it is set
    .frame_aspect = GameAspect,           // 4:3 or 16:9, as the game draws
};
