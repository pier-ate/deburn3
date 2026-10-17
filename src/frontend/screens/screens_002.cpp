// Front-end screen C_vt_003AC054 (g_screenMgr+0xC0C): opening the pause menu (config/tu_split.csv
// tu 178, 0x722C0-0x72447 plus its jump table, .CRT$XCU segment 171: headers H1 H2 H3 H5 H4 H6).
// The screen's update (0x72500) is in C_vt_003AC054.cpp.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/femode.h"
#include "assets/vehicledb.h"

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// FUNCTION: 0x000722c0 Open@C_vt_003AC054  (NONMATCHING: convention only: the game takes this=ECX and canRestart=AL (copied to BL), the harness build this=EAX and canRestart directly in EBX; the `and esp,-8` frame now matches (esc5 R7b: a provider of four aligned callees, SS_R7B in the driver); the push ecx is the spill slot of `mode`; tried: local CgsID, ternary vs if)
// The title shown depends on the game mode (slot 13 of the mode object).
bool C_vt_003AC054::Open(bool canRestart, bool b)
{
    CLink *link = g_race.current;
    int mode = link->mode->Slot13();
    SetCurrentScreen(this);
    m_04 = b;
    m_05 = canRestart;
    if (canRestart)
        m_04 = false;

    int text;
    switch (mode) {
    case 1:
        text = 0xF9;
        break;
    case 2:
    case 9:
    case 0xC:
    case 0x11:
        text = 0x14B;
        break;
    case 3:
        text = 0xFB;
        break;
    case 4:
        text = 0xFC;
        break;
    case 5:
        text = 0xFD;
        break;
    case 6:
    case 10:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x12:
    case 0x13:
    case 0x14: {
        int index = FindVehicleIndex(link->VehicleId());
        if (index < 0)
            text = 0x47B;
        else
            text = index + 0x549;
        break;
    }
    case 8:
        text = 0x14C;
        break;
    default:
        text = 0x14A;
        break;
    }
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[text]);
    g_widgetMgr.m_w0D80.Func_D4700(PromptMask(m_04 ? 0x10 : 0, 0), 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5AD0.Show(mode);
    if (g_fe_5A3759) {
        const unsigned short *help = g_textBank->strings[0x546];   // esc142 help-bar form
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.text = help;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    }
    return true;
}
