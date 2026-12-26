// Menu-flow state C_vt_003AC128 (g_menuFlow+0x6C0) (config/tu_split.csv tu 168, .CRT$XCU
// segment 161: headers H1 H2 H3 H5 H4 H6 H7). The TU starts at 0x6EBF0: 0x6EBE0 is the tail
// of 0x6EBA0 (split correction).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABFA4.h"

// FUNCTION: 0x0006ebf0
// Shows screen C_vt_003ABFA4 (g_screenMgr+0x9518).
void C_vt_003AC128::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        reinterpret_cast<COnlineScreen3ABFA4 *>(&g_screenMgr.m_s9518)->Activate();     // 0xA66A0 (p5x: under its own name)
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            g_menuFlow.SetState(kState_5B0, 0);
            break;
        case 0x24:
            g_menuFlow.SetState(kState_6F8, 1);
            break;
        }
        break;
    }
}
