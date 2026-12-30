// Harness driver for src/frontend/flow/afterrace.cpp.
#include "frontend/afterrace.h"
#include "core/rdataconst.h"
extern const float g_k3A1A00 = 120.0f;
#include "frontend/online/onlinefe.h"
#include "frontend/femode.h"
#include "audio/soundmgr.h"
#include "gamemodes/onlinemodeglobals.h"
#include "vehicle/snapshotbuffer.h"
#include "common/conv.h"
#include "common/pin.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_LOBBY
#define ONL_ALIGNED_CALLEE
#include "../online/online_standins.h"
#include "w4a_align.h"
#include "frontend/posteventpage.h"
#include "frontend/menuflow.h"
#include "app/feloader.h"
#include "frontend/online/crashboard.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
// The fields of g_game and the screen manager are reached through pointers in the game.
// esc329: re-escaped g_worldReady (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_flowEscape[] = { &g_game, &g_onlineStage, &g_onlineMenus, &g_timeStep, &g_menuFlow, &g_netSession, &g_worldReady };

// The shared leaf: every game function that reaches an aligned frame keeps the stack aligned.
// 0x877D0: screen=EAX, mask on the stack, ret 8.
void __stdcall SetPageButtons(CB3PostEventPage *screen, unsigned __int64 mask)
{
    CONV_STACK(mask);
    g_onlSink[0] = (int)screen;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[1] = (int)mask + (int)(mask >> 32);
}
// 0x89DC0: flag=AL, screen on the stack, ret 4.
bool CB3ReplayPage::Prepare(bool flag)
{
    CB3ReplayPage *screen = this;
    CONV_STACK_THIS();
    g_onlSink[2] = flag;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[3] = (int)screen;
    return true;
}
// 0x6A130 is the real body in the src file (p454). Its callees (copied from posteventpage.drv.cpp):
// 0xE9C50: this on the stack, ret 4.
void __stdcall RefreshMissingResults(CB3PostEventComponent *w)
{
    CONV_STACK(w);
    g_onlClob();
    g_onlSink[4] = (int)w;
}
// 0x61F20: request=EBX (read first; never written), saves ESI/EDI.
void FillOnlineTeamResult(CFrontEndRequest *request)
{
    if (request->m_titleStyle != 13)
        return;
    // Stand-in recipe 5 (no asm: asm sends params to the stack): the loop's two locals take ESI/EDI.
    volatile int *p = &g_onlSink[24];
    for (int n = g_onlSink[23]; n; n--, p++) {
        g_onlClob();
        *p = n;
    }
    g_onlSink[10] = request->m_crashEvent;
    g_onlSink[11] = request->m_twoPlayers;
}
// 0xC8A60: value=EBX, this=ESI.
void ShowWinnerCaption(int value, CB3HeadingComponent *w)
{
    __asm xor edi, edi
    g_onlClob();
    g_onlSink[12] = (int)w;
    g_onlSink[13] = value;
    g_onlClob();
    g_onlSink[12] += (int)w;
    g_onlSink[13] += value;
}
// 0x87830: the real body (src/frontend/screens/posteventpage.cpp).
void RefreshLateResults()
{
    RefreshMissingResults(&g_widgetMgr.m_postEvent);
    FillOnlineTeamResult(&g_frontEndRequest);
    ShowWinnerCaption(g_frontEndRequest.m_titleStyle, &g_widgetMgr.m_heading);
}
extern "C" char g_widgetMgrStorage[sizeof(CWidgetMgr)];
char g_widgetMgrStorage[sizeof(CWidgetMgr)];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
CFrontEndRequest g_frontEndRequest;
// 0x76010: this=ESI.
bool CB3EventFinishedPage::Activate()
{
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[9] = (int)this;
    g_onlClob();
    g_onlSink[10] += (int)this;
    return true;
}
// 0x87B40: this=EAX, list=ECX, a on the stack (ret 4).
bool CPostEventView::OpenStats(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[1] = 1;
    int n4 = g_onlSink[11];
    g_onlSink[12] = n4 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[13] = a;
    return g_onlSink[14] != 0;
}
// p49_hot stand-ins (callees of OnMessage / OpenSecondPage / OnButton, not decompiled).
// 0x88890 / 0x8B210: mask=EAX, screen on the stack, ret 4.
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen)
{
    CONV_STACK(screen);
    g_onlSink[15] = mask;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[16] = (int)screen;
    return true;
}
bool __stdcall PrepareRoadRageResultsPage(int mask, CB3RoadRageResultsPage *screen)
{
    CONV_STACK(screen);
    g_onlSink[17] = mask;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[18] = (int)screen + 1;
    return true;
}
// 0x6A480 is the real body in the src file (p452). Its callee 0x102B80 PackResult (msg=EAX, record=ECX):
// h15c: the real body (src/net/networkplayer.cpp, 0x102B80 still matches in this form). The message pointer is copied
// into a local on purpose: with stores through the parameter itself LTCG knows that the callee only fills the
// caller's dead msg and removes the calls and the msg stores from 0x6A130 (175); the game keeps them (8).
struct SResultMsg
{
    unsigned char m_tag, isPursuer, retired, playerFinished;                      // +0x00
    int           finishReason, time, bestLapTime, takedowns, m_14, crashDamage, carsCrashed, crashMultiplier, cashBonus;
    unsigned char crashPickups, scoreStolen, pad2a[2];                         // +0x28
    int           crashTotal;                                         // +0x2C
};
struct SResultRec
{
    int           m_00, m_04, finishReason, time;
    char          pad10[0x3c - 0x10];
    int           bestLapTime;                                         // +0x3C
    char          pad40[0x68 - 0x40];
    int           takedowns;                                         // +0x68
    char          pad6c[0x84 - 0x6c];
    int           crashDamage, carsCrashed, crashMultiplier, cashBonus;                       // +0x84
    unsigned char crashPickups, scoreStolen, pad96[2];                         // +0x94
    int           crashTotal;                                         // +0x98
    char          pad9c[4];
    unsigned char isPursuer, retired, playerFinished;                             // +0xA0
};
void PackResult(SResultMsg *m, const SResultRec *r)
{
    SResultMsg *d = m;
    d->m_tag = 1;
    d->isPursuer = r->isPursuer;
    d->retired = r->retired;
    d->playerFinished = r->playerFinished;
    d->finishReason = r->finishReason;
    d->time = r->time;
    d->bestLapTime = r->bestLapTime;
    d->takedowns = r->takedowns;
    d->carsCrashed = r->carsCrashed;
    d->crashDamage = r->crashDamage;
    d->crashMultiplier = r->crashMultiplier;
    d->cashBonus = r->cashBonus;
    d->crashPickups = r->crashPickups;
    d->scoreStolen = r->scoreStolen;
    d->crashTotal = r->crashTotal;
}
extern const char g_cpuNames[][10];
const char g_cpuNames[][10] = { "CPU 1", "CPU 2" };     // 0x39213C
void *volatile g_drv6A480Esc[] = { &g_session, &g_localPlayerKey, &g_localFinishedScore, &g_localFinishState, &g_raceState };
// 0x6B130 AddMissingPlayers: defined in src (the target).
// 0x8A060: this=ESI (used twice after an opaque call), mask on the stack, ret 8.
void CB3OnlineCrashResultsPage::SetMask(unsigned __int64 mask)
{
    CONV_STACK(mask);
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    ((int *)this)[14] = (int)mask;
    ((int *)this)[15] = (int)(mask >> 32);
}
// 0x172F0: this=EAX, one stack arg (ret 4).
void CB3Game::LeaveFor(CStageBase *t)
{
    if (mode == 5) {
        nextTask = t;
        state = 6;
    }
}
// 0x87C30 / 0x87CB0: this=EAX, return al.
bool CPostEventView::AskLeave()
{
    g_onlSink[28] = (int)this;
    g_onlClob();
    return g_onlSink[29] != 0;
}
bool CPostEventView::AskQuit()
{
    g_onlSink[30] = (int)this;
    g_onlClob();
    return g_onlSink[31] != 0;
}
// 0x87AD0: this=EAX, list=ECX, a on the stack (ret 4).
bool CPostEventView::OpenResults(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[0] = 1;
    int n1 = g_onlSink[11];
    g_onlSink[12] = n1 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[13] = a;
    return g_onlSink[14] != 0;
}
// 0x87D30: this=EAX, changes EBP.
bool CPostEventView::PromptCountdownStart()
{
    g_onlSink[26] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    return g_onlSink[27] != 0;
}

// 0xFEEE0 (src/net/recentplayers.cpp): a leaf loop over the session's players, clobbering only the
// scratch registers.
bool NetAllPlayersFinished()
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !p->m_dropped && !*(int *)((char *)p + 0x6F0))
            return false;
    }
    return true;
}

CB3OnlineEndOfRaceState g_flowState178;

// Other callers in the TU (0x6A970, 0x6AE80, 0x6AF90, 0x6AB30, ...).
void OtherCaller1(CB3OnlineEndOfRaceState *s, int n)
{
    W4A_NEEDS_ALIGNED();
    if (n)
        s->OpenReplay();
    SetPageButtons(&g_screenMgr.m_postEvent, RoadRageButtons());
}
void OtherCaller2(CB3OnlineEndOfRaceState *s, int n)
{
    W4A_NEEDS_ALIGNED();
    CB3StageLogic *mode = g_game.current->mode;
    SetPageButtons(&g_screenMgr.m_postEvent, s->ButtonsAllAtOnce(mode));
    SetPageButtons(&g_screenMgr.m_postEvent, s->ButtonsTakingTurns(mode));
    if (n)
        s->OpenReplay();
}
// 0x6A130 is called from a frame without an aligned object (its callees take EBX/ESI arguments directly).
static __declspec(noinline) void PlainCaller(CB3OnlineEndOfRaceState *s, int n)
{
    s->AddRaceTimesToSecondResultsPage(&g_screenMgr.m_postEvent, n != 0);
}

// 0x6A7C0: the state's OnMessage (virtual; the callers are the state machine).
// The aligned frame lives in its own helper (esc29): an aligned HarnessEntry would make PlainCaller aligned too.
static __declspec(noinline) void AlignedCallers(CB3OnlineEndOfRaceState *s, int msg, int n)
{
    W4A_NEEDS_ALIGNED();
    s->OnMessage(msg, 0, n, 0);
    OtherCaller1(s, n);
    OtherCaller2(s, n);
}
extern "C" __declspec(dllexport) void HarnessEntry(int msg, int n)
{
    CB3OnlineEndOfRaceState *s = &g_flowState178;
    AlignedCallers(s, msg, n);
    PlainCaller(s, n);
}
