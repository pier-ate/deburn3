// Stand-in callees for src/hud/hud_003.cpp (shared definitions in hud_standins.h).
#include "hud_standins.h"
// esc451's Set2DMode (mode=ESI) / Flush2D (opaque call) are the shared ones in hud_standins.h since esc455.

// esc100: 0x1C7710 Draw2DTexturedStrip (was HudDrawPoly) in the game's order: corners stored first = EAX,
// colour pinned to ECX by a shift count, origin/count/uvs on the stack.
static void (*volatile g_stripClob)();
static volatile int g_stripSink;
int g_stripColourShift;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                         const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    g_stripSink = (int)corners;
    g_stripColourShift <<= (int)colour;
    g_stripClob();
    g_stripSink = (int)origin + count + (int)uvs;
}
