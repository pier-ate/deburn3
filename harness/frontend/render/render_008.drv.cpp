// Harness driver for src/frontend/render/render_008.cpp.
#include "frontend/feicons.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "cg1/twod.h"

C2DTexture  *g_feIconTextures[200];
C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;

static void (*volatile g_clob)();
static volatile int g_sink[4];
static volatile int g_poly[5];
void Flush2D() { g_clob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink[0] = (int)palette + stage;
    g_clob();
    return;
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C7960 stand-in (DrawFeQuad 0xF96F0 is real source since esc60): pts=EAX, four stack arguments,
// caller-pop, an 8-aligned-frame callee.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs); CONV_STACK(colours);
    ALIGN_NEED();
    g_poly[0] = (int)pts;
    g_clob();
    g_poly[1] = (int)origin;
    g_poly[2] = count;
    g_poly[3] = (int)uvs;
    g_poly[4] = (int)colours;
}

C2DTexture *g_feTabTexLarge, *g_feTabTexSmall;
CVec4 g_fePanelColourWide, g_fePanelColourA;
CVec2 g_feTabOrigin, g_feTabCapTL, g_feTabCapBR, g_feTabMidB, g_feTabMidT, g_feTabEndB, g_feTabEndT;
CVec2 g_feTabCapTLL, g_feTabCapBRL, g_feTabMidBL, g_feTabMidTL, g_feTabEndBL, g_feTabEndTL;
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
