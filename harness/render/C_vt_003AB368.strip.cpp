// Stand-ins for BoostFlameSide2 (0x49FD0): the tuning floats, the texture table, the 2D library batch flush
// (inlined in the game) and the textured strip draw.
#include <xtl.h>
#include "render/boostwidget.h"
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/align.h"
#include "common/pin.h"

extern float g_bf4CC;  extern float g_bf4C0;  extern float g_bf488;  extern float g_bf478;  extern float g_bf468;  extern float g_bf43C;  extern float g_bf40C;  extern float g_bf3E0;  extern float g_bf3DC;
C2DTexture *g_boostFlameTexTable[41];
unsigned char g_d3dDirtyFlags;
unsigned g_d3dVSConstShadow[8];
extern unsigned g_2dVSConst[];
int g_2dPrimTable[8][3];
extern int g_2dPrim;
struct C2DVertex { CVec2 pos, uv; unsigned colour, pad14; };
C2DVertex g_2dVerts[256];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_bf3DC, g_bf468, g_bf40C, g_bf488, g_bf4CC, g_bf4C0, g_bf43C, g_bf3E0, g_bf478, g_2dPrim
void *volatile g_stripEsc[] = { g_boostFlameTexTable, &g_d3dDirtyFlags, g_d3dVSConstShadow, g_2dVSConst, g_2dPrimTable,
                                g_2dVerts };
static void (*volatile g_stripFp)();
static volatile int g_stripSink;

// 0x34F9A0 (reg=ECX, data=EDX, count on the stack, ret 4)
extern "C" void D3DFASTCALL D3DDevice_SetVertexShaderConstantNotInlineFast(INT reg, CONST void *data, DWORD count)
{
    g_stripSink = reg + (int)data + count;
    g_stripFp();
}
PIN_FUNC(D3DDevice_SetVertexShaderConstantNotInlineFast);
// (b4x) d3d8ltcg's body, which LTCG expands at the calls (as in harness/cg1/render2d/render2d_006.drv.cpp)
extern "C" extern __forceinline void D3DFASTCALL D3DDevice_SetVertexShaderConstantNotInline(INT reg, CONST void *data, DWORD count)
{
    if (!(g_d3dDirtyFlags & 0x10))
        memcpy(g_d3dVSConstShadow + (reg - 0xBE) * 4, data, count * 4);
    D3DDevice_SetVertexShaderConstantNotInlineFast(reg, data, count);
}
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_stripSink = mode + b + a + size;
    g_stripFp();
}
PIN_FUNC(RwXbDrawWithState);
// 0x1C7710: pts=EAX, colour=ECX, origin/count/uvs on the stack (caller-pop)
// esc100: the game's order (pts stored first = EAX, colour pinned to ECX by a shift count).
int g_stripColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
