// CStateMachine, a set of states of which one is current (cg1/statemachine.h explains it). Two of its functions stand elsewhere:
// Update (0x15570) in game/gameobj.cpp and SetState (0x146E0) in app/setstate.cpp.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include "cg1/statemachine.h"

// FUNCTION: 0x001b4170
// Binds the owner to its state table and sends STATEMSG_INIT to every state.
void CStateMachine::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    m_context   = context;
    m_table     = table;
    m_clock     = clock;
    m_current   = 0;
    m_enterTime = -1.0f;

    for (const CStateEntry *e = table; e->m_id != 0; e++) {
        CState *state = reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
        state->m_id        = e->m_id;
        state->m_enterTime = -1.0f;
        state->OnMessage(STATEMSG_INIT, m_context, 0, 0);
    }
}

// FUNCTION: 0x001b41f0
void CStateMachine::Shutdown()
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        CState *state = reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
        state->OnMessage(STATEMSG_SHUTDOWN, m_context, 0, 0);
    }
}

// FUNCTION: 0x001b4230
void CStateMachine::Notify(int a, int b)
{
    if (m_current)
        m_current->OnMessage(STATEMSG_NOTIFY, m_context, a, b);
}

// FUNCTION: 0x001b4260
// The state with that id, 0 if the table has none.
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}

// FUNCTION: 0x001b42b0
void CStateMachine::OnLeave(CState *next, int arg)
{
    if (m_current)
        m_current->OnMessage(STATEMSG_LEAVE, m_context, reinterpret_cast<int>(next), arg);
}

// FUNCTION: 0x001b42e0
void CStateMachine::OnEnter(CState *prev, int arg)
{
    if (m_current)
        m_current->OnMessage(STATEMSG_ENTER, m_context, reinterpret_cast<int>(prev), arg);
}
