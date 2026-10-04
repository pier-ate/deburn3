// Stand-ins for C_vt_003AD188::Reset (0x13FA60): the race globals, 0x17310 and the class's slot 0.
#include "audio/listener.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "gamemodes/gamemode.h"

CRaceState g_raceState;
CPlayerFlow g_playerFlows[2];
void *volatile harness_escape_listener[] = {&g_raceState, &g_playerFlows};
static void (*volatile g_lsFp)();
volatile int g_lsSink;
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_lsFp(); }
void CStateMachine::Shutdown() { g_lsFp(); g_lsFp(); }
void CStateMachine::Update() { g_lsFp(); g_lsFp(); g_lsFp(); }
void CStateMachine::Notify(int a, int b) { g_lsSink = a + b; g_lsFp(); }
void CStateMachine::OnLeave(CState *, int b) { g_lsSink = b; g_lsFp(); g_lsFp(); }
void CStateMachine::OnEnter(CState *, int b) { g_lsSink = b * 3; g_lsFp(); }
void CPlayerFlow::Shutdown() { g_lsFp(); }     // 0x167BE0 (declared in playerflow.h since W4A)
void CPlayerFlow::Init(int, const CStateEntry *, CStateClock *) { g_lsFp(); }   // 0x15560 (game/gameobj.cpp)

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL): the real shape, mode slots 36/37.
class CReplayModeView
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23();
    virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27();
    virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31();
    virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35();
    virtual int  GetType();
    virtual int  GetSubType();
};
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CReplayModeView *m = (CReplayModeView *)cur->mode;
    if (!m)
        return false;
    if (m->GetType() == 6)
        return true;
    if (m->GetSubType() == 3)
        return true;
    if (m->GetSubType() == 4)
        return true;
    if (m->GetSubType() == 5)
        return true;
    return false;
}

// Slot 0 (0x13FB30, not decompiled yet).
void C_vt_003AD188::Update()
{
    g_lsSink = m_slot;
    g_lsFp();
}

C_vt_003AD188 g_listenerCtl[2];         // 0x00411E80, 0x00411E9C
