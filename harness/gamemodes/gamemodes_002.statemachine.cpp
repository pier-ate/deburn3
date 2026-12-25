// Stand-ins with the register usage of the real callees, so LTCG picks the same conventions.
#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "common/conv.h"

struct CFrontEndRequest { int m_data[8]; };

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

// 0x61FC0 (1178 bytes, stack argument, ret 4). Only the convention matters here.
// Taking the parameter's address keeps it on the stack (ltcg-matching.md, case 08).
const void **g_feLast;
void __stdcall Func_61FC0(const void *request)
{
    g_feLast = &request;
}

// More call sites, as in the game (0x61FC0 has 8 callers, 0x146E0 has 117).
CFrontEndRequest g_feReq[3];
extern class CMenuFlow g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170
extern "C" __declspec(dllexport) void HarnessExtraCallers(int i)
{
    Func_61FC0(&g_feReq[0]);
    g_frontEndFlow.SetState(0x1234567812345678ui64, 0);
    if (i)
        Func_61FC0(&g_feReq[1]);
    g_frontEndFlow.SetState(0x1234567812345679ui64, i);
    Func_61FC0(&g_feReq[2]);
    g_frontEndFlow.SetState(0x123456781234567Aui64, 1);
}
