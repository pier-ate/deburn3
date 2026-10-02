// Menu-flow state C_vt_003AC1F8 (g_menuFlow+0x4F0) (config/tu_split.csv tu 125, 0x66310-0x6648B,
// .CRT$XCU segment 118: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "game/savegame.h"              // ResetSaveFlows
#include "gamemodes/savestate.h"        // g_saveFlow

// FUNCTION: 0x00066310
// The memory-card popup (g_screenMgr+0x3184) while the save flow runs.
void C_vt_003AC1F8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        PopupScreen().Show();
        break;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
            switch (PopupScreen().m_page) {
            case 4:
                g_menuFlow.SetState(kState_350, 0);
                return;
            case 5:
                g_menuFlow.SetState(kState_398, 0);
                return;
            }
            break;
        case 0x2E:
            PopupScreen().Notify(0x2E);
            return;
        case 0x2F:
            if (PopupScreen().m_result == 0) {
                PopupScreen().m_result = 3;
                PopupScreen().Start();
                ResetSaveFlows();
                return;
            }
            break;
        case 0x37:
        case 0x3A:
            if (PopupScreen().m_result == 0) {
                PopupScreen().m_result = 2;
                PopupScreen().Start();
                ResetSaveFlows();
                return;
            }
            break;
        }
        break;
    }
}
