// Stand-ins for the state-machine owner callees (copied from harness/gamemodes/gamemodes_002.
// statemachine.cpp): SetState 0x146E0 keeps `this` and the id on the stack, arg in EDI, ret 0xC.
#include "cg1/statemachine.h"
#include "common/conv.h"

// 0x1B4260: walk the { id, offset } table; this in EBX, callee-pop.
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}

// 0x146E0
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

static void (*volatile g_fp)();
volatile int g_smSink;
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_smSink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_smSink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_smSink = b * 3; g_fp(); }

// 0x36220 (this=ESI, bit=ECX): the matched body of src/render/streaks.cpp.
#include "race/playerflow.h"
bool CB3PlayerCameraManager::TestFlag(int bit) const
{
    return (m_flags & ((unsigned __int64)1 << bit)) != 0;
}
