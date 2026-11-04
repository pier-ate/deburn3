// Harness driver for src/render/render_014.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// 0x17F770: BeginDraw; Draw for each of 4 pools (pool in EDI, time pushed); EndDraw.
// HARNESS-LINK: xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "render/shapeparticles.h"
#include "core/vec4.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"

RwUInt32 g_shapeParticleVS;
void BeginShapeParticleDraw();
void EndShapeParticleDraw();
CShapeParticlePool g_pools[4];
void DrawShapePool(CShapeParticlePool *pool, float time);
float g_drawTime;
CVec4 g_shapeGravity4;
static void (*volatile g_dpFp)();
static volatile int g_dpSink;
extern "C" void RwXbDrawPrim(int a, int b, int c) { g_dpSink = a + b + c; g_dpFp(); }   // 0x1D7D30 (cdecl)
PIN_FUNC(RwXbDrawPrim);
CGraphicsManager g_graphicsManager;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BeginShapeParticleDraw();
    for (int i = 0; i < 4; i++)
        DrawShapePool(&g_pools[i], g_drawTime);
    EndShapeParticleDraw();
}
