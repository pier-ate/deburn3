// render_012 (config/tu_split.csv tu 71, 0x3BFB0-0x3C0D0, .CRT$XCU segment 65).
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers.
#include "render/shapeparticles.h"

extern const CShapeDef g_shapeDefs[4];          // 0x00387358

// FUNCTION: 0x0003bfb0 ?CreateShape@CShapeParticlePool@@  (NONMATCHING: index-copy loop has EAX/EDX swapped)
// Everything up to the copy loop matches (including the inlined lock and the BlockOnTime
// convention), and so does the radius loop. In the copy loop the game keeps `out` in EDX and the
// count in EAX, and loads the vertex before forming its address; 10 loop shapes (out++, out[i],
// BYTE* stepping, per-field copies, hoisted verts, while loop) all give EAX/EDX the other way.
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
        *out++ = def.verts[def.indices[i]];

    radius = 0.0f;
    for (int i = 0; i < def.numVerts; i++)
        radius = MaxF(radius, RwV3dLength(&def.verts[i]));
}
