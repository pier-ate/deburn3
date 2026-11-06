// Stand-in callees for src/hud/hud_001.cpp (shared definitions in hud_standins.h).
#define HUD_STRICMP_NOGL    // esc539: _stricmp in hud_001.stricmp.nogl.cpp (opaque, writes memory as the CRT's may)
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY
#include "hud_text_standins.h"
#include "hud/crashbreakerwidget.h"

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
