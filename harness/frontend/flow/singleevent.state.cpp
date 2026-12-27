// SetState/FindState stand-ins (copy of noticechoice.state.cpp; SetState is W for the provider count).
// Stand-ins for the state-machine helpers flow/noticechoice calls, shaped like the originals so that
// LTCG gives them the same conventions (they live in other TUs in the game).
#include "frontend/flow.h"
#include "common/conv.h"
#include "common/align.h"

// 0x1B4260: this in EBX, id on the stack (ret 8).
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++)
        if (e->m_id == id)
            return (CState *)((char *)this + e->m_offset);
    return 0;
}

// 0x146E0: sm and id on the stack (ret 0xC), arg in EDI.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    ALIGN_NEED();
    CStateMachine *sm = this;
    CState *s = sm->FindState(id);
    if (sm->m_current != s) {
        sm->OnLeave(s, arg);
        CState *old = sm->m_current;
        sm->m_current = s;
        if (sm->m_clock) {
            sm->m_enterTime = sm->m_clock->m_time;
            if (s)
                s->m_enterTime = sm->m_clock->m_time;
        }
        sm->OnEnter(old, arg);
    }
}
