// HARNESS-LINK: xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// Harness driver for src/render/render_010.cpp (run with render_010.shaderconst.cpp).
// Call site shaped like 0x1ACF6F (DrawCrashProps): push all, mats, count, &g_lightVolume.
// p557: 0x3AAD0 LightVolumeDrawInstancesLit is visible too (callers 0x1ACF7F / 0x1ADD12); its callees
// (FrustumTest, XGMatrix*, CVec4::Normalise, the raw shader-constant setter) stay unresolved.
#include <xtl.h>
#include "common/pin.h"
#include "render/lightvolume.h"
#include "render/graphicsmgr.h"

void __stdcall LightVolumeDrawInstances(CLightVolume *lv, char count, const float *m, char all);
void __stdcall LightVolumeDrawInstancesLit(char count, const float *m, CLightVolume *lv, char all);

CGraphicsManager g_graphicsManager;     // 0x004D6170
CLightVolume g_lightVolume;             // 0x00549E50
// h16b: own storage (undefined, both shared one address under /FORCE:UNRESOLVED)
unsigned char g_d3dDirtyFlags;          // 0x0035D6A8
unsigned g_d3dVSConstShadow64[12];      // 0x00360438
void *volatile g_escape010[] = { &g_graphicsManager, &g_lightVolume, &g_d3dDirtyFlags, g_d3dVSConstShadow64 };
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

extern "C" __declspec(dllexport) void HarnessEntryLit()
{
    LightVolumeDrawInstancesLit(1, g_mats, &g_lightVolume, 0);
}

extern "C" __declspec(dllexport) void HarnessEntryLit2()
{
    LightVolumeDrawInstancesLit(g_count, g_mats, &g_lightVolume, g_all);
}
