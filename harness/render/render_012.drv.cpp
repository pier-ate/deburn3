// Harness driver for src/render/render_012.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// The pool set-up loop at 0x17E970: pool in EDI, shape index in EAX.
#include "render/shapeparticles.h"

extern const CShapeDef g_shapeDefs[4] = { { 9, 16, 0, 0 }, { 6, 6, 0, 0 }, { 14, 36, 0, 0 }, { 6, 6, 0, 0 } };
CShapeParticlePool g_pools[4];
CShapeParticle     g_particleBuf[0x100];
const int          g_poolSizes[4] = { 0x28, 0x3C, 0x28, 0x3C };
const int          g_poolStarts[4] = { 0, 0x28, 0x64, 0x8C };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    for (int i = 0; i < 4; i++) {
        CShapeParticlePool &p = g_pools[i];
        p.particles = &g_particleBuf[g_poolStarts[i]];
        p.maxParticles = g_poolSizes[i];
        p.CreateShape(i);
    }
}
