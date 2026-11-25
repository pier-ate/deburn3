// PC port override of src/frontend/flow/C_vt_003AC1AC.cpp (docs/research/pc-port.md "PC settings"): the SETTINGS
// menu's fifth row (PC SETTINGS, port/src/frontend/screens/C_vt_003AC0C8.cpp) enters the options flow state
// C_vt_003AC174 (+0x400) with kPcSettingsFlowArg, as GAMEPLAY / AUDIO / CONTROLLERS enter it with 0 / 1 / 3.
// Everything else is the src/ code as it is.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"

#include <port/pcsettings.h>

// 0x3EAF34: the argument passed to state +0x400 for each item of screen C_vt_003AC0C8 (item 3
// goes to state +0x3E0 instead).
static int s_itemArg[] = { 0, 1, 3, 4 };

// FUNCTION: 0x000696d0
// A four-item menu on screen C_vt_003AC0C8 (g_screenMgr+0x1834); five with PC SETTINGS.
void C_vt_003AC1AC::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s1834.Activate();
        break;

    case FLOW_MSG_RESULT: {
        int item = g_screenMgr.m_s1834.m_cursor;          // the cursor, read before the result is tested
        switch (b) {
        case 0:
            if (item == kPcSettingsMenuRow)
                g_menuFlow.SetState(kState_400, kPcSettingsFlowArg);
            else if (item == 3)
                g_menuFlow.SetState(kState_3E0, 0);
            else
                g_menuFlow.SetState(kState_400, s_itemArg[item]);
            break;
        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
    }
}
