// Float clamp used by the audio code. TODO(merge): belongs in core/maths.h next to MinF/MaxF
// (src/ai/C_vt_003A964C.cpp has the same helper).
#ifndef AUDIO_AUDIOMATH_H
#define AUDIO_AUDIOMATH_H

// x clamped to [lo, hi] (SSE inline asm, operands through stack slots like MinF/MaxF): 0x135740,
// 0x152400.
inline float ClampF(float x, float lo, float hi)
{
    float r;
    __asm movss xmm0, x
    __asm maxss xmm0, lo
    __asm minss xmm0, hi
    __asm movss r, xmm0
    return r;
}

#endif
