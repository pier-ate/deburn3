// Stand-ins for the state-machine callees of src/app/feloadtask.cpp (copied from
// harness/race/replaycamerastate.statemachine.cpp minus SetState): FindState this=EBX, ret 8.
#include "cg1/statemachine.h"
#include "common/conv.h"

CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}

static void (*volatile g_fp)();
volatile int g_smSink;
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_smSink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_smSink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_smSink = b * 3; g_fp(); }
