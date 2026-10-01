// render_011 (config/tu_split.csv tu 69, 0x3B060-0x3B0B0, .CRT$XCU segment 63).
// A single out-of-line copy of a CVec4 header inline (19 callers across the game).
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers.
#include "render/vec4ext.h"

// FUNCTION: 0x0003b060
// True when the xyz length squared is (nearly) zero. v in EAX; callers test AL.
bool IsNearZero(const CVec4 &v)
{
    __m128 sq = _mm_mul_ps(v.v, v.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    if (lenSq < kVec4ZeroLenSq)
        return true;
    return false;
}
