// CVec4::NormaliseFast: a fast, less exact normalise, which returns the inverse length. Not network code: only the
// sounds of the cars use it (audio/trafficaudio.cpp and vehiclesoundset.cpp: 0x146669, 0x14706E, 0x149EDD, ...).
#include "core/vec4.h"

// ONLY-MATCHING: `extern inline`, on which the code of the callers (0x149DB0) depends, as with ClampedDotR (0xFF0E0).
// FUNCTION: 0x000FF030
extern inline __declspec(noinline) float CVec4::NormaliseFast()
{
    __m128 a = v;
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    v = _mm_mul_ps(a, len);
    float r;
    _mm_store_ss(&r, len);
    return r;
}
