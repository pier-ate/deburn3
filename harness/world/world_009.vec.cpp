// CVec4::NormaliseLength (0x2C0D0), the real body from src/gamemodes/gamemodes_016.cpp, kept out
// of line as in the game (this=EAX, length in XMM0). The asm clobbers model what the game's
// callers assume (0x19DF4A spills its live XMM values across the call).
#include "core/vec4.h"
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
    __asm xorps xmm4, xmm4      // the game's callers treat the call as clobbering XMM4-7
    __asm xorps xmm5, xmm5
    __asm xorps xmm6, xmm6
    __asm xorps xmm7, xmm7
    return length;
}
