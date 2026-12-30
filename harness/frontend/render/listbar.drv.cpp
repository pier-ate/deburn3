// Harness driver for src/frontend/render/listbar.cpp.
#include "core/inobject.h"
#include "frontend/feicons.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "cg1/twod.h"
#include "frontend/fefade.h"
extern C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;

static void (*volatile g_clob)();
static volatile int g_sink[4];
static volatile int g_poly[5];
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink[0] = (int)palette + stage;
    g_clob();
    return;
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C7960 stand-in (DrawFeQuad 0xF96F0 is real source since esc60): pts=EAX, four stack arguments,
// caller-pop, an 8-aligned-frame callee.
// esc676: Draw2DColouredVerts = the real batch2d.cpp body (r2d6 case file).

#define g_feTabTexSmall IN_OBJECT(g_carSlots, 0x6ac, C2DTexture **)  // 0x004646C4
#define g_feTabTexLarge IN_OBJECT(g_carSlots, 0x5b4, C2DTexture **)  // 0x004645CC
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0xF9850, a CFeSpriteDef draw callback (+0x3C)

typedef void (*PFN_Draw)(CFeQuad *, void *);
PFN_Draw volatile g_draw[2] = { &DrawFeBackgroundQuad, &DrawFeGridQuad };
PFN_FeSpriteDraw volatile g_sprDraw = &FeDrawListBar;

extern "C" __declspec(dllexport) void HarnessEntry(CFeQuad *q, void *c)
{
    g_draw[0](q, c);
    g_draw[1](q, c);
    g_sprDraw((CFeSpriteDef *)q, c);
}
