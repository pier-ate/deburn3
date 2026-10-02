// Menu-flow state C_vt_003AC1D0 (g_menuFlow+0x2E8) (config/tu_split.csv tu 142,
// 0x69160-0x691CF, .CRT$XCU segment 135: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

// FUNCTION: 0x00069160
// Shows screen C_vt_003ABF44 (g_screenMgr+0x1004). Result 0 goes on to state +0x300, result 3
// ("back") returns to +0x138.
void C_vt_003AC1D0::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        g_screenMgr.m_s1004.m_selection = 0;
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_s1004.Show();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
            g_menuFlow.SetState(kState_300, 0);
            break;
        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
}
