// AngleBetween 0x000FF160: the angle in degrees between two vectors. Its address is marked in src/net/C_vt_003AC6E8.cpp.
#ifndef CORE_ANGLEBETWEEN_H
#define CORE_ANGLEBETWEEN_H

#include <xmmintrin.h>
#include "core/maths.h"
#include "core/vec4.h"

// 0x000FF0E0 (src/net/C_vt_003AC6E8.cpp): clamped dot product. The parameters must be in this order (b, a).
float ClampedDotR(const CVec4 &b, const CVec4 &a);

// Fast normalise (rsqrt estimate). Must take and return the vector by value.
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

// 0x000FF160: normalises copies of both, then the angle of their dot product. Must stay an inline function in the
// header that is never expanded: as a plain member of one file it gives its callers other registers.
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
