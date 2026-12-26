// Menu-flow states C_vt_003AC100 (g_menuFlow+0xA8), C_vt_003AC1B4 (+0x548) and C_vt_003AC160
// (+0x18) (config/tu_split.csv tu 132, 0x67760-0x67879, .CRT$XCU segment 125: headers H1 H2 H3
// H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/rdataconst.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

// FUNCTION: 0x00067760
// The debug/cheat menu (screen C_vt_003ABF74, g_screenMgr+0xC0); "accept" or "back" go to +0x90.
void C_vt_003AC100::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s00C0.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            g_menuFlow.SetState(kState_090, 0);
            break;
        case 3:
            g_menuFlow.SetState(kState_090, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x000677b0
// The language screen (C_vt_003AC034, g_screenMgr+0x3200). Leaves for +0xC0 when a language is
// picked or after ten idle seconds.
void C_vt_003AC1B4::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        m_shownTime = g_timeNow;
        g_screenMgr.m_s3200.Activate();
        g_game.input.MarkActive(-1);
        break;

    case STATEMSG_UPDATE:
        if (g_game.input.IdleTime(-1) > g_k3A7F34) {
            if (g_feFade.m_screen)
                g_feFade.Reset();
            g_menuFlow.SetState(kState_0C0, 0);
        }
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            if (g_feFade.m_screen)
                g_feFade.Reset();
            g_menuFlow.SetState(kState_0C0, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00067840
// The load screen (C_vt_003AC014, g_screenMgr+0xBFC).
void C_vt_003AC160::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_2:
        if (g_feFade.m_screen)
            g_feFade.Reset();
        g_fe_463AF0 = 1;
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_s0BFC.Activate();
        break;
    }
}
