// Harness driver for src/cg1/render2d/render2d_006.cpp.
#include "cg1/twod.h"
#include "frontend/feheap.h"
#include "core/vec4.h"
#include "common/pin.h"

CFeHeapLayer *g_feHeapLayers;
CFeTexDict g_feTexDict;
C2DTexture *g_2dTexture;
C2DTexture *g_2dBoundTexture;
unsigned int g_2dBatchCount;
CVec2 g_2dTexelBias;
static void (*volatile g_hook)();
static void *volatile g_pal;
extern "C" long __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_pal = palette;
    g_hook();
    return 0;
}
PIN_FUNC(D3DDevice_SetPalette);
static CVec4 *volatile g_alignedPtr;
void Flush2D() { CVec4 v; g_alignedPtr = &v; g_hook(); g_2dBatchCount = 0; }

void *volatile harness_escape[] = { &g_feHeapLayers, &g_2dTexture, &g_2dBoundTexture, &g_2dBatchCount, &g_2dTexelBias };

extern "C" __declspec(dllexport) void HarnessEntry(C2DTexture *tex, void *mem, short layer, float x, float y)
{
    Set2DTextureOutOfLine(tex);
    g_feTexDict.Free(mem, layer);
    Set2DTexelBias(x, y);
}
