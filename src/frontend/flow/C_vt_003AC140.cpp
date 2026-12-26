// C_vt_003AC140: the game's source file of row 162 of config/xcu/header_profiles.csv. Part of flow_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "audio/musicplayer.h"

// FUNCTION: 0x00069b90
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
