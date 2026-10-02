// Stand-ins for the callees of src/game/gameobj.cpp that live in other TUs, shaped to the game's
// conventions (see docs/research/ltcg-conventions.md).
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "cg1/frametimer.h"
#include "cg1/raceclock.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sinkA;

// RW audio side: cdecl, outside LTCG.
extern "C" void AudioBeginFrame() { g_fp(); g_sinkA = 1; }
extern "C" void AudioEndFrame() { g_fp(); g_sinkA = 2; }
PIN_FUNC(AudioBeginFrame);
PIN_FUNC(AudioEndFrame);

// 0x1CA530: this=EAX (moved to a callee-saved register), four stack floats, ret 0x10.
static volatile int g_loop;
void CSoundMgr::UpdateEngine(float a, float b, float c, float d)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    g_sinkA = m_surround;
    g_fp();
    g_sinkA = (int)m_effects + (int)a + (int)b;
    g_fp();
    g_sinkA = (int)m_effects + (int)c + (int)d + m_sfxVolume;
    for (int i = g_loop; i != 0; i = g_loop + i)
        g_fp();
}

// 0x1B5880: this=ESI, two stack floats, ret 8.
void CFrameTimer::Init(float stepMs, float maxBehindMs)
{
    CONV_STACK(stepMs);
    CONV_STACK(maxBehindMs);
    g_fp();
    m_stepTicks = (__int64)stepMs;
    m_maxBehind = (__int64)maxBehindMs;
    m_pending = -1;
    m_bonusFrames = 0;
}

// 0x1B5AC0: this=ECX.
void CRaceClock::Update() { g_fp(); g_sinkA = m_ticks; }
typedef void (CRaceClock::*PFN_CRaceClock_Update)();
PIN_METHOD(CRaceClock, Update, PFN_CRaceClock_Update);

// 0xFC710 / 0xFC990: this=ESI. FC710 holds a surviving 8-aligned local (like the game's session
// code), which keeps its callers' stacks aligned (docs/research/wave4-frontend-online.md).
static CVec2 *volatile g_alignedPtr;
void CNetSession::Func_FC710() { CVec2 v(1.0f, 2.0f); g_alignedPtr = &v; g_fp(); g_sinkA = *(int *)this; ((char *)this)[4] = 1; }
void CNetSession::Func_FC990() { g_fp(); g_sinkA = *(int *)this; ((char *)this)[8] = 1; }

// 0x636D0: this=ESI.
void CFeObject::Func_636D0() { g_fp(); g_sinkA = (int)m_screen; ((char *)this)[4] = 1; }

// 0x1AA720: this on the stack, ret 4.
void CEntityMgr::Func_1AA720()
{
    CONV_STACK_THIS();
    g_fp();
    g_sinkA = 1;
}
