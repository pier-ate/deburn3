// render_014 (config/tu_split.csv tu 73, 0x3C2A0-0x3C810, .CRT$XCU segment 67).
// Drawing the mesh-particle pools (see render/shapeparticles.h): the caller at 0x17F770 runs
// BeginDraw, Draw for each of the 4 pools, then EndDraw.
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers.
// Not yet attempted: 0x3C390 (0x400 bytes, Draw: pool in EDI, time on the stack): per live
// particle, position = p + v*t + g*t^2 (g = 0x3FBED0), rotation from RW 0x1CF251, two RW matrix
// multiplies (0x1CF153), an inlined D3DXMatrixTranspose, vertex/pixel shader constants and an RW
// draw (0x1D7D30). Needs stand-ins for the D3D constant setters' register conventions.
#include "render/shapeparticles.h"

extern RwUInt32 g_shapeParticleVS;              // 0x004D65E0 (vertex shader handle)

// FUNCTION: 0x0003c2a0
// Particle vertex shader, no pixel shader, alpha blending on, alpha test off, z-test/write on
// with LESS, no culling.
void BeginShapeParticleDraw()
{
    RwXbSetVertexShader(g_shapeParticleVS);
    RwXbSetPixelShader(0);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
}

// FUNCTION: 0x0003c790
// Unbinds the stream and restores the default culling and depth test.
void EndShapeParticleDraw()
{
    D3DDevice_SetStreamSource(0, NULL, 0);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
}
