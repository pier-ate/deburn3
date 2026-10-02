// Menu-flow state C_vt_003AC1BC (g_menuFlow+0x300) (config/tu_split.csv tu 143,
// 0x691D0-0x6920D, .CRT$XCU segment 136: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

// FUNCTION: 0x000691d0
// Shows screen C_vt_003ABEB4 (g_screenMgr+0x10A0); its "back" result returns to state +0x2E8.
void C_vt_003AC1BC::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s10A0.Show();
        break;

    case FLOW_MSG_RESULT:
        if (b == 3)
            g_menuFlow.SetState(kState_2E8, 0);
        break;
    }
}
