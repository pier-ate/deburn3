// Menu-flow state C_vt_003AC1DC (g_menuFlow+0x380) (config/tu_split.csv tu 139,
// 0x68C50-0x68CF1, .CRT$XCU segment 132: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

// FUNCTION: 0x00068c50  (NONMATCHING: the game builds a jump table over 3..0x1B with an explicit
// do-nothing case 0x19 and an 8-aligned frame (push ebp; and esp,-8; push ecx); the empty case is
// folded away here, giving a compare chain. Something dead in case 0x19 survived switch lowering.)
// Shows screen C_vt_003AC09C (g_screenMgr+0x180C) and forwards its results 0x1A/0x1B back to it.
void C_vt_003AC1DC::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s180C.Show();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            g_menuFlow.SetState(kState_338, 0);
            return;
        case 0x19:
            break;
        case 0x1A:
            g_screenMgr.m_s180C.Func_7EF80();
            return;
        case 0x1B:
            g_screenMgr.m_s180C.Func_7EE90();
            return;
        }
        break;
    }
}
