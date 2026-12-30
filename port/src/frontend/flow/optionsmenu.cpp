// PC port override of src/frontend/flow/optionsmenu.cpp (docs/research/pc-port.md "PC settings"): the SETTINGS
// menu's fifth row (PC SETTINGS, port/src/frontend/screens/optionsmenu.cpp) enters the options flow state
// CB3MyBurnoutSettingsDetailState (+0x400) with kPcSettingsFlowArg, as GAMEPLAY / AUDIO / CONTROLLERS enter it with 0 / 1 / 3.
// Everything else is the src/ code as it is.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"

#include <port/pcsettings.h>

// 0x3EAF34: the argument passed to state +0x400 for each item of screen CB3MyBurnoutSettingsPage (item 3
// goes to state +0x3E0 instead).
static int s_itemArg[] = { 0, 1, 3, 4 };

// FUNCTION: 0x000696d0
// A four-item menu on screen CB3MyBurnoutSettingsPage (g_screenMgr+0x1834); five with PC SETTINGS.
void CB3MyBurnoutSettingsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutSettings.Activate();
        break;

    case FLOW_MSG_RESULT: {
        int item = g_screenMgr.m_myBurnoutSettings.m_list.pos;         // the cursor, read before the result is tested
        switch (b) {
        case 0:
            if (item == kPcSettingsMenuRow)
                g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, kPcSettingsFlowArg);
            else if (item == 3)
                g_menuFlow.SetState(kMenuStateMyBurnoutSettingsEATrax, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, s_itemArg[item]);
            break;
        case 3:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
    }
}
