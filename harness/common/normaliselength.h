// Harness stand-in for CVec4::NormaliseLength (0x2C0D0), shared by the side files of its callers'
// TUs (esc175). this=EAX, length in XMM0.
//
// 0x2C0D0 behaves as the out-of-line COMDAT copy of a header inline: none of its 54 call sites keeps
// any XMM register live across the call (build/agent_esc175/livexmm.py; a plain LTCG callee such as
// 0x194380 has callers keeping XMM4/XMM5 across), although the body only writes XMM0-3, ECX and EDX.
// So, as with Lerp 0x340E0 (esc172) and the esc174 stand-ins, the copy here is a COMDAT
// (`inline __declspec(noinline)`) with the original's body (src/gamemodes/gamemodes_016.cpp), which
// gives the callers the full clobber set and LTCG's register convention. HarnessEmitNormaliseLength
// has external linkage so the front end emits the COMDAT in this module.
#ifndef HARNESS_NORMALISELENGTH_H
#define HARNESS_NORMALISELENGTH_H

#include "core/vec4.h"

inline __declspec(noinline) float CVec4::NormaliseLength()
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

float HarnessEmitNormaliseLength(CVec4 &v) { return v.NormaliseLength(); }

#endif
