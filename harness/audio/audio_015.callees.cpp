// Stand-ins for the callees of src/audio/audio_015.cpp's targets that live in code not yet
// matched (other functions of the same TU). Each has the original's convention (convprobe) and
// its own globals so ICF cannot fold them.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/trackaudio.h"

static void (*volatile g_fp)();
volatile int g_cs1, g_cs2, g_cs3, g_cs4, g_cs5, g_cs6, g_cs7;

// this=EAX, three stack dwords, ret 0xC.
void CTrackAudio::Func_14D5F0(const CVec4 *pos, float t, int zero)
{
    CONV_STACK(pos); CONV_STACK(t); CONV_STACK(zero);
    g_cs1 = m_randA;
    g_fp();
    g_cs1 = (int)pos + (int)t + zero;
}
void CTrackAudio::Func_14DB50(const CVec4 *pos, void *x, int zero)
{
    CONV_STACK(pos); CONV_STACK(x); CONV_STACK(zero);
    g_cs2 = m_randA;
    g_fp();
    g_cs2 = (int)pos + (int)x + zero;
}
void CTrackAudio::Func_14D8A0(const CVec4 *pos, void *x, int zero)
{
    CONV_STACK(pos); CONV_STACK(x); CONV_STACK(zero);
    g_cs3 = m_randB;
    g_fp();
    g_cs3 = (int)pos + (int)x + zero;
}
volatile float g_csf;
static const CVec4 *volatile g_csp;
static void __fastcall EdxSink(int a, const CVec4 *p) { g_cs7 = a; g_csp = p; g_fp(); }
PIN_FUNC(EdxSink);
// this=EAX, pos=EDX, t=XMM0.
void CTrackAudio::Func_14EB00(const CVec4 *pos, float t)
{
    g_csf = t * 2.0f;
    g_cs4 = m_randA;
    EdxSink(m_randB, pos);
    g_fp();
}
// this=EAX, pos=EBX, t=XMM0.
void CTrackAudio::Func_14FC80(const CVec4 *pos, float t)
{
    g_csf = t * 2.0f;
    g_cs5 = m_randA;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_cs5 += i + j; }
    g_csf = pos->x + pos->y;
}
void CTrackAudio::Func_14FE60(const CVec4 *pos, float t)
{
    g_csf = t * 3.0f;
    g_cs6 = m_randB;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_cs6 += i + j; }
    g_csf = pos->x + pos->y;
}
// this=EAX, pos=EBX, t=XMM0, flag on the stack, ret 4.
void CTrackAudio::Func_150040(const CVec4 *pos, float t, bool flag)
{
    CONV_STACK(flag);
    g_csf = t * 2.0f;
    g_cs5 = m_randA;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_cs5 += i + j; }
    g_csf = pos->x + pos->y + flag;
}
void CTrackAudio::Func_150260(const CVec4 *pos, float t, bool flag)
{
    CONV_STACK(flag);
    g_csf = t * 3.0f;
    g_cs6 = m_randB;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_cs6 += i + j; }
    g_csf = pos->x + pos->y + flag;
}

// ---- r1_audio: the crash streams, the voice pool, RenderWare audio, the clock and the race state.
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "debug/entitymgr.h"

float g_worldTime;
float g_frameTime;
CRaceState g_raceState;
void *volatile harness_escape_ra[] = {&g_worldTime, &g_raceState};

// 0x1CC010: this=EAX, the voice on the stack, ret 4.
void CVoicePool::Release(CStreamVoice *voice)
{
    CONV_STACK(voice);
    g_cs1 = m_pad[0];
    g_fp();
    g_cs1 = (int)voice;
}

// 0x1CB900 and 0x1CBA60: this=ESI (used twice after calls, never written).
void CStreamVoice::Func_1CB900()
{
    g_cs2 = (int)pad000[0];
    g_fp();
    g_cs2 = handle + state;
    g_fp();
    g_cs2 = m_196 + m_195;
}
void CStreamVoice::Func_1CBA60()
{
    g_cs3 = (int)pad000[1];
    g_fp();
    g_cs3 = handle - state;
    g_fp();
    g_cs3 = m_196 - m_195;
}
// 0x1CBCA0: this=EDI, a=ECX (a shift count here), four stack floats, ret 0x10.
void CStreamVoice::Func_1CBCA0(int a, float b, float c, float d, float e)
{
    CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e);
    int n = g_cs4 << a;
    g_fp();
    g_csf = b + c;
    g_fp();
    g_cs4 = handle + state + n;
    g_csf = d + e;
    g_fp();
    g_cs4 = m_196 + n;
}
// 0x1F9310 / 0x1F93C0: RenderWare audio, cdecl outside LTCG.
extern "C" void RwStreamCmd_1F9310(int handle, int arg) { g_cs5 = handle + arg; g_fp(); }
extern "C" void RwStreamSetState(int handle, int state) { g_cs6 = handle - state; g_fp(); g_cs6 = 5; }
PIN_FUNC(RwStreamCmd_1F9310);
PIN_FUNC(RwStreamSetState);

// 0xFF0E0: a=EAX, b=ECX, result in XMM0 (a leaf; the real body, kept out of line).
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

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL), as in harness/audio/audio_016.drv.cpp.
#include "game/raceobj.h"
CRaceObj g_race;
void *volatile harness_escape_race[] = {&g_race};
int (*volatile g_replayModeSlot)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    if (g_replayModeSlot(m) == 4)
        return true;
    if (g_replayModeSlot(m) == 5)
        return true;
    return false;
}

// ---- r1_audio: CTrackAudio::Update's callees.
int g_clockState;
void *volatile harness_escape_clock[] = {&g_clockState};
volatile int g_cs8, g_cs9, g_cs10, g_cs11, g_cs12, g_cs13;

// this=ESI (used twice after a call, never written).
void CTrackAudio::Func_151990() { g_cs8 = m_randA; g_fp(); g_cs8 = m_randB; g_fp(); g_cs8 = At<int>(0x84C) + m_randA; }
void CTrackAudio::Func_151B70() { g_cs9 = m_randA; g_fp(); g_cs9 = m_randB; g_fp(); g_cs9 = At<int>(0x84C) - m_randA; }
void CTrackAudio::Func_151D30() { g_cs10 = m_randA; g_fp(); g_cs10 = m_randB; g_fp(); g_cs10 = At<int>(0x84C) * m_randA; }
// 0x1520D0 (CTrackAudio::UpdateCarAlarms): this=ESI.
void CTrackAudio::UpdateCarAlarms() { g_cs11 = m_numAlarms; g_fp(); g_cs11 = m_alarmTick; g_fp(); g_cs11 = m_randA + m_numAlarms; }
// this on the stack, ret 4.
void CTrackAudio::Func_150670() { CONV_STACK_THIS(); g_cs12 = m_randA; g_fp(); g_cs12 = m_randB; }
void CTrackAudio::Func_150B90() { CONV_STACK_THIS(); g_cs13 = m_randB; g_fp(); g_cs13 = m_randA; }
// this and the flag on the stack, ret 8.
void CTrackAudio::Func_150E80(bool active) { CONV_STACK_THIS(); CONV_STACK(active); g_cs13 = active; g_fp(); g_cs13 = m_randA; }
// 0x152290: this=ECX, up=AL.
#include "audio/layeredloop.h"
void CLayeredLoop::Update(bool up)
{
    g_cs9 = up;
    m_fade += 0.1f;
    g_fp();
    m_value = m_fade;
}

// 0x14E510: pos=EAX, idx=ECX (shift count), this/one/f on the stack, ret 0xC.
void CTrackAudio::Func_14E510(int idx, const CVec4 *pos, int one, float f)
{
    CONV_STACK_THIS(); CONV_STACK(one); CONV_STACK(f);
    g_csp = pos;
    g_cs4 = 1 << idx;
    g_fp();
    g_cs5 = one + (int)f + m_randA;
}
// 0x14E7D0: this and t on the stack (ret 8), cue=ESI, pos=EDI (each used twice after a call).
void CTrackAudio::Func_14E7D0(const CVec4 *pos, const CTrackCue *cue, float t)
{
    CONV_STACK_THIS(); CONV_STACK(t);
    g_fp();
    g_csf = pos->x + cue->m_t;
    g_fp();
    g_csf = pos->y + cue->m_pos.x + t;
}
// 0x150480: this=EAX, pos=EDX, t=XMM0, flag on the stack, ret 4.
void CTrackAudio::Func_150480(const CVec4 *pos, float t, int flag)
{
    CONV_STACK(flag);
    g_csf = t * 4.0f;
    g_cs6 = m_randA;
    EdxSink(m_randB, pos);
    g_fp();
    g_cs7 = flag;
}
