// Front-end screen C_vt_003AC00C (g_screenMgr+0xC14) (config/tu_split.csv tu 187,
// 0x73BA0-0x73C52, .CRT$XCU segment 180: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x00073ba0
// Waits for player 0 to confirm, or player 1 while the special event link is the current one.
void C_vt_003AC00C::Slot0()
{
    if (g_feFade.m_phase == 5 &&
        (g_game.input.MenuAccept(0) ||
         (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_special)))
        BeginScreenExit(true);
}
