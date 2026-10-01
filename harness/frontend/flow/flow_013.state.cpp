// Stand-ins for the state-machine helpers flow_013 calls, shaped like the originals so that
// LTCG gives them the same conventions (they live in other TUs in the game).
#include "frontend/flow.h"

// 0x1B4260: this in EBX, id on the stack (ret 8).
CState *CStateMachine::FindState(unsigned __int64 id)
{
    for (const CStateEntry *e = m_states; e->id != 0; e++)
        if (e->id == id)
            return (CState *)((char *)this + e->offset);
    return 0;
}

// 0x146E0: sm and id on the stack (ret 0xC), arg in EDI.
void CStateMachine::ChangeState(unsigned __int64 id, int arg)
{
    CStateMachine *sm = this;
    CState *s = sm->FindState(id);
    if (sm->m_current != s) {
        sm->Enter(s, arg);
        CState *old = sm->m_current;
        sm->m_current = s;
        if (sm->m_clock) {
            sm->m_14 = sm->m_clock->time;
            if (s)
                s->m_10 = sm->m_clock->time;
        }
        sm->Leave(old, arg);
    }
}
