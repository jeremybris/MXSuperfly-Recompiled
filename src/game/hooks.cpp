// Hooks for default.xbe. A strong definition replaces the recompiled function at that address; [[hook]] entries of
// config/game.toml call functions defined here from the middle of one.
#include <algorithm>
#include <chrono>
#include <cstring>

#include "app/app.h"
#include "core/log.h"
#include "gpu/state.h"
#include "xdk/d3d8.h"
#include "xdk/hle.h"

using namespace kernel;

// D3DDevice_GetVertexShaderConstant(register, data, count), which the runtime does not provide. The library's own reads
// the copy its setters keep in the device; the runtime's setters keep theirs elsewhere.
X86_FUNC(sub_001BE440) {
    (void)base;
    kernel::Args a{ctx};
    uint32_t reg = a[0] + 96, out = a[1], count = a[2];  // API registers start at -96: the library adds 0x600 bytes
    const auto& constants = d3d::State().vsc;
    for (uint32_t i = 0; i < count; i++)
        if (reg + i < constants.size()) std::memcpy(HostPtr(out + i * 16), constants[reg + i].data(), 16);
    kernel::Return(ctx, 0, 3);
}

// 0x9CD20(mode) sets the shape every camera draws for: 0 is 4:3, 1 is 16:9. The game keeps the mode in its options
// (Standard / Widescreen) but the Xbox version has no menu entry for it, so it always asks for 4:3. Here the Widescreen
// setting decides, and the frame is shown at the shape the game last drew for.
void MxSetWide(int wide);  // game_info.cpp
bool MxWantWide();

static int g_shape = -1;  // the mode last set, none until the game first asks

extern "C" void __imp__sub_0009CD20(X86Context& __restrict ctx, uint8_t* base);  // the original

X86_FUNC(sub_0009CD20) {
    g_shape = MxWantWide() ? 1 : 0;
    W32(ctx.esp + 4, uint32_t(g_shape));
    LOGI("game aspect %s", g_shape ? "16:9" : "4:3");
    __imp__sub_0009CD20(ctx, base);
    MxSetWide(g_shape);
}

// 0x130870 shows a finished frame: the time to follow a change of the setting or of the window's shape
extern "C" void __imp__sub_00130870(X86Context& __restrict ctx, uint8_t* base);

X86_FUNC(sub_00130870) {
    __imp__sub_00130870(ctx, base);
    if (g_shape >= 0 && g_shape != int(MxWantWide())) CallGuest(ctx, 0x9CD20, {0});
}

// 0x13935 tests bl, set when the game was started again by itself or another title: it then goes past the start-up
// movies (legal text, THQ, developer and RenderWare logos, intro) to the title screen. Nothing else reads it.
bool g_mx_skip_intro = true;  // settings.toml: skip_intro

void MxSkipIntro(X86Context& ctx, uint8_t* base) {
    (void)base;
    if (g_mx_skip_intro) ctx.ebx = (ctx.ebx & ~0xFFu) | 1;
}

// 0x233B0: a race clears the flag at 0x363E54, then spins until its vertical blank callback has counted two blanks: 30
// frames a second. A blank that falls just before the wait is lost and the frame lasts three, 50 ms, a visible hitch.
// Here a race frame starts on an exact 1/30 s clock; one that ran late is made up for by the next.
X86_FUNC(sub_000233B0) {
    using clock = std::chrono::steady_clock;
    constexpr auto kFrame = std::chrono::nanoseconds(1000000000 / 30);
    static clock::time_point next;
    (void)base;
    auto now = clock::now();
    next += kFrame;
    if (next < now - kFrame || next > now + kFrame) next = now;  // the first, or after a load or a pause
    app::SleepUntil(next);
    *static_cast<uint8_t*>(HostPtr(0x363E54)) = 1;
    W32(0x363E50, 0);
    ctx.eax = 0;
    kernel::Return(ctx, 0, 0);
}
