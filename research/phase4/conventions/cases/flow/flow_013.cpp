// Menu-flow states C_vt_003AC158 and C_vt_003AC140 (config/tu_split.csv tu 155,
// 0x698E0-0x69E40, .CRT$XCU segment 148: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/musicplayer.h"

// FUNCTION: 0x000698e0
// NONMATCHING: SetState (0x146E0) gets sm in EAX here, on the stack in the game; and both language switches are tail-duplicated, while the game shares the second one
// State at g_menuFlow+0x478: a two-item choice on screen 0x3ABFE4 (g_screenMgr+0x2324).
void C_vt_003AC158::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s2324.Activate();
        return;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            switch (g_screenMgr.m_s2324.m_selection) {
            case 0:
                g_flowMessage.textId = 0x982;
                g_flowMessage.value = kH2_B;
                switch (g_language) {
                case 2:  g_flowMessage.style = 0x17; break;
                case 3:  g_flowMessage.style = 0x15; break;
                case 4:  g_flowMessage.style = 0x14; break;
                case 5:  g_flowMessage.style = 0x18; break;
                case 6:  g_flowMessage.style = 0x16; break;
                case 10: g_flowMessage.style = 0x12; break;
                case 11: g_flowMessage.style = 0x19; break;
                default: g_flowMessage.style = 0x13; break;
                }
                break;

            case 1:
                g_flowMessage.textId = 0x983;
                g_flowMessage.value = kH2_A;
                switch (g_language) {
                case 2:  g_flowMessage.style = 0x0F; break;
                case 3:  g_flowMessage.style = 0x0D; break;
                case 4:  g_flowMessage.style = 0x0C; break;
                case 5:  g_flowMessage.style = 0x10; break;
                case 6:  g_flowMessage.style = 0x0E; break;
                case 10: g_flowMessage.style = 0x0A; break;
                case 11: g_flowMessage.style = 0x11; break;
                default: g_flowMessage.style = 0x0B; break;
                }
                break;

            default:
                g_menuFlow.SetState(kState_0C0, 0);
                return;
            }
            g_menuFlow.SetState(kState_490, 0);
            break;

        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00069b90
// NONMATCHING: only callee conventions differ: 0x146E0, 0x155420 and 0x1552E0 take this/sm on the stack in the game, and the 0x86F70 stand-in gets this in EDX
// State at g_menuFlow+0x490: shows the message prepared in g_flowMessage on screen 0x3AC06C
// (g_screenMgr+0x37F8), then returns to the state that entered it.
void C_vt_003AC140::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_2:
        g_musicPlayer.SetMode(1);
        break;

    case FLOW_MSG_ENTER:
        m_returnId = ((CState *)b)->m_id;
        g_musicPlayer.SetMode(3);
        g_screenMgr.m_s37F8.Show(g_flowMessage.textId, g_flowMessage.style, 1, g_flowMessage.value);
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
        case 2:
            g_menuFlow.SetState(m_returnId, 0);
            break;
        }
        break;
    }
}
