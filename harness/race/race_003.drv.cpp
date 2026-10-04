// Harness driver for src/race/race_003.cpp.
#include "race/playerflow.h"
#include "common/pin.h"
#include "common/conv.h"
#include "game/racers.h"
#include "vehicle/entitytable.h"
#include "race/flowrecord.h"
#include "app/racetask.h"

// g_playerFlows holds polymorphic objects: define raw storage so LTCG can't devirtualise the calls.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
CRaceState g_raceState;
CEntitySlot g_entitySlots[32];
static void (*volatile g_fp)();
volatile int g_sink;

bool FlowsPaused();
int NoFlowActive();

static volatile float g_fret;
float g_raceFrameTime;
bool  g_camFlag1, g_camFlag2;
// 0x15D090: this and two more on the stack (ret 0xC), mode in EAX, i170 in ECX, f168 in XMM0.
void CFlowTimer::Start(int mode, int i170, float f168, int i174, int i180)
{
    CONV_STACK_THIS();
    CONV_STACK(i174); CONV_STACK(i180);
    this->mode = mode;
    this->i170 = i170;
    this->f168 = f168;
    this->i174 = i174;
    g_fp();
    g_sink = i180 + i174;
}
// Another owner that overrides Notify, so LTCG can't devirtualise the calls through CStateMachine.
struct CDummyOwner : CStateMachine
{
    virtual void Notify(int a, int b) { g_sink = a * b; g_fp(); }
};
CDummyOwner g_dummyOwner;
void CPlayerFlow::Init(int c, const CStateEntry *, CStateClock *) { g_sink = c; g_fp(); }   // 0x15560 (game/gameobj.cpp)
CPlayerFlow g_flowDummy;   // keeps the vtable (and Shutdown) alive
struct CModeObject { char pad[4]; };
CModeObject *g_activeMode;
CModeObject  g_splitMode;
int g_score0, g_score1;
struct CSplitView
{
    char  pad[0x10];
    void Apply(int lead);
};
CSplitView g_splitView;
void NotifyLeader();
// 0x2F380: this=EDI (live across two calls), lead on the stack, ret 4.
void CSplitView::Apply(int lead)
{
    CONV_STACK(lead);
    g_fp();
    g_sink = pad[0] + lead;
    g_fp();
    g_sink = pad[1] + lead;
}
// 0x15D6C0: this=ECX, result in XMM0.
static int g_shift;
float CFlowTimer::Elapsed()
{
    g_shift = 1 << (int)this;   // pins `this` to ECX (shift count)
    switch (mode) {
    case 0:  return *(float *)(owner + 0xC28) - f164;
    case 1:  return *(float *)(owner + 0xC2C) - f164;
    case 2:  return f16C - f164;
    default: return g_fret - f164;
    }
}

// 0x1B4260: this in EBX, callee-pop.
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}
// 0x1B41F0 CStateMachine::Shutdown (virtual, this in ECX): stand-in.
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_sink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_sink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_sink = b * 3; g_fp(); }

class C_vt_003A94F8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;
};
C_vt_003A94F8 g_stateDummy;
int g_47A134, g_47A110, g_47A12C;  // g_47A100: defined in src/race/race_003.cpp (tools/datadefs.py)  // g_47A10C: defined in src/race/race_003.cpp (tools/datadefs.py)  // g_47A0D4: defined in src/race/race_003.cpp (tools/datadefs.py)
extern const CStateEntry g_flowStateTable[1];
const CStateEntry g_flowStateTable[1] = { { 0x828A38A1ui64, 0 } };
CEntityMgr g_entityMgr;
class C_vt_003AA0D8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_prevId;
};
C_vt_003AA0D8 g_stateDummy3;
CState *volatile g_stateDummy3Ptr = &g_stateDummy3;
// 0x146E0 CStateMachine::SetState (this and the id on the stack, arg in EDI, ret 0xC).
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    CState *next = FindState(id);
    if (m_current == next)
        return;
    OnLeave(next, arg);
    CState *prev = m_current;
    m_current = next;
    if (m_clock) {
        m_enterTime = m_clock->m_time;
        if (next)
            next->m_enterTime = m_clock->m_time;
    }
    OnEnter(prev, arg);
}
// 0x165460: this=EAX, flow=ECX (matched in race_001).
void CFlowPartState::Init(CPlayerFlow *flow)
{
    g_sink = (int)this;
    g_sink = (int)flow;
    g_fp();
}
extern "C" __declspec(dllexport) void HarnessEntry(CPlayerFlow *flow, int idx)
{
    g_stateDummy.OnMessage(idx, (int)flow, idx + 1, idx + 2);
    g_stateDummy3Ptr->OnMessage(idx, (int)flow, idx + 1, idx + 2);
    flow->Setup(idx);
    NotifyLeader();
    flow->m_camera.Start();
    flow->m_camera.Update();
    ((CFlowCameraTrack *)&flow->m_camera)->Advance();
    g_sink = flow->CanContinue();
    g_fret = flow->ProgressPercent();
    flow->Shutdown();
    // 0x15b7d0 etc.: mov edi, idx; call 0x167c90 (esi = flow)
    flow->LeaveSubState(idx);
    flow->Func_167CE0(idx);
    g_sink = FlowsPaused();
    g_sink = NoFlowActive();
}
