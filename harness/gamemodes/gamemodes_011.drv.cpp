// Harness driver for src/gamemodes/gamemodes_011.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_MODEC_Func_29BF0
#define HAVE_MODEC_ResetState
#include "game/raceobj.h"
#include "gamemodes/modec.standins.h"
#include "gamemodes/modec.v02.standins.h"

static int g_sink11;

bool CNetSession::IsGameOwner() { g_fp(); g_sink11 = m_numPlayers; return m_isHost; }
void CNetSession::ResetSlots()          // this=EDI (the loop takes ESI)
{
    char *p = (char *)this;
    g_fp();
    for (int i = 0; i < 4; i++) {
        g_fp();
        g_sink11 += p[i];
    }
    g_sink11 = p[5];
}
void CNetPlayer::Func_1002F0()          // this=ESI
{
    g_fp();
    g_sink11 = id;
    m_dropped = true;
}
bool CLobbyIface::IsConnected() { g_fp(); return g_sink11 != 0; }
bool CLobbyIface::IsGameOwner() { g_fp(); return g_sink11 == 3; }
void CStateMachine::Notify(int a, int b) { g_sink11 = a + b; }
void CModeCOnline::OnQuit() { g_fp(); g_sink11 = 3; }    // 0x29BF0
void CModeCOnline::V00() { g_fp(); g_sink11 = 2; }       // 0x29B40 ResetState
bool g_5A3759, g_fe_5A375A;
int  g_rwXbRenderStateNumDirty;
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];
CLocalSlot g_localSlotA, g_localSlotB;
int g_localCountA, g_localCountB;

#include "gamemodes/moderules.standins.h"
// the override this TU doesn't test
bool C_vt_003A9EA0::Slot63() { return false; }

C_vt_003A9EA0 g_mode;

extern "C" __declspec(dllexport) int HarnessEntry(CB3GameMode *mode, int a, int b)
{
    int r = 0;
    mode->V01();
    mode->V02();
    mode->OnQuit();
    mode->V33(a);
    mode->V49(a, b);
    mode->V50(a, (unsigned char)b);
    mode->V51();
    r += mode->V52();
    return r;
}
void *volatile harness_escape[] = { &g_race2E1F0, &g_752D30, &g_752D31, &g_752D80 };
