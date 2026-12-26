// Harness driver for src/frontend/render/render_008.cpp.
#include "core/inobject.h"
#include "frontend/feicons.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "cg1/twod.h"
#include "frontend/fefade.h"

C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;

static void (*volatile g_clob)();
static volatile int g_sink[4];
static volatile int g_poly[5];
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink[0] = (int)palette + stage;
    g_clob();
    return;
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C7960 stand-in (DrawFeQuad 0xF96F0 is real source since esc60): pts=EAX, four stack arguments,
// caller-pop, an 8-aligned-frame callee.
// esc676: Draw2DColouredVerts = the real render2d_006.cpp body (r2d6 case file).

#define g_feTabTexSmall IN_OBJECT(g_carSlots, 0x6ac, C2DTexture **)  // 0x004646C4
#define g_feTabTexLarge IN_OBJECT(g_carSlots, 0x5b4, C2DTexture **)  // 0x004645CC
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
extern CVec2 g_feTabCapBR, g_feTabMidB, g_feTabEndB;  extern CVec2 g_feTabOrigin;  extern CVec2 g_feTabMidT;  extern CVec2 g_feTabEndT;  extern CVec2 g_feTabCapTL;
extern CVec2 g_feTabCapTLL, g_feTabCapBRL, g_feTabMidBL, g_feTabEndBL;  extern CVec2 g_feTabMidTL;  extern CVec2 g_feTabEndTL;
void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0xF9850, a CFeSpriteDef draw callback (+0x3C)

typedef void (*PFN_Draw)(CFeQuad *, void *);
PFN_Draw volatile g_draw[2] = { &DrawFeQuadIcon90, &DrawFeQuadIcon92 };
PFN_FeSpriteDraw volatile g_sprDraw = &FeDrawListBar;

extern "C" __declspec(dllexport) void HarnessEntry(CFeQuad *q, void *c)
{
    g_draw[0](q, c);
    g_draw[1](q, c);
    g_sprDraw((CFeSpriteDef *)q, c);
}
