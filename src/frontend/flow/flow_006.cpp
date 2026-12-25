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

// FUNCTION: 0x00067d80
// (match: the choice==2 case carries its own SetState+return, which stops the compiler tail-merging the 138 calls)
// The debug unlock menu (C_vt_003ABFBC, g_screenMgr+0xF14). Choices 2 and 3 open the race-award
// views (state +0x260); anything else, or "back", returns to +0x138.
void C_vt_003AC134::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        UnlockMenu().choice = 0;
        UnlockMenu().m_08 = 0;
        UnlockMenu().m_0C = 0;
        g_screenMgr.m_s0F14.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 2:
            switch (UnlockMenu().choice) {
            case 2:
                g_frontEndRequest.m_crashEvent = false;
                g_frontEndRequest.m_countsForProfile = true;
                g_frontEndRequest.m_statRows = 9;
                g_menuFlow.SetState(kState_260, 0);
                return;
            case 3:
                g_frontEndRequest.m_crashEvent = true;
                g_frontEndRequest.m_countsForProfile = true;
                g_frontEndRequest.m_statRows = 0;
                break;
            default:
                g_menuFlow.SetState(kState_138, 0);
                return;
            }
            g_menuFlow.SetState(kState_260, 0);
            break;

        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
}

