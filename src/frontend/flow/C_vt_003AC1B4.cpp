// C_vt_003AC1B4: the game's source file of row 140 of config/xcu/header_profiles.csv. Part of flow_005.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/rdataconst.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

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
