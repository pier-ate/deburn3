// render_012 (config/tu_split.csv tu 71, 0x3BFB0-0x3C0D0, .CRT$XCU segment 65).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/shapeparticles.h"

extern const CShapeDef g_shapeDefs[4];          // 0x00387358

// FUNCTION: 0x0003bfb0 ?CreateShape@CShapeParticlePool@@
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
        const RwV3d *src = &def.verts[def.indices[i]];
        *out = *src;
        out++;
    }

    radius = 0.0f;
    for (int i = 0; i < def.numVerts; i++)
    {
        const RwV3d *v = &def.verts[i];
        radius = MaxF(radius, RwV3dLength(v));
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
char g_fxShapeParticles[16384];                          // 0x00549FE0
// ==== end of data ====
