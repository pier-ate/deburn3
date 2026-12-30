// Callee and global stand-ins for the three group C state machines (V02 of 0x3A9280 / 0x3A9EA0 / 0x3A98A0;
// gamemodes/onlinecompcrash / 011 / 013 drivers). HAVE_V02_<name> skips one (the TU or the driver already has it).
#include "core/inobject.h"
#include "core/conv.h"
#include "audio/musicplayer.h"
#include "game/eventrequest.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "cg1/statemachine.h"
#include "cg1/netclock.h"
#include "app/feloader.h"
#include "common/pin.h"

static int g_v02s;

#ifndef HAVE_V02_GLOBALS
#define g_localFinishState IN_OBJECT(g_world, 0x12cea8, int *)  // 0x0073B8A8
CEventRequest g_eventRequest;
int g_netClock;
void *volatile g_v02esc[] = { &g_musicPlayer, &g_player1Crashing, &g_localFinishState, &g_replayPlaying, g_pads, &g_padOfPlayer1, &g_raceState };
#endif

#ifndef HAVE_V02_FCE80
void CNetSession::UpdateHostKeepAlive(bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_fp();
    g_v02s = m_numPlayers + flag;
}
#endif
void CMusicPlayer::SetModeOol(int mode)             // mode=EAX, this=ECX
{
    g_v02s = mode;
    g_v02s <<= (int)this;
    g_fp();
}
#ifndef HAVE_V02_REAL013
bool CB3OnlineStageLogic::UpdateLaunch(bool a, bool b)       // this=ESI, a=AL (kept in BL), b on the stack, ret 4
{
    CONV_STACK(b);
    g_v02s = a;
    g_fp();
    *((bool *)this + 0x5E) = a;
    g_fp();
    a = a || g_v02s;
    g_v02s += (int)b + m_loadingTrack + m_helloSent + m_statusArrived;
    m_quitRequested = a;
    m_loadingTrack = a;
    __asm xor ebx, ebx
    return g_v02s != 0;
}
// esc330: the `+ k` / `!= k` constants keep these bodies distinct: identical ones were folded by the linker into
// one address (tools/foldaudit.py FOLD/CALL/icf in 0x27DE0, 0x284E0, 0x2B690: e.g. BeginCountdownSync = Start = ResetForNewEvent).
bool CB3OnlineStageLogic::UpdateStartWait() { g_v02s = (int)this + 1; g_fp(); return g_v02s != 0; }
void CB3OnlineStageLogic::BeginCountdownSync() { g_v02s = (int)this + 2; g_fp(); }
bool __stdcall UpdateWaitInitCountdownClient(CB3OnlineStageLogic *mode) { CONV_STACK(mode); g_v02s = (int)mode + 3; g_fp(); return g_v02s != 0; }
bool CB3OnlineStageLogic::UpdateWaitCountdown()                     // this=ESI
{
    g_fp();
    g_v02s += m_statusArrived;
    g_fp();
    m_raceStartTime = (float)g_v02s;
    return false;
}
bool UpdateRacing() { g_fp(); return g_v02s != 5; }   // esc359: the audit's ECX is the game's `push ecx` frame reserve; ALIGN_NEED + opening FCE80 call neutral (009/011/013), not kept
void ReturnToFrontEndIfNeeded() { g_fp(); }
bool CB3OnlineStageLogic::QuitIfRequested() { g_v02s = (int)this + 4; g_fp(); return g_v02s != 0; }
bool UpdateSyncResults() { g_fp(); return g_v02s != 6; }
#endif
#ifndef HAVE_V02_2A180
bool __stdcall UpdateWaitInitCountdownHost(CB3OnlineStageLogic *mode) { CONV_STACK(mode); g_v02s = (int)mode + 8; g_fp(); return g_v02s != 0; }
#endif
#ifndef HAVE_REAL_2A720
bool UpdateSendResults() { g_fp(); return g_v02s != 7; }
#endif
#ifndef HAVE_V02_RETIRE
void CRacer::Retire(int reason) { CONV_STACK(reason); g_v02s = (int)this + 9; g_fp(); }
#endif
void CNetMsgGameModeStatus::Post(unsigned char ev)        // this=EAX, ev=DL (a leaf: the real body)
{
    unsigned char f = flags;
    if (f & NETMSG_PENDING)
        return;
    status = ev;
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    if (f & NETMSG_STALE)
        flags = f & ~NETMSG_STALE;
    type = 0x14;
    stamp = clock;
    reliable = 1;
    flags |= NETMSG_PENDING;
}
// esc359: the game shape (this=EAX, kept in ESI for the IsGameOwner(ESI) calls, flag store at the end)
bool CNetSession::PrepareSyncTime()
{
    if (IsGameOwner()) { g_v02s = (int)this + 0x30D90; g_fp(); } else { g_v02s = (int)this + 0x30D10; g_fp(); }
    if (IsGameOwner()) { g_v02s = (int)this + 0x30D90; g_fp(); } else { g_v02s = (int)this + 0x30D10; g_fp(); }
    ((char *)this)[0x30DC8] = 1;
    return true;
}
#ifndef HAVE_V02_CLOSESCREEN
bool CFrontEndShared::CloseScreen() { g_v02s = (int)this + 11; g_fp(); return g_v02s != 0; }
#endif
void CNetSession::ResetForNewEvent() { g_v02s = (int)this + 12; g_fp(); }
// esc359: the game shape (this=EAX kept in EDI, player loop calling ClearPendingMessages(ESI), bool on the stack)
// esc603: still regs[-] stack[+4,+8] ret 8 here (game this=EAX, full on the stack, ret 4). Tried with no
// change (0x2B690 39): the game's two tails as noinline helpers (leaf 0x1B8750 this=EAX, 0xFE520 this=EDI:
// our body then equals the game's except `this` loaded from [esp+8]), and two extra driver call sites
// (the game calls it from 0x27DE0, 0x284E0 and 0x2B690).
// esc606: the cause was the loop body keeping `this` in EBP (the walk took EBX, the counter EDI), and LTCG
// never passes a parameter in EBP, so it fell back to the stack. A minimal opaque body (this read before the
// first call, CONV_STACK(full)) gives the game's this=EAX, full on the stack, ret 4 (conv SAME; 0x2B690 39 -> 36).
void CNetSession::ClearPendingMessages(bool full)
{
    CONV_STACK(full);
    g_v02s = (int)this;
    g_fp();
    g_v02s = full;
    g_fp();
}
void CEventRequest::Start() { g_v02s = (int)this + 13; g_fp(); }
void CB3Game::LeaveFor(CStageBase *t) { CONV_STACK(t); g_v02s = (int)this + 10; g_fp(); }
#ifndef HAVE_V02_SETSTATE
void CStateMachine::SetState(CgsID id, int arg)     // this and id on the stack, arg in EDI, ret 0xC
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    for (int i = 0; i < 3; i++) {
        g_fp();
        g_v02s += i;
    }
    g_v02s = arg;
    g_fp();
    g_v02s ^= arg;
}
#endif
#ifdef NEED_V02_2AD10
bool UpdateSyncReplay(CB3OnlineTurnBasedCrashLogic *mode)                // mode=EBX
{
    g_fp();
    g_v02s += mode->m_clearUpRequested;
    g_fp();
    mode->m_crashBegan = g_v02s != 0;
    return g_v02s != 0;
}
#endif
