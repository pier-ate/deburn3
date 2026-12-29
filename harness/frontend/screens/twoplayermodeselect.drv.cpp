// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/twoplayermodeselect.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#define SS_CD350
#define SS_CD350_SCRATCH
#define SS_PLAY
#define SS_F1160
#include "screen_standins.h"

// g_fe_56B1D4: defined in src/frontend/screens/twoplayermodeselect.cpp (tools/datadefs.py)
static volatile float s_kBarBox[2]; extern const CVec2 kBarBox(s_kBarBox[0], s_kBarBox[1]);
static volatile float s_kBarPos[2]; extern const CVec2 kBarPos(s_kBarPos[0], s_kBarPos[1]);
// f42h: the two tally numbers (0x4D4960) are read through game/twoplayerwins.h's view of g_game.crashSetup2P.
volatile int g_drvSink;
// The game takes the addresses of the SetCurrentScreen globals elsewhere (screens/newtrophy's driver).
void *volatile g_drvEscape[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_loading, &g_textBank };

// esc158: a second Activate site (the game has five, 0x6C849-0x6C895).
__declspec(noinline) void ActivateAgain(int n)
{
    g_screenMgr.m_multiplayerModeSelect.m_cursor = n + 1;
    g_drvSink = g_screenMgr.m_multiplayerModeSelect.Activate() + 1;
}

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ALIGN_PROVIDER();
    ActivateAgain(n);
    // Callers 0x6C720 (jmp): this = &g_screenMgr.m_multiplayerModeSelect in EAX after setting m_cursor.
    g_screenMgr.m_multiplayerModeSelect.m_cursor = n;
    g_drvSink = g_screenMgr.m_multiplayerModeSelect.Activate();
}

// ---- the driver of C_vt_003ABE2C.cpp until q2x (tools/filemerge.py) ----
// 0xCBDC0 CFeListPos::Next (this=EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

void CB3MultiplayerModeSelectPage::Release() { g_ssClob(); }
CB3MultiplayerModeSelectPage g_screen;
extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003ABE2C()
{
    CScreen *s = &g_screen;
    s->Update();
    s->Release();
}
