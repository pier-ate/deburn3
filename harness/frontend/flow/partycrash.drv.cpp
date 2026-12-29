// Harness driver for src/frontend/flow/partycrash.cpp.
#include "frontend/flow.h"
#include "frontend/toursetup.h"
#include "frontend/screenmgr.h"
#include "frontend/raceresults.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "track/series.h"
#include "vehicle/snapshotbuffer.h"
#include "render/graphicsmgr.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "frontend/crasheventpick.h"
#include "frontend/randomunlock.h"
#include "frontend/menuflow.h"
#include "assets/progressiondata.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

CB3Game g_game;
CFrontEndRequest g_frontEndRequest;
CGraphicsManager g_graphicsManager;
void *volatile g_escape[] = { &g_game, &g_frontEndRequest, &g_initialMenuState, &g_graphicsManager, &g_replayRunning, &g_session };

int *g_lsBase;
// 0x2D5B0: this=EDX, stage=EAX.
// esc45: the global goes to ECX and this to EDX through a pinned __fastcall sink (recipe 16).
static void __fastcall LsSink(int a, int b) { g_sink[4] = a; g_sink[5] = b; }
static void (__fastcall *volatile g_lsSink)(int, int) = LsSink;
void CB3ChampionshipChallenge::LoadStage(int stage)
{
    LsSink((int)g_lsBase, (int)this);
    m_stage = stage;
    g_sink[0] = stage;
    g_clob();
}
// 0x172F0: this=EAX, one stack arg (ret 4).
void CB3Game::LeaveFor(CStageBase *t)
{
    if (mode == 5) {
        nextTask = t;
        state = 6;
    }
}
// 0x17310: this=EAX, returns al.
bool CB3Game::IsCrashMode() { g_sink[2] = (int)this; g_clob(); return g_sink[3] != 0; }
// 0x61E40: this=ESI.
void CFrontEndRequest::CacheSessionFlags()
{
    g_clob();
    g_sink[4] = (int)this;
    g_clob();
    g_sink[5] += (int)this;
}
// 0x85F70: this=EBX, two stack args (ret 8).
bool CB3PausePage::Activate(bool a, bool instant)
{
    CONV_STACK(a);
    CONV_STACK(instant);
    W4A_NEEDS_ALIGNED();
    int x = g_sink[6] + 1;
    int y = g_sink[6] + 2;
    g_clob();
    g_sink[7] = x + a;
    g_sink[8] = y + instant;
    g_clob();
    g_sink[9] = x + y;
    g_sink[10] = (int)this;
    g_sink[11] = (int)this + x;
    return true;
}

// The task in session+0x1BC (virtual slot 6 = +0x18).
struct CTaskImpl : CChallenge
{
    void Construct() { g_sink[12] = 0; }
    void Prepare() { g_sink[12] = 1; }
    void Release() { g_sink[12] = 2; }
    void Destruct() { g_sink[12] = 3; }
    void Update() { g_sink[12] = 4; }
    void OnEndOfChallenge() { g_sink[12] = 5; }
    void OnChallengeRestart() { g_sink[12] = 6; }
    void OnChallengeFinishDriving() { g_sink[12] = 7; }
};
CTaskImpl g_taskKeep;
void *volatile g_keep = &g_taskKeep;


// Tour pick (0x6B380) stand-ins and globals.
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463C63 IN_OBJECT(g_eventRequest, 0x173, bool *)  // 0x00463C63
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64
void *volatile g_escTour[] = { &g_tourSetup, &g_fe_463C63, &g_tourPairs };
// 0x73CE0: this=ECX (copied to EDI), flag=AL, three stack args (ret 0xC).
bool CB3CrashJunctionSelectPage::Start(bool flag, int a, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_sink[0] = flag;
    int t = (int)this + g_sink[6];
    W4A_NEEDS_ALIGNED();
    int i = g_sink[7] + a + b + c;
    int j = g_sink[8];
    g_clob();
    g_sink[2] = i;
    g_sink[3] = j;
    g_sink[9] = t;
    g_clob();
    g_sink[4] = i;
    g_sink[10] = j;
    g_sink[11] = t;
    return true;
}
// 0x74640 (picker=EAX, CgsID in EDX:EAX). Ours takes the picker in ECX (tried: real body, noinline real body).
static volatile CgsID g_sinkId;
CgsID GetPickedCrashEvent(const SCrashEventPick *picker)
{
    int index = picker->m_index;
    W4A_NEEDS_ALIGNED();
    g_sinkId = index;
    g_clob();
    return g_sinkId;
}
// 0x8D630: no arguments, u64 in EDX:EAX.
CgsID PickRandomCrashEvent()
{
    g_clob();
    return g_sinkId;
}
// 0x85700: this=EBX.
static int g_actArr[8];
static int g_actN;
bool CB3PartyCrashSetupPage::Activate()
{
    g_clob();
    int *p = g_actArr;
    for (int n = g_actN; n; n--, p++) {
        g_clob();
        *p = n;
    }
    g_sink[13] = (int)this;
    g_sink[14] += (int)this;
    return true;
}
CB3PartyCrashSetupState g_state158;

CB3PauseState g_state090;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state090;
    s->OnMessage(msg, 0, b, c);
    CState *t = &g_state158;
    t->OnMessage(msg, 0, b, c);
}
#include "training.state.cpp"
