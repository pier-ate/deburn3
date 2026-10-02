// Harness driver for src/gamemodes/gamemodes_013.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_BASE_V08
#define HAVE_BASE_V33
#define NEED_MODE98
#define HAVE_COL_V19
#define HAVE_COL_V28
#define HAVE_COL_OnRacerResult
#define HAVE_COL_GetQueryValue
#define HAVE_MODEC_Func_29BF0
#define HAVE_MODEC_ResetState
#define HAVE_M98_V00
#define HAVE_M98_V05
#define HAVE_M98_V09
#define HAVE_M98_V10
#define HAVE_M98_V33
#define HAVE_M98_V49
#define HAVE_M98_V50
#define HAVE_M98_V51
#define HAVE_M98_V32
#define HAVE_M98_V52
#define HAVE_M98_ClearFlags
#include "game/raceobj.h"
#include "gamemodes/modec.standins.h"
#include "common/pin.h"

static int g_sink13;
volatile float g_timeNow;
unsigned char g_playerOrder[8];
int g_playerScore[8];
bool g_5A3759, g_5A375A;
int  g_rwXbRenderStateNumDirty;
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];
CLocalSlot g_localSlotA, g_localSlotB;
int g_localCountA, g_localCountB;

// Stand-ins
void CStateMachine::Notify(int a, int b) { g_sink13 = a + b; }
void CModeCOnline::Func_29BF0() { g_fp(); g_sink13 = 3; }
void CNetSession::Func_FCE80(int flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_fp();
    g_sink13 = m_numPlayers + flag;
}
int CLobbyClient::GetHostPlayerId() { g_fp(); return g_sink13; }
void Func_17ACE0(void *effect) { g_sink13 = (int)effect; g_fp(); }
const CRaceResult *volatile g_lastResult;
void __stdcall SetRaceResult(const CRaceResult *result, CRaceProgress *progress)
{
    CONV_STACK(progress);
    g_lastResult = result;
    g_fp();
    if (g_lastResult)
        ((char *)progress)[0x11F] = 1;
}
bool CNetSession::Func_FD660() { g_fp(); g_sink13 = m_numPlayers; return m_isHost; }
void CNetSession::Func_FE520() { g_fp(); }
void CNetPlayer::Func_1002F0() { g_fp(); }

#include "gamemodes/moderules.standins.h"

// Overrides of 0x3A9EA0 / 0x3A98A0 that belong to other TUs.
bool C_vt_003A9EA0::V01() { return true; }
void C_vt_003A9EA0::V02() { g_sink13 = 2; }
void C_vt_003A9EA0::OnQuit() { g_sink13 = 7; }
bool C_vt_003A9EA0::V33(int) { return false; }
void C_vt_003A9EA0::V49(int, int) { g_sink13 = 49; }
void C_vt_003A9EA0::V50(int, unsigned char) { g_sink13 = 50; }
void C_vt_003A9EA0::V51() { g_sink13 = 51; }
bool C_vt_003A9EA0::V52() { return false; }
bool C_vt_003A98A0::Slot63() { return false; }
bool C_vt_003A98A0::V52() { return g_sink13 != 0; }
C_vt_003A9EA0 g_mode9ea0;
C_vt_003AA240 g_modeAA240;
C_vt_003A9528 g_mode9528;
C_vt_003A98A0 g_mode98a0;
CRaceResult g_result13;

bool (*volatile g_pReturnTrue)() = ModeReturnTrue;
// ResetState keeps the declared convention (this=ECX) in the game, as if its address were taken.
void (CModeCOnline::*volatile g_pResetState)() = &CModeCOnline::ResetState;
// Globals whose address the game takes (they alias the mode's own stores).
void *volatile harness_escape[] = { &g_race2E1F0, &g_752D30, &g_752D31, &g_752D80 };
int  (*volatile g_pCompare)(const SRankEntry *, const SRankEntry *) = CompareRankEntries;

extern "C" __declspec(dllexport) int HarnessEntry(CGameMode *mode, int a, int b, CRacer *racer)
{
    int r = 0;
    r += mode->Slot63();
    r += g_pReturnTrue();
    r += g_netSession.GetHostId();
    g_mode9ea0.Slot63();
    g_modeAA240.V01();
    g_modeAA240.V10();
    g_modeAA240.Slot11();
    g_modeAA240.V30(racer);
    g_modeAA240.DrainBoost(racer, a, b);
    mode->OnQuit();
    g_mode9528.ResetState();
    r += g_mode9528.Func_2A140();
    g_mode9528.Func_2A160();
    g_mode98a0.ClearFlags();
    return r;
}
