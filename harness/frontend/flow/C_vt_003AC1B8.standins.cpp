// Stand-ins for the callees of C_vt_003AC1B8::OnMessage (0x66490), shaped like the originals so that LTCG
// gives them the game's conventions: SetState (0x146E0: sm and id on the stack, arg in EDI, ret 0xC),
// CInput::ReleasePlayer (0x219C0: this=EDI, player=BL), CEventRequest::Start (this=EAX),
// CEventCars::PickRandomCars (0x5FFD0: this=ESI, class on the stack). Plus the data it reads.
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include "frontend/eventcars.h"
#include "game/input.h"
#include "game/raceobj.h"
#include "common/conv.h"

static void (*volatile g_c1b8Clob)();
static volatile int g_c1b8Sink[16];

CB3Game g_game;                         // 0x004A71A0
bool g_fe_463C63;                       // 0x00463C63 (g_eventRequest+0x173)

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

// 0x219C0: this=EDI, player=BL (shaped like the real body, profile_003.cpp).
void CInput::ReleasePlayer(char player)
{
    int p = player;
    stop[p] = true;
    if (m_b3b[p] && g_c1b8Sink[12]) {
        int pad = padOfPlayer[p];
        g_c1b8Clob();
        g_c1b8Sink[13] = pad + (int)this;
        g_c1b8Clob();
        g_c1b8Sink[14] = pad + p;
    }
    m_b3b[p] = 0;
    padOfPlayer[p] = player;
}

// this=EAX.
void CEventRequest::Start() { g_c1b8Sink[4] = (int)this; g_c1b8Clob(); }

// 0x5FFD0: this=ESI (lives across its calls), class on the stack.
void CEventCars::PickRandomCars(int carClass)
{
    CONV_STACK(carClass);
    g_c1b8Clob();
    g_c1b8Sink[5] = (int)this + carClass;
    g_c1b8Clob();
    g_c1b8Sink[6] = (int)this;
}
