// Front-end screen C_vt_003AC054 (g_screenMgr+0xC0C), the in-game pause menu opened by
// OpenPauseMenu (config/tu_split.csv tu 181, 0x72500-0x725F2, .CRT$XCU segment 174: headers
// H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/menuflow.h"

// FUNCTION: 0x00072500
// While idle: after three seconds in the menu state, a restartable menu resets the front end;
// a closable one leaves on pad 0's confirm, or pad 1's while the special mode is running.
void C_vt_003AC054::Slot0()
{
    if (g_feFade.m_phase == 5) {
        if (m_05 && g_timeNow - g_menuFlow.m_enterTime >= 3.0f && g_feFade.m_screen)
            g_feFade.Reset();
        if (m_04 && (g_game.input.MenuAccept(0) ||
                     (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_special)))
            BeginScreenExit(true);
    }
}
