// render_008 (config/tu_split.csv tu 66, 0x38200-0x38C60, .CRT$XCU segment 60).
// Not yet attempted: 0x38200 (0x7C0 bytes, called from 0x17F9C9 with a byte flag on the stack and
// an index in ECX): shifts a per-car history of 0x50-byte matrix records (0x5492B0 + i*0x5A0)
// every 1/96 s and draws it; mostly unrolled struct copies.
// 0x38BC0 and 0x38C00 are small shared helpers called from vehicle/world code (0x10A110,
// 0x10AF09, 0x156DAD); they may start a separate TU (an out-of-line header copy normally sits
// before the module's own code, not after it).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "core/defs.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "rw/rwcore.h"

// FUNCTION: 0x000389e0
// Puts back the default states after the effect drawn by 0x38200 (both called from 0x17F9C9..):
// stage 0 disabled and wrapping, no alpha kill, normal alpha blending, LESSEQUAL depth test, point
// sprites off, textures on stages 0 and 3 unbound.
void ResetEffectStates()
{
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_POINTSCALEENABLE, FALSE);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[3] = NULL;
}

// FUNCTION: 0x00038bc0 ?LengthSq@@
HEADER_INLINE(float LengthSq(const CVec4 &v))

// FUNCTION: 0x00038c00
// dst[i] = src[i].xyz * m (with translation), four lanes, in SSE asm. cdecl: everything on the
// stack, since the asm names the parameters.
// HAND-ASM: 0x38C00 has an EBP frame with no locals, the matrix pinned in XMM4-XMM7 and a
// `dec ecx; jnz` loop over ESI/EDI (VC 7.1 counts up and compares).
// MATCHING: a COMDAT (`extern inline`): CollideHulls 0x10AC20 reloads its spilled values after the call (i7v).
extern inline __declspec(noinline) void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        movaps  xmm7, [esi + 0x30]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        addps   xmm0, xmm7
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    for (int i = 0; i < count; i++) {
        __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(src[i].x), m->row[0].v), m->row[3].v);
        r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(src[i].y), m->row[1].v));
        r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(src[i].z), m->row[2].v));
        dst[i].v = r;
    }
#endif
}
