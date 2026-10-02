// Menu-flow state C_vt_003AC1AC (g_menuFlow+0x3C8) (config/tu_split.csv tu 148, 0x696D0-0x69753,
// .CRT$XCU segment 141: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"

// 0x3EAF34: the argument passed to state +0x400 for each item of screen C_vt_003AC0C8 (item 3
// goes to state +0x3E0 instead).
static int s_itemArg[] = { 0, 1, 3, 4 };

// FUNCTION: 0x000696d0
// A four-item menu on screen C_vt_003AC0C8 (g_screenMgr+0x1834).
void C_vt_003AC1AC::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s1834.Activate();
        break;

    case FLOW_MSG_RESULT: {
        int item = g_screenMgr.m_s1834.m_cursor;          // the cursor, read before the result is tested
        switch (b) {
        case 0:
            if (item == 3)
                g_menuFlow.SetState(kState_3E0, 0);
            else
                g_menuFlow.SetState(kState_400, s_itemArg[item]);
            break;
        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
    }
}
