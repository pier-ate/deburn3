// Stand-in callees for src/hud/crashstyle.cpp (shared definitions in hud_standins.h).
#define HUD_STRICMP_NOGL    // esc539: _stricmp in crashstyle.stricmp.nogl.cpp (opaque, writes memory as the CRT's may)
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY
#include "hud_text_standins.h"
#include "hud/crashbreakerwidget.h"

// esc583: g_hudTextures' address escapes in the game: Init 0x4F020 stores m_progress/m_localPlayer through
// `this` before loading it (a store through a pointer may alias an address-taken global); unescaped, ours
// hoisted the load above both stores (22 -> 8). Here, not in the driver, while crashstyle.drv.cpp has local edits.
void *volatile g_escHudTextures = &g_hudTextures;
// esc689: g_textBank escapes too (as in the whole-program link, where SetLabel 0x4F520 matched): unescaped, the
// copy of the Lerp result into colour2 was scheduled around the pushes in another order (11 -> MATCH).
// esc690: one build each: g_textBank alone is the lever (MATCH); g_hudManager alone leaves 11, so it is no
// longer listed.
void *volatile g_escHud689[] = { &g_textBank };

// ---- 0x17E030 CrashBreakerVehiclesRemaining (state pushed, slot=ESI, ret 4): the slot is used twice after an
//      opaque call so that it lives in ESI.
static void (*volatile g_leftClobber)();
static volatile int g_leftSink;
int __stdcall CrashBreakerVehiclesRemaining(int slot, CBreakerState *state)
{
    CONV_STACK(state);
    g_leftClobber();
    g_leftSink = slot;
    g_leftSink += slot;
    return g_leftSink;
}
