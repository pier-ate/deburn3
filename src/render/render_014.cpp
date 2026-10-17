// render_014 (config/tu_split.csv tu 73, 0x3C2A0-0x3C810, .CRT$XCU segment 67).
// Drawing the mesh-particle pools (see render/shapeparticles.h): the caller at 0x17F770 runs
// BeginDraw, Draw for each of the 4 pools, then EndDraw.
// Not yet attempted: 0x3C390 (0x400 bytes, Draw: pool in EDI, time on the stack): per live
// particle, position = p + v*t + g*t^2 (g = 0x3FBED0), rotation from RW 0x1CF251, two RW matrix
// multiplies (0x1CF153), an inlined D3DXMatrixTranspose, vertex/pixel shader constants and an RW
// draw (0x1D7D30). Needs stand-ins for the D3D constant setters' register conventions.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/shapeparticles.h"
#include "render/graphicsmgr.h"
#include <xgmath.h>
#include "core/maths.h"
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)

extern CVec4 g_shapeGravity4;                   // 0x003FBED0 (0, -9.8, 0, 0 style gravity vector)
extern "C" void RwXbDrawPrim(int type, int start, int count);   // 0x001D7D30 (RW draw, cdecl)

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

// FUNCTION: 0x0003c390 ?Draw@CShapeParticlePool@@QAEXM@Z (NONMATCHING prologue to the XGMatrixRotationAxis call matches; the game initialises its identity matrix twice (before and again after the rotation call) and keeps a different matrix/stack layout (frame 0x178 vs ours 0x138), then loop tail differs; tried: tint copy by assignment, inline pos maths via _mm intrinsics)
// Draws every live particle: position = p + v*t + g*t^2 (y floored at landY), spun about its axis,
// then world * view-projection transposed into vertex-shader constants 0x70..0x73, the tint
// (first particle's colour clamped to 0.2) in 0x60.
void CShapeParticlePool::Draw(float time)
{
    D3DDevice_SetStreamSource(0, vb, 12);
    CShapeParticle *p = particles;
    CVec4 tint;
    tint = p->colour;
    for (unsigned i = 0; i < (unsigned)maxParticles; i++, p++) {
        if (!(time < p->endTime && time > p->startTime))
            continue;
        float t = time - p->startTime;
        float tt = t * t;
        CVec4 pos;
        pos.v = _mm_add_ps(_mm_add_ps(*(__m128 *)&p->pos, _mm_mul_ps(*(__m128 *)&p->vel, _mm_load1_ps(&t))),
                           _mm_mul_ps(g_shapeGravity4.v, _mm_load1_ps(&tt)));
        float y = MaxF(pos.y, pos.w);
        CVec4 axis = *(CVec4 *)&p->spin;
        float f = (t + 1.0f) * axis.w;
        axis.w = (f - (float)(int)f) * 360.0f;
        XGMATRIX world;
        float *w = (float *)&world;
        w[1] = w[2] = w[3] = 0.0f;
        w[4] = w[6] = w[7] = 0.0f;
        w[8] = w[9] = w[11] = 0.0f;
        w[0] = w[5] = w[10] = w[15] = 1.0f;
        w[12] = pos.x; w[13] = y; w[14] = pos.z;
        XGMATRIX rot;
        XGMatrixRotationAxis(&rot, (const XGVECTOR3 *)&axis, axis.w * g_k3A1248);
        XGMatrixMultiply(&world, &rot, &world);
        XGMATRIX wvp;
        XGMatrixMultiply(&wvp, &world, (const XGMATRIX *)((char *)&g_graphicsManager + 0x580));
        XGMatrixTranspose(&wvp, &wvp);
        tint.x = MinF(tint.x, 0.2f);
        tint.y = MinF(tint.y, 0.2f);
        tint.z = MinF(tint.z, 0.2f);
        tint.w = 1.0f;
        D3DDevice_SetVertexShaderConstant4(0x70, &wvp);
        D3DDevice_SetVertexShaderConstant1(0x60, &tint);
        RwXbDrawPrim(6, 0, numTriVerts);
    }
}

// FUNCTION: 0x0003c790
// Unbinds the stream and restores the default culling and depth test.
void EndShapeParticleDraw()
{
    D3DDevice_SetStreamSource(0, NULL, 0);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
}
