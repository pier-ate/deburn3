// render_014 (config/tu_split.csv tu 73, 0x3C2A0-0x3C810, .CRT$XCU segment 67).
// Drawing the mesh-particle pools (see render/shapeparticles.h): the caller at 0x17F770 runs
// BeginDraw, Draw for each of the 4 pools, then EndDraw.
// 0x3C390 (DrawShapePool: pool in EDI, time on the stack): per live particle, position =
// p + v*t + g*t^2 (g = 0x3FBED0), rotation from XG 0x1CF251, two XG matrix multiplies (0x1CF153),
// an inlined XGMatrixTranspose, vertex shader constants and an RW draw (0x1D7D30).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/shapeparticles.h"
#include "render/graphicsmgr.h"
#include <xgmath.h>
#include "core/maths.h"
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)

#include "core/vec4init.h"
extern SVec4Init g_shapeGravity4Data;  // 0x003FBED0 (0, -9.8, 0, 0 style gravity vector)
#define g_shapeGravity4 ((CVec4 &)g_shapeGravity4Data)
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

static inline float Vec4X(__m128 v) { CVec4 c(v); return c.x; }
static inline float Vec4Y(__m128 v) { CVec4 c(v); return c.y; }
static inline float Vec4Z(__m128 v) { CVec4 c(v); return c.z; }

// FUNCTION: 0x0003c390 ?DrawShapePool@@YAXPAUCShapeParticlePool@@M@Z
// Matching notes (esc432, f10b, f16b): a free function (caller-pop); XGMatrixIdentity(&world) before AND after the
// rotation call; pi/180 as the literal 0.017453292f, not the const object g_k3A1248; the tint clamped z, y, x into
// locals then stored x, y, z, w. f16b 32 -> MATCH: the axis is a default-constructed XGVECTOR3 whose x, y, z are
// assigned as three statements from by-value CVec4 copies (Vec4X/Y/Z); the three-argument constructor loads and
// stores the components in another order (the member assignments in the order x, z, y score 4).
// Draws every live particle: position = p + v*t + g*t^2 (y floored at landY), spun about its axis,
// then world * view-projection transposed into vertex-shader constants 0x70..0x73, the tint
// (first particle's colour clamped to 0.2) in 0x60.
void DrawShapePool(CShapeParticlePool *pool, float time)
{
    D3DDevice_SetStreamSource(0, pool->vb, 12);
    CShapeParticle *p = pool->particles;
    CVec4 tint;
    tint = p->colour;
    for (unsigned i = 0; i < (unsigned)pool->maxParticles; p++, i++) {
        if (!(time < p->endTime && time > p->startTime))
            continue;
        float t = time - p->startTime;
        float tt = t * t;
        CVec4 pos;
        pos.v = _mm_add_ps(_mm_add_ps(*(__m128 *)&p->pos, _mm_mul_ps(*(__m128 *)&p->vel, _mm_load1_ps(&t))),
                           _mm_mul_ps(g_shapeGravity4.v, _mm_load1_ps(&tt)));
        float y = MaxF(pos.y, pos.w);
        CVec4 axis;
        axis.v = *(__m128 *)&p->spin;
        float f = (t + 1.0f) * axis.w;
        axis.w = (f - (float)(int)f) * 360.0f;
        float angle = axis.w * 0.017453292f;
        XGMATRIX rot;
        XGVECTOR3 dir;
        dir.x = Vec4X(axis.v);
        dir.y = Vec4Y(axis.v);
        dir.z = Vec4Z(axis.v);
        XGMATRIX world;
        XGMatrixIdentity(&world);
        XGMatrixRotationAxis(&rot, &dir, angle);
        XGMatrixIdentity(&world);
        world._41 = pos.x; world._42 = y; world._43 = pos.z;
        XGMatrixMultiply(&world, &rot, &world);
        XGMATRIX wvp;
        XGMatrixMultiply(&wvp, &world, (const XGMATRIX *)((char *)&g_graphicsManager + 0x580));
        XGMatrixTranspose(&wvp, &wvp);
        float tz = MinF(tint.z, 0.2f);
        float ty = MinF(tint.y, 0.2f);
        float tx = MinF(tint.x, 0.2f);
        tint.x = tx;
        tint.y = ty;
        tint.z = tz;
        tint.w = 1.0f;
        D3DDevice_SetVertexShaderConstant4(0x70, &wvp);
        D3DDevice_SetVertexShaderConstant1(0x60, &tint);
        RwXbDrawPrim(6, 0, pool->numTriVerts);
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
SVec4Init g_shapeGravity4Data = { 0.0f, -4.9f, 0.0f, -4.9f }; // 0x003FBED0
// ==== end of data ====
