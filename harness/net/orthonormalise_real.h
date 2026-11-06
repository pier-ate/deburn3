// esc416: the real bodies of Orthonormalise 0xFF270 and its only non-header callee AbsVec 0xFF090 (both MATCH
// in src/net/C_vt_003AC6E8.cpp; keep in step). The game's Orthonormalise calls only LTCG code (CVec4::Dot,
// Vec4Cross, NormaliseLength, Normalise as out-of-line COMDATs, AbsVec): write set xmm0-3,eax,ecx,edx, so
// callers keep XMM4-7 live across it, which an opaque g_fp() stand-in forbids (xmmclobber MORE).
// The game passes the matrix in ESI (decided by the callers).
#pragma once
#include <xmmintrin.h>
#include "core/vec4.h"
#include "core/matrix.h"

CVec4 AbsVec(const CVec4 &a)
{
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
}

#define ORTHO_CROSS_TO_R(dst, a, b)                                                 \
    {                                                                               \
        __m128 a1_ = _mm_shuffle_ps((a)->v, (a)->v, 0xC9);                          \
        __m128 b1_ = _mm_shuffle_ps((b)->v, (b)->v, 0xD2);                          \
        __m128 a2_ = _mm_shuffle_ps(a1_, a1_, 0xC9);                                \
        __m128 b2_ = _mm_shuffle_ps(b1_, b1_, 0xD2);                                \
        (dst)->v = _mm_sub_ps(_mm_mul_ps(a1_, b1_), _mm_mul_ps(a2_, b2_));          \
    }

#pragma inline_depth(0)
void CMatrix::Orthonormalise()      // esc564: a CMatrix member (core/matrix.h)
{
    CVec4 *r0 = &row[0];
    CVec4 d;
    d.x = r0->NormaliseLength();
    CVec4 *r1 = &row[1];
    d.y = r1->NormaliseLength();
    CVec4 *r2 = &row[2];
    float l2 = r2->NormaliseLength();
    if (0.0f < d.x) {
        if (0.0f < d.y) {
            if (l2 > 0.0f) {
                d.x = r1->Dot(*r2);
                d.y = r2->Dot(*r0);
                d.z = r0->Dot(*r1);
                d.v = AbsVec(d).v;
                if (d.y > d.x) {
                    if (d.z > d.x) {
                        *r0 = Vec4Cross(*r1, *r2);
                        r0->Normalise();
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                    } else {
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                    }
                } else {
                    if (d.z > d.y) {
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                        *r0 = Vec4Cross(*r1, *r2);
                        r0->Normalise();
                    } else {
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                    }
                }
            } else {
                ORTHO_CROSS_TO_R(r2, r0, r1);
                r2->Normalise();
                ORTHO_CROSS_TO_R(r1, r2, r0);
                r1->Normalise();
            }
        } else {
            ORTHO_CROSS_TO_R(r1, r2, r0);
            r1->Normalise();
            ORTHO_CROSS_TO_R(r0, r1, r2);
            r0->Normalise();
        }
    } else {
        ORTHO_CROSS_TO_R(r0, r1, r2);
        r0->Normalise();
        ORTHO_CROSS_TO_R(r2, r0, r1);
        r2->Normalise();
    }
}
#pragma inline_depth()
