// Harness driver for src/gamemodes/onlinecrash.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_MODEC_Func_29BF0
#define HAVE_MODEC_ResetState
#define HAVE_MODEC_V33
#define HAVE_RESETFORRACE_C
#include "game/b3game.h"
#include "gamemodes/onlinemodeglobals.standins.h"
#include "gamemodes/onlinemodeglobals.v02.standins.h"

static int g_sink11;

bool CNetSession::IsGameOwner() { g_fp(); g_sink11 = m_numPlayers; return m_onlineStage; }
void CNetSession::ResetResults()          // this=EDI (the loop takes ESI)
{
    char *p = (char *)this;
    g_fp();
    for (int i = 0; i < 4; i++) {
        g_fp();
        g_sink11 += p[i];
    }
    g_sink11 = p[5];
}
void CNetPlayer::ClearPendingMessages()          // this=ESI
{
    g_fp();
    g_sink11 = id;
    m_dropped = true;
}
bool CLobbyIface::AmIInGame() { g_fp(); return g_sink11 != 0; }
bool CLobbyIface::IsGameOwner() { g_fp(); return g_sink11 == 3; }
void CStateMachine::Notify(int a, int b) { g_sink11 = a + b; }
void CB3OnlineStageLogic::OnIntroFinished() { g_fp(); g_sink11 = 3; }    // 0x29BF0
void CB3OnlineStageLogic::Construct() { g_fp(); g_sink11 = 2; }       // 0x29B40 ResetState
int  g_rwXbRenderStateNumDirty;
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];

#include "gamemodes/moderules.standins.h"
CB3OnlineCoOpCrashLogic g_mode;

extern "C" __declspec(dllexport) int HarnessEntry(CB3StageLogic *mode, int a, int b)
{
    int r = 0;
    mode->Prepare();
    mode->Update();
    mode->OnIntroFinished();
    mode->ClearUpCrash(a);
    mode->SetGameModeStatusMessageDelivered(a, b);
    mode->SetGameModeStatusMessageArrived(a, (unsigned char)b);
    mode->LeaveLobby();
    r += mode->AllowRestartButton();
    return r;
}
void *volatile harness_escape[] = { &g_frameTimerMode, &g_raceClockHeld, &g_waitsForTrack, &g_crashSceneActive };

// ---- the driver of gamemodes_012.cpp before the merge (tools/filemerge.py) ----
extern const float g_k3A7964 = 30.0f;   // 0x003A7964 (rdataconst.h)

// The base reset (0x241E0) is a real function with stores, so the tail call stays a call.
int g_resetSink;
bool CB3OnlineCompCrashLogic::IsAftermathPlaying() { return false; }
bool CB3OnlineTurnBasedCrashLogic::IsAftermathPlaying() { return false; }

CB3OnlineCompCrashLogic g_modeC;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_012(CB3StageLogic *mode)
{
    mode->OnWorldPrepared();
    g_sink++;
}
