// Menu-flow state C_vt_003AC114 (g_menuFlow+0x338) (config/tu_split.csv tu 141, 0x69060-0x69160,
// .CRT$XCU segment 134: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"

// FUNCTION: 0x00069060
// A menu on screen C_vt_003ABE5C (g_screenMgr+0x17D0); items 4, 6, 7 and 8 lead to states.
void C_vt_003AC114::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s17D0.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
            switch (g_screenMgr.m_s17D0.m_selection) {
            case 4:
                g_menuFlow.SetState(kState_350, 0);
                break;
            case 6:
                g_menuFlow.SetState(kState_368, 0);
                break;
            case 7:
                if (g_game.padSwitch[0x13])
                    g_menuFlow.SetState(kState_460, 0);
                else
                    g_menuFlow.SetState(kState_368, 1);
                break;
            case 8:
                g_menuFlow.SetState(kState_398, 0);
                break;
            }
            break;
        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
}
