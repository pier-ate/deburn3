// Harness driver for src/frontend/render/render_008.cpp.
#include "frontend/feicons.h"
#include "common/pin.h"
#include "core/conv.h"
#include "cg1/twod.h"

C2DTexture  *g_feIconTextures[200];
C2DTexture  *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture  *g_2dBoundTexture;

static void (*volatile g_clob)();
static volatile int g_sink[4];
void Flush2D() { g_clob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink[0] = (int)palette + stage;
    g_clob();
    return;
}
PIN_FUNC(D3DDevice_SetPalette);
// 0xF96F0 stand-in: quad=EAX, ctx=ECX, caller-pop.
void DrawFeQuad(CFeQuad *quad, void *ctx)
{
    g_sink[1] = (int)quad;
    g_sink[2] = (int)ctx;
    g_clob();
}

typedef void (*PFN_Draw)(CFeQuad *, void *);
PFN_Draw volatile g_draw[2] = { &DrawFeQuadIcon90, &DrawFeQuadIcon92 };

extern "C" __declspec(dllexport) void HarnessEntry(CFeQuad *q, void *c)
{
    g_draw[0](q, c);
    g_draw[1](q, c);
}
