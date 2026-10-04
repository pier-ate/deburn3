// render_012 (config/tu_split.csv tu 71, 0x3BFB0-0x3C0D0, .CRT$XCU segment 65).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/shapeparticles.h"

extern const CShapeDef g_shapeDefs[4];          // 0x00387358

// FUNCTION: 0x0003bfb0 ?CreateShape@CShapeParticlePool@@  (NONMATCHING: copy-loop register homes only: the game has the vertex pointer in EAX, base in EBX, dst copy in EBX; here src/base/dst are permuted among EAX/EBX/EBP; with the real d3d8ltcg linked (/d2:-inlT60 keeps CreateVertexBuffer2 out of line) everything before the loop and the radius loop match; tried: out++ vs out[i], dst temp, src temp, per-field copy)
// Builds the pool's vertex buffer by expanding the shape's index list, and the shape's bounding
// radius from its vertices. The lock (D3DVertexBuffer_Lock2 with no flags, which waits for the GPU)
// is inlined from d3d8ltcg.lib.
void CShapeParticlePool::CreateShape(int shape)
{
    const CShapeDef &def = g_shapeDefs[shape];
    numTriVerts = def.numIndices;
    vb = D3DDevice_CreateVertexBuffer2(numTriVerts * sizeof(RwV3d));

    BYTE *data;
    D3DVertexBuffer_Lock(vb, 0, 0, &data, 0);
    RwV3d *out = (RwV3d *)data;
    for (int i = 0; i < numTriVerts; i++)
    {
        RwV3d *dst = out++;
        *dst = def.verts[def.indices[i]];
    }

    radius = 0.0f;
    for (int i = 0; i < def.numVerts; i++)
        radius = MaxF(radius, RwV3dLength(&def.verts[i]));
}
