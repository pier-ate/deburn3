// Stand-ins for the callees of src/audio/trackaudio.cpp's targets that live in code not yet
// matched (other functions of the same TU). Each has the original's convention (convprobe) and
// its own globals so ICF cannot fold them.
#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/trackaudio.h"
#include "core/maths.h"

static void (*volatile g_fp)();
volatile int g_cs1, g_cs2, g_cs3, g_cs4, g_cs5, g_cs6, g_cs7;

// 0x14D5F0 is defined in src/audio/trackaudio.cpp (physics/partdamage's stand-in: harness/physics/partdamage.standins.cpp).
// 0x14DB50 is defined in src/audio/trackaudio.cpp.
// 0x14D8A0 is defined in src/audio/trackaudio.cpp.
volatile float g_csf;
static const CVec4 *volatile g_csp;
static void __fastcall EdxSink(int a, const CVec4 *p) { g_cs7 = a; g_csp = p; g_fp(); }
PIN_FUNC(EdxSink);
// 0x14EB00 is defined in src/audio/trackaudio.cpp (physics/partdamage's stand-in: harness/physics/partdamage.standins.cpp).
// 0x14FC80/0x14FE60 are defined in src/audio/trackaudio.cpp (esc43).
// ---- r1_audio: the crash streams, the voice pool, RenderWare audio, the clock and the race state.
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "world/entitymgr.h"

void *volatile harness_escape_ra[] = {&g_worldTime, &g_raceState};

// 0x1CC010: this=EAX, the voice on the stack, ret 4.
void CVoicePool::Release(CStreamVoice *voice)
{
    CONV_STACK(voice);
    g_cs1 = *(char *)this;
    g_fp();
    g_cs1 = (int)voice;
}

// 0x1CB900 and 0x1CBA60: this=ESI (used twice after calls, never written).
bool CStreamVoice::Close()
{
    g_cs2 = (int)m_path[0];
    g_fp();
    g_cs2 = handle + state;
    g_fp();
    g_cs2 = m_wasPlaying + m_paused;
    return true;
}
void CStreamVoice::ApplyVolume()
{
    g_cs3 = (int)m_path[1];
    g_fp();
    g_cs3 = handle - state;
    g_fp();
    g_cs3 = m_wasPlaying - m_paused;
}
// 0x1CBCA0: this=EDI, a=ECX (a shift count here), four stack floats, ret 0x10.
void CStreamVoice::SetMixLevels(int a, float b, float c, float d, float e)
{
    CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e);
    int n = g_cs4 << a;
    g_fp();
    g_csf = b + c;
    g_fp();
    g_cs4 = handle + state + n;
    g_csf = d + e;
    g_fp();
    g_cs4 = m_wasPlaying + n;
}
// 0x1F9310 / 0x1F93C0: RenderWare audio, cdecl outside LTCG.
extern "C" void RwaStreamSetLooped(int handle, int arg) { g_cs5 = handle + arg; g_fp(); }
extern "C" void RwStreamSetState(int handle, int state) { g_cs6 = handle - state; g_fp(); g_cs6 = 5; }
PIN_FUNC(RwaStreamSetLooped);
PIN_FUNC(RwStreamSetState);

// 0xFF0E0, EAX operand declared last (match_m36); same body and registers as ClampedDot below.
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a)
{
    __m128 sq = _mm_mul_ps(b.v, a.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float d;
    _mm_store_ss(&d, len);
    return ClampF(d, -1.0f, 1.0f);
}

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
    // The game's body expands the hand-asm ClampF (maxss/minss through stack slots, 0xFF12B); the asm also
    // makes this callee opaque to LTCG mod/ref, so callers reload globals after the call (esc32).
    return ClampF(d, -1.0f, 1.0f);
}

// 0x17310 CB3Game::IsCrashMode (this=EAX, ret AL), as in harness/audio/caralarms.drv.cpp.
#include "game/raceobj.h"
CB3Game g_game;
void *volatile harness_escape_race[] = {&g_game};
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsCrashMode()
{
    CStageBase *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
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
#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18
void *volatile harness_escape_clock[] = {&g_clockState};
volatile int g_cs8, g_cs9, g_cs10, g_cs11, g_cs12, g_cs13;

// 0x1520D0 (CTrackAudio::UpdateCarAlarms): this=ESI.
void CTrackAudio::UpdateCarAlarms() { g_cs11 = m_numAlarms; g_fp(); g_cs11 = m_alarmTick; g_fp(); g_cs11 = m_randA + m_numAlarms; }
// this and the flag on the stack, ret 8.
// 0x152290: this=ECX, up=AL.
#include "audio/layeredloop.h"
void CLayeredLoop::Update(bool up)
{
    g_cs9 = up;
    g_cs13 <<= (int)this;             // pins this=ECX (game: mov ecx,esi at Update's call)
    extern const float g_k3A69C4;     // 0x3A69C4 object (core/rdataconst.h; defined in trackaudio.drv.cpp)
    m_fade += g_k3A69C4;
    m_value = m_fade;
    g_fp();
}

// 0x14E510 is defined in src/audio/trackaudio.cpp.
// 0x14F690 is defined in src/audio/trackaudio.cpp.
// 0x14F3E0 is defined in src/audio/trackaudio.cpp.

// p157_aud: callees of CCarEntity::PlayWorldContact.
// 0x14F130 is defined in src/audio/trackaudio.cpp.
volatile int g_cs16, g_cs17;
// 0x14EEA0 is defined in src/audio/trackaudio.cpp.

// 0x14A710 is defined in src/audio/trackaudio.cpp.

// p247: 0x1CD0D0 CVoice::SetMixLevels (this=ESI, seven stack arguments, ret 0x1C); not in the soundcore stand-ins.
#include "audio/soundparams.h"
volatile int g_cs18;
void CVoice::SetMixLevels(float a, float b, float c, float d, float e, float f, int flag)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(flag);
    g_fp();
    g_cs18 = m_id + (int)a + (int)b + (int)c + (int)d + (int)e + (int)f + flag;
    g_fp();
    g_cs18 = m_id + flags37;
}

// p266: 0x1CCDA0 CVoice::Stop (this=ESI, used twice after a call).
volatile int g_cs19;
void CVoice::Stop() { g_fp(); g_cs19 = m_id; g_fp(); g_cs19 = m_id + flags37; }
