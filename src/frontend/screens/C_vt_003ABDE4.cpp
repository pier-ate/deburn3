// Front-end screen C_vt_003ABDE4 (g_screenMgr+0xF0C) (config/tu_split.csv tu 192, 0x75EA0-0x75FEB
// plus its jump tables, .CRT$XCU segment 185: headers H1 H2 H3 H5 H4 H6). 0x75F40 is not a
// function: it is inside 0x75EA0 (split correction).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"

// FUNCTION: 0x00075ea0
// A yes/no prompt: confirming starts the fade-out (phase 3), backing out the "back" fade (4).
void C_vt_003ABDE4::Slot0()
{
    if (g_feFade.m_phase == 5) {
        switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
        case 0:
        case 3:
        case 4:
        case 13:
            g_sfx.Func_141440();
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            break;

        case 1:
        case 2:
        case 5:
        case 14:
            g_sfx.Func_141480();
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            break;
        }
    }
}
