// Harness driver for src/render/render_010.cpp (run with render_010.shaderconst.cpp).
// Call site shaped like 0x1ACF6F (DrawCrashProps): push all, mats, count, &g_lightVolume.
#include <xtl.h>
#include "common/pin.h"
#include "render/lightvolume.h"
#include "render/graphicsmgr.h"

void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all);

CGraphicsManager g_graphicsManager;     // 0x004D6170
CLightVolume g_lightVolume;             // 0x00549E50
void *volatile g_escape010[] = { &g_graphicsManager, &g_lightVolume };
static void (*volatile g_fpDraw)();
static volatile int g_sinkDraw;
extern "C" void LightDraw(int a, int b, int c) { g_sinkDraw = a + b + c; g_fpDraw(); }   // 0x1D7D10 (cdecl)
PIN_FUNC(LightDraw);

const float *volatile g_mats;
volatile char g_count, g_all;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LightVolumeDrawInstances(&g_lightVolume, g_count, g_mats, g_all);
}
