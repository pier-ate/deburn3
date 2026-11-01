// Stand-ins for HandlePeerList (0xFDE90) and the join handler (0xFDBA0): the front-end flow state
// machine (real SetState), the front-end globals and the race/mode objects.
#include "common/pin.h"
#include "common/conv.h"
#include "net/netsession_min.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "game/raceobj.h"

static void (*volatile g_fp)();
volatile int g_peersSink;

CgsID g_raceMusicId;
void *g_feCurrentScreen;
CFeFade g_feFade;
CB3Game g_game;
CB3FrontEnd g_frontEnd;
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
// esc312: re-escaped g_feCurrentScreen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_peersEscape[] = { &g_game, &g_frontEnd, &g_menuFlowStorage, &g_feFade, &g_feCurrentScreen };

void CFeFade::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_fp(); }                 // this=EAX
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}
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
void CStateMachine::Init(int, const CStateEntry *, CStateClock *) { g_fp(); }
void CStateMachine::Shutdown() { g_fp(); g_fp(); }
void CStateMachine::Update() { g_fp(); g_fp(); g_fp(); }
void CStateMachine::Notify(int a, int b) { g_peersSink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_peersSink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_peersSink = b * 3; g_fp(); }
