// Menu-flow state C_vt_003AC1F4 (g_menuFlow+0x2C8) (config/tu_split.csv tu 154, 0x69210-0x692AD,
// .CRT$XCU segment 147: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00069210  (NONMATCHING: register allocation only. The frame now matches (the callee stand-ins carry aligned locals, see harness/frontend/flow/w4a_align.h); the game homes `this` in EDI with a stack spill, keeps a shared zero in EBX (cmp eax,ebx) and ESI for the choice screen; here `this` is ESI and zero EDI)
// Shows the choice screen (g_screenMgr+0x3294); accepting it opens the detail screen
// (g_screenMgr+0xFF8) for the two stored choices, "back" returns to state +0x138 or re-shows the
// choice screen in mode 1.
void C_vt_003AC1F4::OnMessage(int msg, int a, int b, int c)
{
    int mode;
    switch (msg) {
    case FLOW_MSG_ENTER:
        mode = 0;
        break;

    case FLOW_MSG_RESULT:
        if (b == 0) {
            OpenDetail(&DetailScreen(), ChoiceScreen().m_choiceA, ChoiceScreen().m_choiceB);
            m_mode = 1;
            return;
        }
        if (b != 3)
            return;
        if (m_mode == 0) {
            g_menuFlow.SetState(kState_138, 0);
            m_mode = 0;
            return;
        }
        if (m_mode != 1)
            return;
        mode = 1;
        break;

    default:
        return;
    }
    ChoiceScreen().Show(mode);
    m_mode = 0;
}
