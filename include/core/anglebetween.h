// AngleBetween 0x000FF160: the angle in degrees between two vectors, a header inline that the game never
// expands (an out-of-line COMDAT, emitted once; the out-of-line copy is marked in src/net/C_vt_003AC6E8.cpp).
#ifndef CORE_ANGLEBETWEEN_H
#define CORE_ANGLEBETWEEN_H

#include <xmmintrin.h>
#include "core/maths.h"
#include "core/vec4.h"

// 0x000FF0E0 (src/net/C_vt_003AC6E8.cpp): clamped dot product; declared (b, a) so the EAX operand is set
// up first at the call sites (match_m36; also declared in audio/trackaudio.h).
float ClampedDotR(const CVec4 &b, const CVec4 &a);

// A by-value __m128 normalise (rsqrt estimate); the in-place CVec4& form made b reload after the first
// normalise in AngleBetween.
static __forceinline __m128 AngleNormFastV(__m128 a)
{
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    float r;
    _mm_store_ss(&r, len);
    return _mm_mul_ps(a, len);
}

// 0x000FF160 (a = EAX, b = ECX, result in XMM0): normalise copies, clamped dot, acos (ACosDeg inlined).
// esc227: an out-of-line COMDAT in the game: its callers assume it clobbers every XMM register
// (ClassifyAxes 0x17AEC0 reloads 40.0f after each call, 0x125D70's float stays on the stack, R8). As a
// plain function the final link knew its real clobbers and kept values in XMM5/XMM6. esc229 moved the body
// here from C_vt_003AC6E8.cpp (where an `inline` definition with plain declarations elsewhere was an ODR
// mismatch); the callers' harness stand-ins went with it.
inline __declspec(noinline) float AngleBetween(const CVec4 *a, const CVec4 *b)
{
    __m128 va = a->v;
    __m128 vb = b->v;
    CVec4 na, nb;
    na.v = AngleNormFastV(va);
    nb.v = AngleNormFastV(vb);
    float c = ClampedDotR(na, nb);
    return (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
}

#endif
