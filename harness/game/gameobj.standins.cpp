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
#include "cg1/timer/raceclock_real.h"   // esc416: real Update/ApplyRate (game set has no ECX)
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
void CB3World::Update()
{
    CONV_STACK_THIS();
    g_fp();
    g_sinkA = 1;
}

// ---- p79_game stand-ins ----
#include "render/graphicsmgr.h"
#include "race/playerflow.h"
#include "audio/vehicleaudiomgr.h"
#include "core/loadqueue.h"
#include "audio/musicstream.h"

// 0x11080: this=ESI.
void CLoadQueue::Abort() { g_fp(); g_sinkA = *(int *)this; ((int *)this)[1] = 0; }
// 0x2EE70: this=ESI; clobbers EBX (the game's version).
void CGraphicsManager::Func_2EE70() { g_fp(); g_sinkA = *(int *)this; ((int *)this)[1] = 1; }
// 0x155C00: this=ESI.
void CMusicStream::Stop() { g_fp(); g_sinkA = *(int *)this; ((int *)this)[1] = 2; }
// 0x1CA620: this on the stack, ret 4.
void CSoundMgr::Func_1CA620() { CONV_STACK_THIS(); g_fp(); g_sinkA = 3; }
// 0x1CA680: this=ECX (CAudioMgrBase's own virtual slot 0, esc56: no pin needed).
void CAudioMgrBase::Pause() { g_fp(); g_sinkA = *(int *)this; }
void CSoundMgr::DisableEffects() { g_fp(); g_sinkA = 4; }
void CSoundMgr::Slot1() { g_fp(); g_sinkA = 5; }   // 0x135710 this=ECX; esc356: `(int)this + 5` gives ECX (SAME), 0x16EF0 28 neutral
// 0x1AABD0: this=ESI.
void EntityMgr_ResetEffects(CB3World *mgr) { g_fp(); g_sinkA = *(int *)mgr; ((int *)mgr)[1] = 6; }
// 0xFCB30: this on the stack, ret 4.
void CNetSession::Func_FCB30() { CONV_STACK_THIS(); g_fp(); g_sinkA = 7; }
// 0x13EF40: this=EAX; changes EBP in the game.
// esc91: `this` used only before the call (a use after it keeps this in ESI in the caller).
void CVehicleAudioMgr::Func_13EF40() { g_sinkA = *(int *)this; g_fp(); }
// 0x1B41F0: this=ECX.
void CStateMachine::Shutdown() { g_fp(); g_sinkA = *(int *)this; }
// 0x167940: this=ESI, dt on the stack, ret 4.
void CPlayerFlow::Tick(float dt)
{
    CONV_STACK(dt);
    if (!((char *)this)[0xC44])
        return;
    g_fp();
    g_sinkA = (int)dt + *(int *)this;
}
// 0x167BE0: virtual slot 1 (called through the object's vtable).
void CPlayerFlow::Shutdown() { g_fp(); g_sinkA = 9; }
// 0x1B57A0: this=EDI, on=AL.
struct CFeedback { virtual void V0(); virtual void V1(); virtual void Enable(bool on); };
void CInput::SetRumbleEnabled(bool on)
{
    CFeedback **fb = (CFeedback **)active;
    if (on == rumbleEnabled)
        return;
    rumbleEnabled = on;
    for (int i = 0; i < 4; i++) {
        if (fb[i])
            fb[i]->Enable(rumbleEnabled);
    }
}
// 0x1CFF7A: import thunk (xboxkrnl #171), stdcall.
extern "C" void __stdcall MmFreeContiguousMemory(void *p) { g_sinkA = (int)p; g_fp(); }
PIN_FUNC(MmFreeContiguousMemory);
// XDK DSOUND (non-LTCG).
extern "C" HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM s, DWORD p)
{ g_sinkA = p + 1; g_fp(); return (HRESULT)s + 4; }
PIN_FUNC(IDirectSoundStream_Pause);
