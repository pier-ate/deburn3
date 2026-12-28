// Callees of 0x149DB0 (EngineListenerResponse): CVec4::NormaliseFast 0xFF030 (the net/normalisefast source, LTCG inlines
// it as in the game), ClampedDot 0xFF0E0 (kept out of line) and CSoundCurve::EvalPitch 0x1432A0 (this=EDX).
#include "../../src/net/normalisefast.cpp"
#include "common/conv.h"
#include "audio/trafficaudio.h"
#include "audio/trackaudio.h"
#include "core/maths.h"

static void (*volatile g_dpFp)();
volatile float g_dpSink;

__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a)
{
    __m128 sq = _mm_mul_ps(b.v, a.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float d;
    _mm_store_ss(&d, len);
    return ClampF(d, -1.0f, 1.0f);      // the game's 0xFF0E0 expands the hand-asm ClampF (esc32)
}

// CSoundCurve::EvalPitch (0x1432A0) is the real src/audio/trafficaudio.cpp function; its tables:
extern float g_dopplerPointDistances[];  extern float g_pitchCurveGainB[];  extern float g_pitchCurveGainA[];
void *volatile harness_escape_pitch[] = {g_pitchCurveGainA, g_pitchCurveGainB, g_dopplerPointDistances};
