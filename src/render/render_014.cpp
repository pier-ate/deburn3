// render_014 (config/tu_split.csv tu 73, 0x3C2A0-0x3C810, .CRT$XCU segment 67).
// Drawing the mesh-particle pools (see render/shapeparticles.h): the caller at 0x17F770 runs
// BeginDraw, Draw for each of the 4 pools, then EndDraw.
// 0x3C390 (DrawShapePool: pool in EDI, time on the stack): per live particle, position =
// p + v*t + g*t^2 (g = 0x3FBED0), rotation from XG 0x1CF251, two XG matrix multiplies (0x1CF153),
// an inlined XGMatrixTranspose, vertex shader constants and an RW draw (0x1D7D30).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "render/shapeparticles.h"
#include "render/graphicsmgr.h"
#include <xgmath.h>
#include "core/maths.h"
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)

#include "core/vec4init.h"

// The file's own constants, in the game's order (row 76 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShapeFour      = 4.0f;
const float kParticleGravity = -9.8f;
const float krShapePointSix  = 0.6f;
const float krShapeTintLimit = 0.2f;                                    // the most a tint component may be

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x: kParticleGravity is read by AddParticle 0x3C0D0, in render_013.cpp until the two are one file.)
inline float UnplacedConstants76(float r) { return r * krShapeFour + r * kParticleGravity + r * krShapePointSix + r * krHalfFrame; }

SVec4Init g_shapeGravity4Data = { 0.0f, -4.9f, 0.0f, -4.9f };    // 0x003FBED0 half the gravity, for the g * t^2 term
CVec4F kParticleColourScale(0.5f, 0.5f, 0.5f, 0.0f);             // 0x003FBEE0 read by AddParticle (render_013.cpp)
#define g_shapeGravity4 ((CVec4 &)g_shapeGravity4Data)
extern "C" void RwXbDrawPrim(int type, int start, int count);   // 0x001D7D30 (RW draw, cdecl)
extern const int g_fxPoolSizes[4] = { 40, 60, 40, 60 };               // 0x00387470
extern const int g_fxPoolStarts[4] = { 0, 40, 100, 140 };             // 0x00387480




// FUNCTION: 0x0003c2a0
// Particle vertex shader, no pixel shader, alpha blending on, alpha test off, z-test/write on
// with LESS, no culling.
void BeginShapeParticleDraw()
{
    RwXbSetVertexShader(g_graphicsManager.m_shapeParticleVS);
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
        float tz = MinF(tint.z, krShapeTintLimit);
        float ty = MinF(tint.y, krShapeTintLimit);
        float tx = MinF(tint.x, krShapeTintLimit);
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

