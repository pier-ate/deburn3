// render_012 (config/tu_split.csv tu 71, 0x3BFB0-0x3C0D0, .CRT$XCU segment 65).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "render/shapeparticles.h"

// (q8x, from core/gamedata.cpp) The four built-in shapes: corners, triangle strip, and the table that lists them. Shapes 1 and 3 are the same.
extern const RwV3d g_shapeVerts0[9] = {                  // 0x003871B8
    { -0.00975f, -0.384084f, 0.072838f }, { -0.00975f, -0.391321f, 0.0213441f }, { 0.06825f, -0.361955f, 0.0434726f },
    { -0.06825f, 0.0240707f, -0.014338f }, { -0.06825f, 0.00457066f, -0.072838f },
    { -0.02925f, -0.0149293f, -0.040338f }, { 0.02275f, 0.378321f, 0.011662f }, { 0.02275f, 0.391321f, -0.033838f },
    { 0.05525f, 0.378321f, -0.020838f },
};
extern const unsigned char g_shapeIndices0[16] = { 1, 2, 4, 5, 7, 8, 6, 5, 3, 2, 0, 1, 3, 4, 6, 7 }; // 0x00387224
extern const RwV3d g_shapeVerts2[14] = {                 // 0x00387238
    { -0.14f, 0.145f, -0.115f }, { -0.14f, 0.145f, 0.0f }, { -0.02f, 0.145f, -0.06f }, { 0.06f, 0.145f, -0.115f },
    { 0.02f, 0.0225f, -0.08f }, { 0.01f, -0.0425f, 0.035f }, { -0.14f, -0.0675f, 0.0f }, { -0.04f, -0.0675f, -0.065f },
    { -0.04f, -0.0675f, 0.0f }, { -0.137904f, -0.237057f, 0.025575f }, { -0.0459482f, -0.28926f, -0.0370884f },
    { -0.0382715f, -0.240163f, 0.0237847f }, { 0.0536846f, -0.292366f, -0.0388787f },
    { 0.0613613f, -0.243269f, 0.0219945f },
};
extern const unsigned char g_shapeIndices2[36] = {       // 0x003872E0
    2, 1, 8, 6, 11, 9, 10, 6, 7, 1, 0, 2, 3, 4, 0, 7, 7, 8, 8, 2, 5, 4, 13, 12, 11, 10, 10, 12, 7, 4, 4, 5, 5, 8, 13,
    11,
};
extern const RwV3d g_shapeVerts1[6] = {                  // 0x00387308
    { -0.005f, -0.07f, 0.05f }, { -0.02f, 0.0f, -0.13f }, { 0.14f, 0.08f, 0.0f }, { 0.05f, -0.01f, -0.01f },
    { 0.145f, -0.03f, 0.13f }, { -0.14f, 0.0f, -0.01f },
};
extern const unsigned char g_shapeIndices1[6] = { 0, 1, 2, 3, 4, 5 }; // 0x00387350
extern const CShapeDef g_shapeDefs[4] = {                // 0x00387358
    { 9, 16, g_shapeVerts0, g_shapeIndices0 }, { 6, 6, g_shapeVerts1, g_shapeIndices1 },
    { 14, 36, g_shapeVerts2, g_shapeIndices2 }, { 6, 6, g_shapeVerts1, g_shapeIndices1 },
};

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
int g_fxListNext = 0;                                    // 0x004A1D14 (q34x: from physics/corona.cpp; it stands behind render_009.cpp's in the block of explicit zeros)
// (q34x) The four pools' 40 + 60 + 40 + 60 particles (g_fxPoolSizes, render_014.cpp). Until now 170 (16 KB): the last pool wrote over what follows.
CShapeParticle g_fxShapeParticles[200];                  // 0x00549FE0
// ==== end of data ====
