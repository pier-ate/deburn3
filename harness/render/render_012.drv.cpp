// Harness driver for src/render/render_012.cpp (run with d3d.standins.cpp and rw.standins.cpp).
// The pool set-up loop at 0x17E970: pool in EDI, shape index in EAX.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED /d2:"-inlT56 -inlfcsw20"
#include "render/shapeparticles.h"

extern const CShapeDef g_shapeDefs[4] = { { 9, 16, 0, 0 }, { 6, 6, 0, 0 }, { 14, 36, 0, 0 }, { 6, 6, 0, 0 } };
CShapeParticlePool g_pools[4];
CShapeParticle     g_particleBuf[0x100];
const int          g_poolSizes[4] = { 0x28, 0x3C, 0x28, 0x3C };
const int          g_poolStarts[4] = { 0, 0x28, 0x64, 0x8C };

D3DVertexBuffer *volatile g_vbSink;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    // Other callers of the library's CreateVertexBuffer2 (it has many in the game; not inlined there).
    g_vbSink = D3DDevice_CreateVertexBuffer2(0x40);
    g_vbSink = D3DDevice_CreateVertexBuffer2(0x80);
    for (int i = 0; i < 4; i++) {
        CShapeParticlePool &p = g_pools[i];
        p.particles = &g_particleBuf[g_poolStarts[i]];
        p.maxParticles = g_poolSizes[i];
        p.CreateShape(i);
    }
}

// Keep the library's own copy of CreateVertexBuffer2 (the game calls it out of line, 0x34FBC0).
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_CreateVertexBuffer2 };
