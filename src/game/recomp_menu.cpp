// The Recomp Options page in the game's own Options menu.
//
// The game's menus are text scripts in shell.bnd and code attaches the values to their rows. The Xbox version still has
// a Graphic Options page, hidden, with nothing working on it: its entry in Options is shown and renamed here as the game
// reads the scripts, and its page is replaced by one row for each setting. The files on the disc stay as they are.
//
// Quit Game at the end of the main menu asks on another page the Xbox version never opens, LOAD_SAVE_OPTIONS.
//
// The settings themselves are the runtime's (the rows of the F10 panel), so both menus change the same ones.
//
// Cheats, the last entry in Options, has a switch for each of the game's own button codes. It is on DEV_METRICS, a page
// only the hidden Dev Menu opens.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <chrono>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "app/app.h"
#include "app/panel.h"
#include "core/log.h"
#include "kernel/memory.h"
#include "xdk/hle.h"

#include "cheats.h"

using namespace kernel;

namespace dispatch {
uint32_t HostThunk(X86Func* fn);  // sdk/runtime/cpu/dispatch.cpp: a guest address for a host function
}

namespace {

struct Setting {
    const char* name;   // on the game's page
    const char* label;  // the F10 panel's row
};
constexpr Setting kSettings[] = {
    {"Display Mode", "DISPLAY MODE"},
    {"Resolution", "RESOLUTION"},
    {"Widescreen", "WIDESCREEN"},
    {"Render Resolution", "RENDER RESOLUTION"},
    {"Vertical Sync", "VERTICAL SYNC"},
    {"HDR Output", "HDR OUTPUT"},
    {"HDR Paper White", "HDR PAPER WHITE"},
    {"HDR Peak Brightness", "HDR PEAK BRIGHTNESS"},
    {"Anti-Aliasing", "MSAA"},
    {"Anisotropic Filtering", "ANISOTROPIC FILTERING"},
    {"Renderer", "RENDERER"},
    {"Skip Intro", "SKIP INTRO"},
};
constexpr size_t kCount = std::size(kSettings);
constexpr size_t kRows = kCount + kMxCheatCount;  // of both pages: the settings, then the cheats

// The scripts

// blanks of any length count as one, as the game's scanner has it; npos when the words are not there
size_t FindWords(const std::string& text, const std::vector<std::string>& words, size_t from, size_t* end) {
    for (size_t at = text.find(words[0], from); at != std::string::npos; at = text.find(words[0], at + 1)) {
        size_t p = at + words[0].size();
        bool all = true;
        for (size_t i = 1; i < words.size() && all; i++) {
            p = text.find_first_not_of(" \t\r\n", p);
            all = p != std::string::npos && text.compare(p, words[i].size(), words[i]) == 0;
            if (all) p += words[i].size();
        }
        if (!all) continue;
        if (end) *end = p;
        return at;
    }
    return std::string::npos;
}

bool IsMenu(const std::string& text, const char* id) {
    return FindWords(text, {"MENU_ID", "=", std::string(id) + ";"}, 0, nullptr) != std::string::npos;
}

// Options: the hidden Graphic Options entry becomes Recomp Options. The entries keep their number and order, which the
// game's code for this menu counts on
bool ShowEntry(std::string& text) {
    size_t name_end = 0, flags_end = 0;
    size_t name = FindWords(text, {"NAME", "=", "Graphic Options;"}, 0, &name_end);
    if (name == std::string::npos) return false;
    size_t flags = FindWords(text, {"FLAGS", "=", "HIDDEN", "NO_SELECT;"}, name_end, &flags_end);
    if (flags == std::string::npos || flags > text.find('}', name_end)) return false;
    text.erase(flags, flags_end - flags);
    text.replace(name, name_end - name, "NAME = Recomp Options;");
    return true;
}

// an entry after a menu's last, so the others keep the numbers the game's code has for them
bool AddEntry(std::string& text, const std::string& lines) {
    size_t end = text.rfind('}');
    if (end == std::string::npos) return false;
    text.insert(end, "    STRING_MENU_ITEM\r\n    {\r\n" + lines + "    }\r\n");
    return true;
}

bool AddCheats(std::string& text) {
    return AddEntry(text, "        NAME = Cheats;\r\n        NEXT_MENU = CHOOSE DEV_METRICS;\r\n"
                          "        NEXT_MENU = CANCEL MAIN;\r\n");
}

// the main menu: Quit Game
bool AddQuit(std::string& text) {
    // a row is placed by the height of the one before, here the hidden Dev Menu, which has the small default
    size_t dev = 0;
    if (FindWords(text, {"NAME", "=", "Dev Menu;"}, 0, &dev) != std::string::npos) text.insert(dev, " HEIGHT = .07;");
    return AddEntry(text, "        NAME = Quit Game;\r\n        HEIGHT = .07;\r\n"
                          "        NEXT_MENU = CHOOSE LOAD_SAVE_OPTIONS;\r\n");
}

constexpr uint32_t kQuitYes = 3;  // the entry on this page
#ifdef _WIN32
#define QUIT_QUESTION "Quit to Windows?"
#else
#define QUIT_QUESTION "Quit to Desktop?"
#endif
const char* const kQuitPage =
    "INCLUDE = menu_ids.wg;\r\nINCLUDE = menu_flags.wg;\r\n\r\nMENU_HEAD\r\n{\r\n"
    "    MENU_ID = LOAD_SAVE_OPTIONS;\r\n    DELAY = ENTER 0.1;\r\n"
    "    STRING_MENU_ITEM\r\n    {\r\n        NAME = Quit Game;\r\n        POS = 0 0 0;\r\n"
    "        FLAGS = NO_SELECT MENU_TITLE;\r\n    }\r\n"
    "    STRING_MENU_ITEM\r\n    {\r\n        NAME = " QUIT_QUESTION ";\r\n        POS = 0.5 0.35 0;\r\n"
    "        HEIGHT = .1;\r\n        FLAGS = NO_SELECT;\r\n    }\r\n"
    "    STRING_MENU_ITEM\r\n    {\r\n        NAME = No;\r\n        HEIGHT = .07;\r\n"
    "        NEXT_MENU = CHOOSE MAIN;\r\n        NEXT_MENU = CANCEL MAIN;\r\n    }\r\n"
    "    STRING_MENU_ITEM\r\n    {\r\n        NAME = Yes;\r\n        HEIGHT = .07;\r\n"
    "        NEXT_MENU = CHOOSE MAIN;\r\n        NEXT_MENU = CANCEL MAIN;\r\n    }\r\n}\r\n";

std::string Page(const char* id, const char* title, const std::vector<const char*>& rows) {
    std::string s =
        "INCLUDE = menu_ids.wg;\r\nINCLUDE = menu_flags.wg;\r\n\r\nMENU_HEAD\r\n{\r\n"
        "    MENU_ID = " + std::string(id) + ";\r\n    DELAY = ENTER 0.1;\r\n"
        "    STRING_MENU_ITEM\r\n    {\r\n        NAME = " + title + ";\r\n        POS = 0.5 0.18 0;\r\n"
        "        FLAGS = NO_SELECT MENU_TITLE;\r\n    }\r\n";
    for (const char* row : rows) {
        s += "    STRING_MENU_ITEM\r\n    {\r\n        NAME = " + std::string(row) +
             ";\r\n        FLAGS = CHOOSE REVERSE_NULL FWD_REV_CONT;\r\n        NEXT_MENU = CANCEL OPTIONS;\r\n"
             "        MENU_LABEL = CHOOSE SELECT;\r\n    }\r\n";
    }
    s += "    STRING_MENU_ITEM\r\n    {\r\n        NAME = Done;\r\n        NEXT_MENU = CHOOSE OPTIONS;\r\n"
         "        NEXT_MENU = CANCEL OPTIONS;\r\n    }\r\n}\r\n";
    return s;
}

std::string SettingsPage() {
    std::vector<const char*> rows;
    for (const Setting& row : kSettings) rows.push_back(row.name);
    return Page("GRAPHIC_OPTIONS", "Recomp Options", rows);
}

std::string CheatsPage() {
    std::vector<const char*> rows;
    for (size_t i = 0; i < kMxCheatCount; i++) rows.push_back(MxCheatName(i));
    return Page("DEV_METRICS", "Cheats", rows);
}

// The rows' values

// What the game's option widget reads: a number it counts up and down between 0 and 2, and a function that gives the
// text for it. The number rests at 1, so the function sees each press as a step and puts it back
constexpr uint32_t kRest = 1;
constexpr uint32_t kTextSize = 64;
struct Guest {
    uint32_t values = 0;  // one number a row
    uint32_t texts = 0;   // one buffer a row
    uint32_t offset = 0;  // the value's place beside its row, 4 floats
};
Guest g_guest;

using Clock = std::chrono::steady_clock;
Clock::time_point g_read{};

// a slider drawn in the game's own letters: a knob on a track, always as wide, so the number after it stays put
std::string Bar(float fill) {
    constexpr int kPlaces = 13;
    std::string bar(kPlaces, '-');
    bar[size_t(fill * (kPlaces - 1) + 0.5f)] = 'O';
    return bar;
}

void SetText(size_t row, std::string value) {
    value.resize(std::min<size_t>(value.size(), kTextSize - 1));
    std::memcpy(HostPtr(g_guest.texts + uint32_t(row) * kTextSize), value.c_str(), value.size() + 1);
}

void ReadValues() {
    g_read = Clock::now();
    std::vector<app::panel::MenuRow> rows = app::panel::SettingsRows();
    for (size_t i = 0; i < kCount; i++) {
        std::string value;
        for (const auto& row : rows)
            if (row.label == kSettings[i].label) value = row.fill < 0 ? row.value : Bar(row.fill) + " " + row.value;
        SetText(i, value);
    }
}

// char* text(int number), called by the game as it draws the row
template <size_t Row>
void RowText(X86Context& __restrict ctx, uint8_t* base) {
    (void)base;
    uint32_t number = g_guest.values + uint32_t(Row) * 4;
    int step = int(R32(number)) - int(kRest);
    if constexpr (Row >= kCount) {
        constexpr size_t kCheat = Row - kCount;
        if (step) {
            W32(number, kRest);
            MxSetCheat(kCheat, !MxCheatOn(kCheat));
            LOGI("cheats: %s = %s", MxCheatName(kCheat), MxCheatOn(kCheat) ? "on" : "off");
        }
        SetText(Row, MxCheatOn(kCheat) ? "On" : "Off");
    } else if (step) {
        W32(number, kRest);
        app::panel::StepSettingsRow(kSettings[Row].label, step > 0 ? 1 : -1);
        ReadValues();
        LOGI("recomp options: %s = %s", kSettings[Row].label,
             ReadCString(g_guest.texts + uint32_t(Row) * kTextSize).c_str());
    } else if (Clock::now() - g_read > std::chrono::milliseconds(500)) {
        ReadValues();  // changed on the F10 panel, or by the window
    }
    ctx.eax = g_guest.texts + uint32_t(Row) * kTextSize;
    ctx.esp += 4;
}

template <size_t... Row>
uint32_t TextFunction(size_t row, std::index_sequence<Row...>) {
    static X86Func* const kFunctions[] = {&RowText<Row>...};
    return dispatch::HostThunk(kFunctions[row]);
}

// int event(item, int event, int before): what a press on Yes does; -1 keeps it from the game
void QuitPressed(X86Context& __restrict ctx, uint8_t* base) {
    (void)base;
    constexpr uint32_t kChoose = 12;
    uint32_t event = Args{ctx}[1];
    if (event == kChoose) {
        LOGI("quit game: closing");
        // as the window's own close button
#ifdef _WIN32
        PostMessageW(static_cast<HWND>(app::Window()), WM_CLOSE, 0, 0);
#else
        app::RequestClose();
#endif
        event = uint32_t(-1);
    }
    ctx.eax = event;
    ctx.esp += 4;
}

void MakeGuest() {
    if (g_guest.values) return;
    g_guest.values = mem::AllocSystem(uint32_t(kRows) * 4);
    g_guest.texts = mem::AllocSystem(uint32_t(kRows) * kTextSize);
    g_guest.offset = mem::AllocSystem(16);
    const float offset[4] = {0.05f, 0, 0, 0};
    std::memcpy(HostPtr(g_guest.offset), offset, sizeof offset);
}

uint32_t CallMethod(X86Context& ctx, uint32_t fn, uint32_t self, std::initializer_list<uint32_t> args) {
    uint32_t ecx = ctx.ecx;
    ctx.ecx = self;
    uint32_t result = CallGuest(ctx, fn, args);
    ctx.ecx = ecx;
    return result;
}

// a page with rows first to first + count is entered. The first time it gives every row its option widget, as the game's
// own did for Split Screen Orientation and Aspect Ratio
void EnterRows(X86Context& ctx, uint32_t menu, size_t first, size_t count) {
    MakeGuest();
    for (size_t i = first; i < first + count; i++) W32(g_guest.values + uint32_t(i) * 4, kRest);
    uint8_t* ready = static_cast<uint8_t*>(HostPtr(menu + 0x5D5));
    if (*ready) return;
    *ready = 1;
    uint32_t items = R32(menu + 0xC);
    for (size_t i = 0; i < count; i++) {
        uint32_t item = R32(items + uint32_t(i + 1) * 4);  // past the title
        uint32_t widget = CallGuest(ctx, 0x1D440, {0x178});
        CallMethod(ctx, 0xAB670, widget,
                   {TextFunction(first + i, std::make_index_sequence<kRows>()),
                    g_guest.values + uint32_t(first + i) * 4, kRest * 2 + 1, g_guest.offset, 0});
        std::memcpy(HostPtr(widget + 0x1C), HostPtr(item + 0x44), 0x150);  // the row's font and colours
        CallMethod(ctx, 0x1677B0, item, {widget});
        W32(widget + 0x14C, R32(widget + 0x14C) & ~0x8000u);
    }
}

}  // namespace

extern "C" void __imp__sub_0002EA60(X86Context& __restrict ctx, uint8_t* base);

// 0x2EA60(text, size) starts the scanner on a script just read, two zeros at its end
X86_FUNC(sub_0002EA60) {
    Args a{ctx};
    uint32_t text = a[0], size = a[1];
    if (text && size > 2) {
        std::string script(static_cast<const char*>(HostPtr(text)), size - 2);
        bool changed = false;
        if (IsMenu(script, "OPTIONS")) {
            changed = ShowEntry(script);
            if (!changed) LOGW("recomp options: the Options menu is not the one expected");
            changed |= AddCheats(script);
        } else if (IsMenu(script, "GRAPHIC_OPTIONS")) {
            script = SettingsPage();
            changed = true;
        } else if (IsMenu(script, "DEV_METRICS")) {
            script = CheatsPage();
            changed = true;
        } else if (IsMenu(script, "LOAD_SAVE_OPTIONS")) {
            script = kQuitPage;
            changed = true;
        } else if (IsMenu(script, "MAIN")) {
            changed = AddQuit(script);
        }
        if (changed) {
            uint32_t need = uint32_t(script.size()) + 2;
            if (need > size) {
                // the game frees the text it is given after the scan, unless bit 4 is set: then it is the bundle's own
                bool owned = !(R32(R32(0x367F04)) & 0x10);
                if (owned) CallGuest(ctx, 0x1CB00, {text});
                static uint32_t shared = 0;
                if (!owned && !shared) shared = mem::AllocSystem(0x2000);
                text = owned ? CallGuest(ctx, 0x1D370, {0, need}) : shared;
                W32(ctx.esp + 4, text);
            }
            std::memcpy(HostPtr(text), script.data(), script.size());
            std::memset(static_cast<char*>(HostPtr(text)) + script.size(), 0, 2);
            W32(ctx.esp + 8, need);
        }
    }
    __imp__sub_0002EA60(ctx, base);
}

// 0xB0D90(menu) runs each time the Graphic Options page is entered
X86_FUNC(sub_000B0D90) {
    (void)base;
    MakeGuest();
    ReadValues();
    EnterRows(ctx, Args{ctx}[0], 0, kCount);
    ctx.esp += 4;
}

// 0xAD810(menu), the same for the page Cheats is on
X86_FUNC(sub_000AD810) {
    (void)base;
    EnterRows(ctx, Args{ctx}[0], kCount, kMxCheatCount);
    ctx.esp += 4;
}

// the game centres each row of the main menu by these bits
static void Centre(uint32_t item) { W32(item + 0x174, (R32(item + 0x174) & ~0xC000u) | 0x4000); }

// void enter(menu) of the page behind Quit Game. A page has its rows only from the first time it is entered
static void EnterQuitPage(X86Context& __restrict ctx, uint8_t* base) {
    (void)base;
    uint32_t items = R32(Args{ctx}[0] + 0xC);
    for (uint32_t i = 1; i <= kQuitYes; i++) Centre(R32(items + i * 4));
    W32(R32(items + kQuitYes * 4) + 0x34, dispatch::HostThunk(QuitPressed));
    ctx.esp += 4;
}

// 0xAE580(menu) runs each time the main menu is entered
extern "C" void __imp__sub_000AE580(X86Context& __restrict ctx, uint8_t* base);

X86_FUNC(sub_000AE580) {
    static uint32_t name = 0;
    if (!name) {
        name = mem::AllocSystem(32);
        std::strcpy(static_cast<char*>(HostPtr(name)), "LOAD_SAVE_OPTIONS");
    }
    Centre(R32(R32(Args{ctx}[0] + 0x10) - 4));  // Quit Game, the last
    uint32_t page = CallGuest(ctx, 0x166CD0, {name, 0x3C3530});
    if (page) W32(page + 0x498, dispatch::HostThunk(EnterQuitPage));
    else LOGW("quit game: its page is missing");
    __imp__sub_000AE580(ctx, base);
}
