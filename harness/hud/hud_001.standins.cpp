// Stand-in callees for src/hud/hud_001.cpp (shared definitions in hud_standins.h).
#define HUD_STRICMP_NOGL    // esc539: _stricmp in hud_001.stricmp.nogl.cpp (opaque, writes memory as the CRT's may)
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY
#include "hud_text_standins.h"
#include "hud/crashbreakerwidget.h"

// esc583: g_hudTextures' address escapes in the game: Init 0x4F020 stores m_progress/m_localPlayer through
// `this` before loading it (a store through a pointer may alias an address-taken global); unescaped, ours
// hoisted the load above both stores (22 -> 8). Here, not in the driver, while hud_001.drv.cpp has local edits.
void *volatile g_escHudTextures = &g_hudTextures;

// ---- 0x17E030 CrashBreakersLeft (state pushed, slot=ESI, ret 4): the slot is used twice after an
//      opaque call so that it lives in ESI.
static void (*volatile g_leftClobber)();
static volatile int g_leftSink;
int __stdcall CrashBreakersLeft(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    g_leftClobber();
    g_leftSink = slot;
    g_leftSink += slot;
    return g_leftSink;
}
