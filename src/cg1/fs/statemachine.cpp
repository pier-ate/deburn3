// State-machine owner base methods (F03 / I07), config/tu_split.csv tu 526.
// The table's first function 0x1B4160 is slot 5 of the file device 0x3AAD84 and belongs to the
// previous TU (fs_001.cpp); 0x1B4310 is the save-device manager reset and lives in savedevice.cpp.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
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
