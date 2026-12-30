// Draws the pools of small shapes (debris; render/shapeparticles.h): the caller at 0x17F770 runs
// BeginShapeParticleDraw, DrawShapePool for each of the 4 pools, then EndShapeParticleDraw.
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
#include "render/shapeparticles.h"
#include "render/graphicsmgr.h"
#include <xgmath.h>
#include "core/maths.h"
#include "core/rdataconst.h"

#include "core/vec4init.h"

// The file's own constants, in the game's order.
const float krShapeFour      = 4.0f;
const float kParticleGravity = -9.8f;
const float krShapePointSix  = 0.6f;
const float krShapeTintLimit = 0.2f;                                    // the most a tint component may be

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// kParticleGravity is read by AddParticle 0x3C0D0 in addshape.cpp; in the game the two are one file.
inline float UnplacedConstants76(float r) { return r * krShapeFour + r * kParticleGravity + r * krShapePointSix + r * krHalfFrame; }

SVec4Init g_shapeGravity4Data(0.0f, -4.9f, 0.0f, -4.9f);         // 0x003FBED0 half the gravity, for the g * t^2 term
CVec4F kParticleColourScale(0.5f, 0.5f, 0.5f, 0.0f);             // 0x003FBEE0 read by AddParticle (addshape.cpp)
#define g_shapeGravity4 ((CVec4 &)g_shapeGravity4Data)
extern "C" void RwXbDrawPrim(int type, int start, int count);   // 0x001D7D30 (RenderWare)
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
// Draws every live particle: position = p + v*t + g*t^2 (g: half the gravity), spun about its axis,
// then world * view-projection transposed into vertex-shader constants 0x70..0x73, the tint
// (the colour of the pool's first particle, at most 0.2, for all of them) in 0x60. The w lanes hold the height on the path after the
// first bounce; the greater of the two heights counts.
// Must stay: `world` set to identity twice, pi/180 as a number, `dir` set by three statements, the tint clamped z, y, x.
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
        XGMatrixMultiply(&wvp, &world, (const XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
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

