// Menu-flow state C_vt_003AC104 (g_menuFlow+0x2B0) (config/tu_split.csv, 0x67E50-0x68620).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/feheap.h"
#include "frontend/felobby.h"
#include "frontend/widgetmgr.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00067e50
// Screen C_vt_003ABE24 (g_screenMgr+0xFF0): entering shows it; the choices 0 and 2 set the race
// flags 0x4D5378/0x4D53BF, choice 3 goes on to state +0x290.
void C_vt_003AC104::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s0FF0.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
        case 2:
            reinterpret_cast<char *>(&g_game)[0x2E21F] = 1;                 // 0x4D53BF
            reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                 // 0x4D5378
            break;
        case 3:
            g_menuFlow.SetState(kState_290, 0);
            break;
        }
        break;
    }
}
