// Menu-flow state C_vt_003AC12C (g_menuFlow+0xC0) (config/tu_split.csv tu 134, 0x67A90-0x67D10,
// .CRT$XCU segment 127: headers H1 H2 H3 H5 H4 H6 H7). p20_fe: the state's message handler
// (the helper at 0x67B40 and the rest of the TU are not decompiled yet).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"

void Func_67B40(int c);                                 // 0x00067B40 (c in EAX; same TU, not decompiled)
void __stdcall Func_77DC0(CScreenMgr *mgr);             // 0x00077DC0 (screens_011; mgr on the stack, ret 4)

// FUNCTION: 0x00067a90
// Slot 0: on enter, stamps the time and either goes on to state +0x4F0 (g_race+0x2D09C set) or
// releases the pads and clears the screen manager's flags.
void C_vt_003AC12C::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (b == 0)
            Func_67B40(c);
        break;

    case FLOW_MSG_ENTER:
        *(float *)m_data = g_audioTime;
        g_race.input.MarkActive(-1);
        if (*(bool *)((char *)&g_race + 0x2D09C)) {
            g_menuFlow.SetState(kState_4F0, 0);
        } else {
            g_race.input.ReleasePlayers();
            g_fe_5A375A = false;
            *((bool *)&g_screenMgr + 8) = false;
            *((bool *)&g_screenMgr + 9) = false;
            *((bool *)&g_screenMgr + 10) = false;
            *((bool *)&g_screenMgr + 11) = false;
            *((bool *)&g_screenMgr + 12) = false;
            Func_77DC0(&g_screenMgr);
        }
        break;

    case FLOW_MSG_INIT:
        *(int *)((char *)&g_screenMgr + 4) = 0;
        break;
    }
}
