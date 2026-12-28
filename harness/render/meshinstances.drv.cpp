// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// Harness driver for src/render/meshinstances.cpp (run with meshinstances.shaderconst.cpp).
// Call site shaped like 0x1ACF6F (DrawCrashProps): push all, mats, count, &g_instancedMesh.
// p557: 0x3AAD0 DrawMeshInstancesLit is visible too (callers 0x1ACF7F / 0x1ADD12); its callees
// (FrustumTest, XGMatrix*, CVec4::Normalise, the raw shader-constant setter) stay unresolved.
#include <xtl.h>
#include "common/pin.h"
#include "render/instancedmesh.h"
#include "render/graphicsmgr.h"

void __stdcall DrawMeshInstances(CInstancedMesh *lv, char count, const float *m, char all);
void __stdcall DrawMeshInstancesLit(char count, const float *m, CInstancedMesh *lv, char all);

CGraphicsManager g_graphicsManager;     // 0x004D6170
CInstancedMesh g_instancedMesh;             // 0x00549E50
// h16b: own storage (undefined, both shared one address under /FORCE:UNRESOLVED)
void *volatile g_escape010[] = { &g_graphicsManager, &g_instancedMesh };
static void (*volatile g_fpDraw)();
static volatile int g_sinkDraw;
extern "C" void LightDraw(int a, int b, int c) { g_sinkDraw = a + b + c; g_fpDraw(); }   // 0x1D7D10 (cdecl)
PIN_FUNC(LightDraw);

const float *volatile g_mats;
volatile char g_count, g_all;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    DrawMeshInstances(&g_instancedMesh, g_count, g_mats, g_all);
}

extern "C" __declspec(dllexport) void HarnessEntryLit()
{
    DrawMeshInstancesLit(1, g_mats, &g_instancedMesh, 0);
}

extern "C" __declspec(dllexport) void HarnessEntryLit2()
{
    DrawMeshInstancesLit(g_count, g_mats, &g_instancedMesh, g_all);
}
