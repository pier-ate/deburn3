// LookBasis 0xBFB50 (dir=EAX, up=ECX, return slot in EBX) for harnesses whose targets reach it, directly or through
// CamLookAt 0xBFBE0: the real body. Keep in step with src/frontend/widgets/carstats.cpp (MATCH there).
// k1t: a stand-in that calls opaque code (`g_fp()`) while the result object is live makes LTCG assume that the
// return slot's address is kept. Every caller up the chain then gives each by-value matrix result a slot of its own:
// CB3's camera Setup 0x15BD10 had a frame of 0x138 for the game's 0xF8 (20 -> MATCH with this body, no source change).
// Include once per harness link, after core/basis.h.
#ifndef HARNESS_COMMON_LOOKBASIS_REAL_H
#define HARNESS_COMMON_LOOKBASIS_REAL_H
#include "core/basis.h"

CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    m.row[2].v = dir.v;
    m.row[1].v = up.v;
    __m128 a1 = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[0].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[0].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
}
#endif
