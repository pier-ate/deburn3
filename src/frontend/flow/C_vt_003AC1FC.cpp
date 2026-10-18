// Menu-flow state C_vt_003AC1FC (g_menuFlow+0x1F8) (config/tu_split.csv tu 130, 0x673E0-0x67417,
// .CRT$XCU segment 123: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

// FUNCTION: 0x000673e0
// Waits until 0x4D537C is set while 0x4D5384 is still clear, then moves to the state at +0x90.
void C_vt_003AC1FC::OnMessage(int msg, int a, int b, int c)
{
    if (msg == STATEMSG_UPDATE && g_game.feLocalPlayer != -1 && g_game.fe2E1E4 == -1)
        g_menuFlow.SetState(kState_090, 0);
}
