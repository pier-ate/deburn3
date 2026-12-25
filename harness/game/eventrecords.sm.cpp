// Stand-ins for savegame.cpp: SetState (0x146E0, this and id on the stack, arg in EDI, ret 0xC),
// CStateMachine::Update (0x15570) and the matched cg1 base methods (FindState 0x1B4260, ...).
#define OWN_g_crashSetup1P            // (b6x) config/inobject_keep.txt
#define OWN_g_eventList
#define OWN_g_onlineSetup
#define OWN_g_raceOver
#include "cg1/statemachine.h"
#include "common/conv.h"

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

// g_menuFlow: plain storage under the CMenuFlow symbol (only its CStateMachine part is used).
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCMenuFlow@@A=?g_menuFlowStorage@@3PADA")
