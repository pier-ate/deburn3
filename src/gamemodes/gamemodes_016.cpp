// Game-mode rules TU (config/tu_split.csv tu 48, 0x2C0D0-0x2C140, .CRT$XCU segment 42; header
// blocks H1 H2 H3 H5 H4 H6 H7).
// TODO(merge): include the header-constant headers once include/core has them.
//
// The only function is the out-of-line copy of a vector helper with 54 callers across the game
// (game modes, vehicles, physics, world): this is the first module in link order that failed to
// inline it, so the copy lands here (pilot-core.md, "Placement of out-of-line copies").
// MERGE ITEM: it belongs in include/core/vec4.h as a CVec4 member next to Normalise (0x11640),
// e.g. `float CVec4::NormaliseLength()`, with this file keeping only a HEADER_INLINE marker.
#include "core/vec4.h"

// FUNCTION: 0x0002c0d0
// Vector in EAX, length returned in XMM0. Same body as CVec4::Normalise (0x11640) plus the length
// stored through a float local; the 1.0f it splats is this module's own kVec4One copy (0x386194).
float NormaliseLength(CVec4 &vec)
{
    __m128 sq = _mm_mul_ps(vec.v, vec.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    float length;
    _mm_store_ss(&length, len);
    __m128 inv = _mm_div_ss(_mm_load1_ps(&kVec4One), len);
    vec.v = _mm_mul_ps(vec.v, _mm_shuffle_ps(inv, inv, 0));
    return length;
}
