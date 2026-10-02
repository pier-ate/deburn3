// Header inlines on CStateMachine used by the game modules (savegame.cpp, eventrecords.cpp).
// MERGE ITEM: both belong in include/cg1/statemachine.h (not owned here). track/series.h's
// FlowSetState is the same function as ChangeState.
#ifndef GAME_FLOWSTATE_H
#define GAME_FLOWSTATE_H

#include "cg1/statemachine.h"

// The id of a flow's current state (0x6D6123044330FCCF when there is none). StartLoad and
// StartDelete inline it; its out-of-line copy (0x182E0) heads savegame.cpp.
inline CgsID CurrentStateId(const CStateMachine *sm)
{
    if (sm->m_current == 0)
        return 0x6D6123044330FCCFui64;
    return sm->m_current->m_id;
}

// CStateMachine::SetState (0x146E0) as an inline: the owner's virtuals are still called through
// its vtable.
inline void ChangeState(CStateMachine *sm, CgsID id, int arg)
{
    CState *next = sm->FindState(id);
    if (sm->m_current != next) {
        sm->OnLeave(next, arg);
        CState *prev = sm->m_current;
        sm->m_current = next;
        if (sm->m_clock) {
            sm->m_enterTime = sm->m_clock->m_time;
            if (next)
                next->m_enterTime = sm->m_clock->m_time;
        }
        sm->OnEnter(prev, arg);
    }
}

#endif
