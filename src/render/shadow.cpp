// shadow (config/tu_split.csv tu 80, 0x43350-0x43FC0, .CRT$XCU segment 74).
// Only the small state helper is decompiled so far. Not yet attempted: 0x43350, 0x43570, 0x43850,
// 0x43920 (16 callers), 0x43BF0 (texture-bind helper, texture in EAX, 18 callers), 0x43D40,
// 0x43DF0, 0x43EC0 (needs a SetVertexShaderConstant4 stand-in: register in ECX, data in EDX) and
// 0x43EF0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <xmmintrin.h>
#include <string.h>
#include "rw/rwcore.h"

extern unsigned char g_shadowFlag;      // 0x004A1D29 (placeholder name)
extern unsigned char g_texturedFlag;    // 0x004A1D2A (set while a texture is bound by BindTexture)
extern int           g_blendMode;       // 0x004A1D30
extern void         *g_rwBoundTexture;  // 0x0075DB70 (the cache RW keeps of the stage-0 texture)
extern float         g_shadowMatrix[16];// 0x004D66F0 (multiplied into the shadow matrices)
extern float         g_shadowConst[4];  // 0x004D6730 (vertex shader constant 0x70)

struct RwMatrixTag;
// RenderWare (cdecl, outside LTCG): out = a * b (0x1CF153) and the shader-constant draw (0x1D7D50).
extern "C" void RwMatrixMul(void *out, const void *a, const void *b);
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);
// D3D8 LTCG: SetVertexShaderConstant4 (register in ECX, data in EDX).
void SetVSConstant4(int reg, const void *data);

// FUNCTION: 0x00043b80
// Back to normal alpha blending (16 callers across the game).
void ResetAlphaBlend()
{
    g_shadowFlag = 0;
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// FUNCTION: 0x00043850
// Normal alpha blending, with the first two stage states set to 1 (16 callers? 2 callers).
void SetAlphaBlendStages()
{
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
}

// FUNCTION: 0x00043d40
void SetBlendMode(int mode)
{
    g_blendMode = mode;
    if (--mode == 0) {
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// FUNCTION: 0x00043ec0
void DrawShadowConst5(int a, int b)
{
    SetVSConstant4(0x70, g_shadowConst);
    RwXbDrawWithState(5, b, a, 0x20);
}

// FUNCTION: 0x00043bf0
// Texture bind (texture=EAX, 18 callers): stage 0 samples it, or is switched to the neutral state.
void BindShadowTexture(void *texture)
{
    if (texture) {
        g_rwBoundTexture = texture;
        RwXbSetStageState(0, 0, 1);
        RwXbSetStageState(0, 1, 1);
        RwXbSetStageState(0, 0xC, 4);
        RwXbSetStageState(0, 0x10, 4);
        g_texturedFlag = 1;
        return;
    }
    g_rwBoundTexture = 0;
    RwXbSetStageState(0, 0xC, 2);
    RwXbSetStageState(0, 0x10, 2);
    g_texturedFlag = 0;
}

struct Mat16 { float f[16]; };

// In-place-capable 4x4 transpose (D3DXMatrixTranspose, inlined).
static inline void Transpose4(const float *in, float *out)
{
    __m128 r0 = _mm_load_ps(in), r1 = _mm_load_ps(in + 4), r2 = _mm_load_ps(in + 8), r3 = _mm_load_ps(in + 12);
    __m128 t0 = _mm_unpacklo_ps(r0, r1), t1 = _mm_unpackhi_ps(r0, r1);
    __m128 t2 = _mm_unpacklo_ps(r2, r3), t3 = _mm_unpackhi_ps(r2, r3);
    _mm_storel_pi((__m64 *)out, t0);
    _mm_storel_pi((__m64 *)(out + 2), t2);
    _mm_storeh_pi((__m64 *)(out + 4), t0);
    _mm_storeh_pi((__m64 *)(out + 6), t2);
    _mm_storel_pi((__m64 *)(out + 8), t1);
    _mm_storel_pi((__m64 *)(out + 10), t3);
    _mm_storeh_pi((__m64 *)(out + 12), t1);
    _mm_storeh_pi((__m64 *)(out + 14), t3);
}

// FUNCTION: 0x00043df0  (NONMATCHING: the transpose pointers are spilled as in the game, but the game loads all four rows before any unpack/store and pushes the matrix constant before the copy; 3 attempts)
// Shadow matrix * the projection, transposed into shader constant 0x70, then the draw (mode 6).
// matrix=EAX, a and b on the stack.
void DrawShadowMatrix6(const float *matrix, int a, int b)
{
    __declspec(align(16)) float m[16];
    *(Mat16 *)m = *(const Mat16 *)matrix;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    RwMatrixMul(m, m, g_shadowMatrix);
    const float *volatile src = m;
    float *volatile dst = m;
    Transpose4(src, dst);
    SetVSConstant4(0x70, m);
    RwXbDrawWithState(6, b, a, 0x20);
}

// FUNCTION: 0x00043ef0  (NONMATCHING: as 0x43DF0)
void DrawShadowMatrix2(const float *matrix, int a, int b)
{
    __declspec(align(16)) float m[16];
    *(Mat16 *)m = *(const Mat16 *)matrix;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    RwMatrixMul(m, m, g_shadowMatrix);
    const float *volatile src = m;
    float *volatile dst = m;
    Transpose4(src, dst);
    SetVSConstant4(0x70, m);
    RwXbDrawWithState(2, b, a, 0x20);
}
