// Callees of 0x149DB0 (EngineListenerResponse): CVec4::NormaliseFast 0xFF030 (the net_019 source, LTCG inlines
// it as in the game), ClampedDot 0xFF0E0 (kept out of line) and CSoundCurve::EvalPitch 0x1432A0 (this=EDX).
#include "../../src/net/net_019.cpp"
#include "common/conv.h"
#include "audio/audio014.h"
#include "audio/trackaudio.h"

static void (*volatile g_dpFp)();
volatile float g_dpSink;

__declspec(noinline) float ClampedDot(const CVec4 &a, const CVec4 &b)
{
    __m128 sq = _mm_mul_ps(a.v, b.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float d;
    _mm_store_ss(&d, len);
    float lo = -1.0f, hi = 1.0f;
    if (d < lo)
        d = lo;
    if (d > hi)
        d = hi;
    return d;
}

// 0x1432A0: this=EDX, a=XMM0, b on the stack, ret 4.
float CSoundCurve::EvalPitch(float a, float b)
{
    CONV_STACK(b);
    float r = a * m_0c;
    g_dpFp();
    return r + b + m_08;
}
