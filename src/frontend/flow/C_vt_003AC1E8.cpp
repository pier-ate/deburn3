// Menu-flow state C_vt_003AC1E8 (g_menuFlow+0x210) and the session-end check it makes
// (config/tu_split.csv, 0x672C0-0x673E0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/p17_fe.h"
#include "frontend/loadscreen.h"
#include "core/conv.h"

// FUNCTION: 0x000672c0
void C_vt_003AC1E8::OnMessage(int msg, int a, int b, int c)
{
    CONV_STACK_THIS();
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (g_race.IsShowingReplay()) {
            g_fe_463AF0 = 3;
            g_menuFlow.SetState(kState_018, 0);
        } else {
            Screen0D10().Func_76010();
        }
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 2:
            FlowCheckSessionEnd();
            break;
        }
        return;
    }
}

// FUNCTION: 0x00067330
void FlowCheckSessionEnd()
{
    if (*((bool *)&g_frontEndRequest + 0xD4) && g_feFlag_55927D) {
        g_fe_463AF0 = 3;
        g_menuFlow.SetState(kState_018, 0);
        return;
    }
    ChangeState(&g_menuFlow, kState_240, 0);
}
