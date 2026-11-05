// Stand-in callees for src/hud/hud_003.cpp (shared definitions in hud_standins.h).
#define HUD_STANDINS_OWN_SET2DMODE
#include "hud_standins.h"

// esc451: 0x1C82E0 Set2DMode with the game's mode=ESI (mode live across an opaque call, as strikeout.drv.cpp).
static void (*volatile g_modeClob)();
static volatile int g_modeSink;
void Set2DMode(int mode)
{
    g_modeSink = mode;
    g_modeClob();
    g_modeSink += mode;
}
// 0x1C69C0 Flush2D calls D3D/RW: an opaque call, so EAX/ECX/EDX do not survive it (the shared leaf kept the
// Set2DTexture pointer in EAX across it; the game keeps it in ESI).
void Flush2D()
{
    g_modeClob();
    g_2dBatchCount = 0;
}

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
