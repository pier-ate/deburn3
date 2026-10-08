// Menu-flow state C_vt_003AC124 (g_menuFlow+0x1C8) (config/tu_split.csv tu 127,
// 0x66B70-0x66BFE, .CRT$XCU segment 120: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/femode.h"

#ifdef B3_MVP
// OpenPauseMenu (stdcall) is an alias of C_vt_003AC054::Open (thiscall) in the MVP link; call the member.
#define OpenPauseMenu(s, a, b) (s)->Open((a), (b))
#endif

// FUNCTION: 0x00066b70
// The in-game pause/results menu state: shows screen C_vt_003AC054 (g_screenMgr+0xC0C) and
// forwards its "quit" result to the game mode.
void C_vt_003AC124::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        if (g_race.feLocalPlayer != -1)
            g_race.fe2E1E4 = 0;
        break;

    case STATEMSG_ENTER: {
        CGameMode *mode = FeCurrentMode();
        if (!g_fe_5A3759 && !mode->CanRestart())
            OpenPauseMenu(&g_screenMgr.m_s0C0C, false, true);
        else {
            bool canRestart = mode->CanRestart();
            OpenPauseMenu(&g_screenMgr.m_s0C0C, canRestart, false);
        }
        break;
    }

    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            FeCurrentMode()->OnQuit();
            break;
        }
        break;
    }
}
