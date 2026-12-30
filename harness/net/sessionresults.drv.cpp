// Harness driver for src/net/sessionresults.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "common/pin.h"
#include "net/netsession.h"
#include "lobby_vstubs.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/buddyclient.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "common/conv.h"
int CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return 3; }

void HandleModeValueDelivered(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandleModeValue(CNetMsgHeader *msg, int unused, CNetSession *session);
bool ConnectionDropped(int unused, CNetSession *session);
void __cdecl VoipShutdown(void *p);
int LobbyLoginErrorTextId(int kind);
int FriendsErrorTextId(int code);
int LobbyErrorTextIdLow(int code);
bool IsGameDataMsgType(int type);

CNetSession g_netSession;
int g_netClock;
volatile int g_sink;
static void (*volatile g_fp)();
// 0xFD660 (this=ESI): clobbers like the real one.
bool CNetSession::IsGameOwner() { g_fp(); g_sink = (int)this; g_fp(); g_sink += (int)this; return g_sink != 0; }

bool (*volatile g_rel)(int) = IsGameDataMsgType;

void CNetPlayer::ClearPendingMessages() { g_fp(); g_sink = id; g_fp(); g_sink += id; }   // this=ESI
void CNetSession::ClearSeenMessages() { g_sink = (int)this; g_fp(); }                 // this=EAX
 // Handlers are registered as callbacks (cdecl, stack arguments); address taken.
void (*volatile g_hStamp)(int, CNetMsgHeader *, CNetSession *) = HandleModeValueDelivered;
void (*volatile g_hValue)(CNetMsgHeader *, int, CNetSession *) = HandleModeValue;
bool (*volatile g_hLeave)(int, CNetSession *) = ConnectionDropped;

// The mode object behind g_session+0x1B8: slots 49 and 50 are callee-pop (ret 8).
struct CFakeMode
{
    void **vtbl;
    void Slot49(int a, int b) { g_sink = a; g_sink = b; }
    void Slot50(int a, int b) { g_sink += a; g_sink += b; }
};
static void *g_fakeVtbl[60];
static CFakeMode g_fakeMode;
static char g_sessionStorage[0x1C8];
static void *volatile g_escape[] = { &g_netSession, &g_session, &g_fakeMode };

// Stand-ins for the leave handler's callees.
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
void CBuddyClient::Destroy() { g_fp(); g_sink = (int)this; g_fp(); g_sink += (int)this; }     // this=ESI
void CNetSession::ClearAllPlayers() { g_fp(); g_sink = m_numPlayers; g_sink = m_localPlayerId; }  // this=ESI
void CFrontEndShared::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_fp(); }                 // this=EAX
void __cdecl VoipShutdown(void *p) { CONV_STACK(p); static const void *volatile s; s = p; g_fp(); }
void CNetPlayer::ResetForGame() { g_fp(); g_sink = id; g_fp(); g_sink += id; }                  // this=ESI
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
void CStateMachine::Notify(int a, int b) { g_sink = a + b; g_fp(); }
void CStateMachine::OnLeave(CState *, int b) { g_sink = b; g_fp(); g_fp(); }
void CStateMachine::OnEnter(CState *, int b) { g_sink = b * 3; g_fp(); }

 __declspec(dllexport) void HarnessEntry(int k)
{
    union { void (CFakeMode::*pm)(int, int); void *p; } u49, u50;
    u49.pm = &CFakeMode::Slot49;
    u50.pm = &CFakeMode::Slot50;
    g_fakeVtbl[49] = u49.p;
    g_fakeVtbl[50] = u50.p;
    g_fakeMode.vtbl = g_fakeVtbl;
    *(void **)(g_sessionStorage + 0x1B8) = &g_fakeMode;
    g_hStamp(0, 0, &g_netSession);
    g_hValue(0, 0, &g_netSession);
    g_sink += g_hLeave(0, &g_netSession);
    g_netSession.ResetForNewEvent();
    g_sink += (int)g_menuFlowStorage;
    if (g_netSession.IsClockStable())
        g_sink++;
    g_netSession.ResetResults();
    g_netSession.StartSendBurst();
    g_netSession.ClearPendingMessages(k != 0);
    g_sink += (int)g_netSession.FindResult(k);
    g_sink += LobbyLoginErrorTextId(k);
    g_sink += FriendsErrorTextId(k);
    g_sink += g_netSession.ErrorTextId(k);
    g_sink += LobbyErrorTextIdLow(k - 1100);
}
