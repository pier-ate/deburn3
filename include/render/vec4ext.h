// CVec4 helpers that are not (yet) in include/core/vec4.h.
//
// Each of these is a header inline whose out-of-line COMDAT copy landed in a render TU (the first
// module in link order with a call site that didn't inline it):
//   0x000328B0  MulInPlace (componentwise *=, render_005)
//   0x000328F0  Cross       (render_005)
//   0x0003B060  IsNearZero  (render_011)
//   0x00038BC0  LengthSq    (render_008)
// TODO(merge): these look like CVec4 members (operator*=(const CVec4&), Cross, IsZero) and should
// move into include/core/vec4.h once checked there; MulInPlace takes `this` in ECX and pops its
// argument (ret 4), exactly like a __thiscall member.
#ifndef RENDER_VEC4EXT_H
#define RENDER_VEC4EXT_H

#include "core/vec4.h"

// 0x000328B0: a *= b componentwise; returns a copy (the union copy-out is four integer moves).
inline CVec4 MulInPlace(CVec4 &a, const CVec4 &b)
{
    a.v = _mm_mul_ps(a.v, b.v);
    return a;
}

// 0x000328F0: a x b (w = a.w*b.w - a.w*b.w = 0).
inline CVec4 Cross(const CVec4 &a, const CVec4 &b)
{
    __m128 a1 = _mm_shuffle_ps(a.v, a.v, 0xC9);     // y z x w
    __m128 b1 = _mm_shuffle_ps(b.v, b.v, 0xD2);     // z x y w
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);       // z x y w
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);       // y z x w
    CVec4 r;
    r.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return r;
}

// 0x00038BC0: |v.xyz|^2 (the same sum as Normalise, through a stack slot).
inline float LengthSq(const CVec4 &v)
{
    __m128 sq = _mm_mul_ps(v.v, v.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    return lenSq;
}

// |v.xyz|^2 below 2^-32.
const float kVec4ZeroLenSq = 2.3283064e-10f;    // 0x003B191C (pool)

#endif
