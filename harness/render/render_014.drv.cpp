// Harness driver for src/render/render_014.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// 0x17F770: BeginDraw; Draw for each of 4 pools (pool in EDI, time pushed); EndDraw.
#include "render/shapeparticles.h"

RwUInt32 g_shapeParticleVS;
void BeginShapeParticleDraw();
void EndShapeParticleDraw();
void (*g_drawHook)(int);

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BeginShapeParticleDraw();
    for (int i = 0; i < 4; i++)
        g_drawHook(i);
    EndShapeParticleDraw();
}
