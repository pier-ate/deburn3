// 0xFF030: fast normalise of a CVec4 (rsqrtss estimate), returning the inverse length. Like
// net_018 this is a core maths helper, not online code: the out-of-line copy of a header inline
// used by the camera/audio code (0x146669, 0x14706E, 0x149EDD, ...), with the vector in EAX.
//
// MERGE: becomes `float CVec4::NormaliseFast()` in include/core/vec4.h (after Normalise); this
// file then only keeps a HEADER_INLINE marker.
#include "core/vec4.h"

// FUNCTION: 0x000FF030
float NormaliseFast(CVec4 *p)
{
    __m128 v = p->v;
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    p->v = _mm_mul_ps(v, len);
    float r;
    _mm_store_ss(&r, len);
    return r;
}
