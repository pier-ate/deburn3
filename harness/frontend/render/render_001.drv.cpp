// Harness driver for src/frontend/render/render_001.cpp.
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"

CVec4 g_feWhite;
CVec2 g_feButtonSizes[16];
static volatile int g_sink;

CVec2 g_feGlyphSizeA[16], g_feGlyphPosA[16], g_feGlyphSizeB[16], g_feGlyphPosB[16];
CFeUvRect g_feGlyphUvA[16], g_feGlyphUvB[16];
CVec4 g_feFadeColour2;
C2DTexture *g_feButtonTexture;
C2DTexture *g_2dTexture;
unsigned int g_2dBatchCount;
C2DTexture *g_2dBoundTexture;
static void (*volatile g_clob)();
void Flush2D() { g_clob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sink = (int)palette + stage;
    g_clob();
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C7430: corners=EAX, colour=ECX, origin/count/uvs on the stack; `and esp,-8` frame.
void Draw2DRects(const CVec2 *corners, const C2DColour *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_sink = (int)corners;
    g_sink = (int)colour;
    g_clob();
    g_sink = (int)origin + count + (int)uvs;
}
CFeSpriteDef g_spr[8];
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, int id)
{
    CVec2 pivot(x, x), anchor(y, x);
    g_spr[id].SetupButton(&anchor, &pivot, id);
    g_spr[1].SetupButton(&anchor, &pivot, 3);
    InitFeGlyphUvs();
}
