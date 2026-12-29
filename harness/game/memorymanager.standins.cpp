// Stand-ins for memorymanager.cpp: SetState (0x146E0, this and id on the stack, arg in EDI, ret 0xC),
// the flow owners, the CStateMachine virtuals and the status table's own virtuals.
#include "cg1/statemachine.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();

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

void CStateMachine::Update() { g_fp(); }        // 0x15570

#include "../../src/cg1/fs/statemachine.cpp"

CStateMachine g_memCardMaster;               // 0x3F9BA0
CStateMachine g_memCardSlave;         // 0x3F9A30

// g_menuFlow: plain storage under the CB3MenuFlowFSM symbol (only its CStateMachine part is used).
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCB3MenuFlowFSM@@A=?g_menuFlowStorage@@3PADA")
