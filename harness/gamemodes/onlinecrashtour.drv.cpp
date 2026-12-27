// Harness driver for src/gamemodes/onlinecrashtour.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_MODEC_V00
#define HAVE_MODEC_V05
#define HAVE_MODEC_V01
#define HAVE_MODEC_V02
#define HAVE_V02_CLOSESCREEN
#define HAVE_MODEC_V04
#define HAVE_MODEC_OnQuit
#define HAVE_MODEC_V32
#define HAVE_MODEC_V49
#define HAVE_MODEC_V50
#define HAVE_MODEC_V51
#define HAVE_MODEC_V52
#define HAVE_MODEC_ResetState
#define HAVE_MODEC_Func_29BF0
#include "game/raceobj.h"
#include "gamemodes/modec.standins.h"
extern "C" char g_frontEndFlowStorage[0x100];
char g_frontEndFlowStorage[0x100];
#pragma comment(linker, "/alternatename:?g_frontEndFlow@@3VCStateMachine@@A=_g_frontEndFlowStorage")
#include "gamemodes/modec.v02.standins.h"

static int g_sink9;

void CFeFade::Reset() { g_fp(); g_sink9 = 1; }

CB3Game g_game;
CB3StageLogic *g_modeSlots;

// Stand-ins: the session, its players and the lobby client (this registers as in the game).
bool CNetSession::IsGameOwner()          // this=ESI
{
    g_fp();
    g_sink9 = m_numPlayers;
    return m_isHost;
}
void CNetSession::ResetSlots()          // this=EDI (the loop takes ESI)
{
    char *p = (char *)this;
    g_fp();
    for (int i = 0; i < 4; i++) {
        g_fp();
        g_sink9 += p[i];
    }
    g_sink9 = p[5];
}
void CNetPlayer::ClearPendingMessages()          // this=ESI
{
    g_fp();
    g_sink9 = id;
    m_dropped = true;
}
bool CLobbyIface::IsConnected() { g_fp(); return g_sink9 != 0; }
bool CLobbyIface::IsGameOwner() { g_fp(); return g_sink9 == 3; }
int  CLink::GetLapCount() { g_fp(); return g_sink9; }
void CLink::Reset() {} void CLink::Start() {} void CLink::Update() {} void CLink::Render() {} void CLink::Stop() {} void CLink::IsFinished() {}
void CStateMachine::Notify(int a, int b) { g_sink9 = a + b; }
void CModeCOnline::OnQuit() { g_fp(); g_sink9 = 3; }     // 0x29BF0
void CModeCOnline::Construct() { g_fp(); g_sink9 = 2; }        // 0x29B40 ResetState
void CRaceClock::Update() { g_sink9 = 1 << (int)this; g_fp(); }
int  g_rwXbRenderStateNumDirty;
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];

// Slots the TU doesn't define are the shared stand-ins; the ones under test come from the source.
#include "gamemodes/moderules.standins.h"

CB3OnlineCompCrashLogic g_mode;

extern "C" __declspec(dllexport) int HarnessEntry(CB3StageLogic *mode, int a, int b)
{
    int r = 0;
    mode->Construct();
    mode->Destruct();
    mode->Prepare();
    mode->Update();
    mode->Release();
    mode->OnQuit();
    mode->OnGameOwnerChanged(a, b);
    mode->SetGameModeStatusMessageDelivered(a, b);
    mode->SetGameModeStatusMessageArrived(a, (unsigned char)b);
    mode->LeaveLobby();
    r += mode->AllowRestartButton();
    r += g_feFade.CloseScreen();
    return r;
}
void *volatile harness_escape[] = { &g_frameTimerMode, &g_raceClockHeld, &g_racePaused, &g_crashSceneActive };

// ---- the driver of gamemodes_010.cpp until q2x (tools/filemerge.py) ----
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_010(CB3StageLogic *mode)
{
    if (mode->IsAftermathPlaying())
        g_sink++;
}
