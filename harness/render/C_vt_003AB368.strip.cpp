// Stand-ins for BoostFlameSide2 (0x49FD0): the tuning floats, the texture table, the 2D library batch flush
// (inlined in the game) and the textured strip draw.
#include "render/boostwidget.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/align.h"
#include "common/pin.h"

float g_bf3DC = 1.0f, g_bf3E0 = 2.0f, g_bf40C = 3.0f, g_bf43C = 4.0f, g_bf468 = 5.0f, g_bf478 = 6.0f, g_bf488 = 7.0f,
      g_bf4C0 = 8.0f, g_bf4CC = 9.0f;
C2DTexture *g_boostFlameTexTable[41];
unsigned char g_d3dDirtyFlags;
unsigned g_d3dVSConstShadow[8];
unsigned g_2dVSConst[8];
int g_2dPrimTable[8][3];
int g_2dPrim;
struct C2DVertex { CVec2 pos, uv; unsigned colour, pad14; };
C2DVertex g_2dVerts[256];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf3DC, g_bf468, g_bf40C, g_bf488, g_bf4CC, g_bf4C0, g_bf43C, g_bf3E0, g_bf478, g_2dPrim
void *volatile g_stripEsc[] = { g_boostFlameTexTable, &g_d3dDirtyFlags, g_d3dVSConstShadow, g_2dVSConst, g_2dPrimTable,
                                g_2dVerts };
static void (*volatile g_stripFp)();
static volatile int g_stripSink;

// 0x34F9A0 (reg=ECX, data=EDX, count on the stack, ret 4)
void __fastcall D3D_SetVSConstNotInlineFast(int reg, const void *data, int count)
{
    g_stripSink = reg + (int)data + count;
    g_stripFp();
}
PIN_FUNC(D3D_SetVSConstNotInlineFast);
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_stripSink = mode + b + a + size;
    g_stripFp();
}
PIN_FUNC(RwXbDrawWithState);
// 0x1C7710: pts=EAX, colour=ECX, origin/count/uvs on the stack (caller-pop)
// esc100: the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
int g_stripColourShift;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_stripSink = (int)pts;
    g_stripColourShift <<= (int)colour;
    g_stripFp();
    g_stripSink += (int)origin + count + (int)uvs;
}
