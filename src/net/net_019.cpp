// 0xFF030: fast normalise of a CVec4 (rsqrtss estimate), returning the inverse length. Like
// net_018 this is a core maths helper, not online code (CVec4::NormaliseFast, declared in
// include/core/vec4.h), used by the camera/audio code (0x146669, 0x14706E, 0x149EDD, ...) with the
// vector in EAX. Defined here so that tools/ltcgfull.py emits it.
#include "core/vec4.h"

// m34x: `extern inline` (COMDAT), like ClampedDotR 0xFF0E0 and CVec4::NormaliseLength: a header inline the game never expands
// here. Its callers count the call as a change of ECX, which gives every earlier load into ECX one more successor in the
// scheduler (EngineListenerResponse 0x149DB0 -> MATCH with its natural x, y, z copies).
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
