// C_vt_003AC160: the game's source file of row 141 of config/xcu/header_profiles.csv. Part of flow_005.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/rdataconst.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"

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
