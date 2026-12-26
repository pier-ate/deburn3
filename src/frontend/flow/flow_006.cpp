// Menu-flow states C_vt_003AC168 (g_menuFlow+0x460) and C_vt_003AC134 (+0x3B0)
// (config/tu_split.csv tu 135, 0x67D10-0x67E4F, .CRT$XCU segment 128: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "frontend/frontendrequest.h"
#include "gamemodes/savestate.h"        // g_saveFlow

// FUNCTION: 0x00067d10
// Screen C_vt_003AC05C (g_screenMgr+0x2320) while the save flow runs; "accept" goes to +0x338.
void C_vt_003AC168::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s2320.Activate();
        break;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            g_menuFlow.SetState(kState_338, 0);
            break;
        }
        break;
    }
}

