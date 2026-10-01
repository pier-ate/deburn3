// Game-mode rules TU (config/tu_split.csv tu 48, 0x2C0D0-0x2C140, .CRT$XCU segment 42; header
// blocks H1 H2 H3 H5 H4 H6 H7).
//
// The only function is a vector helper with 54 callers across the game (game modes, vehicles,
// physics, world), declared as CVec4::NormaliseLength in include/core/vec4.h. Either it is the
// out-of-line copy of a header inline (this would be the first module in link order that failed
// to inline it; pilot-core.md, "Placement of out-of-line copies") or a plain member defined here
// and inlined across modules by LTCG; both give the same bytes. It is defined here so that the
// whole-program view (tools/ltcgfull.py) emits it.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "core/vec4.h"

// FUNCTION: 0x0002c0d0
// Vector in EAX, length returned in XMM0. Same body as CVec4::Normalise (0x11640) plus the length
// stored through a float local; the 1.0f it splats is this module's own kVec4One copy (0x386194).
float CVec4::NormaliseLength()
{
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    float length;
    _mm_store_ss(&length, len);
    __m128 inv = _mm_div_ss(_mm_load1_ps(&kVec4One), len);
    v = _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
    return length;
}
