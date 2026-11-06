// Menu-flow state C_vt_003AC1F4 (g_menuFlow+0x2C8) (config/tu_split.csv tu 154, 0x69210-0x692AD,
// .CRT$XCU segment 147: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00069210  (NONMATCHING: esc509 145 -> 90: `switch (m_mode)` (the game's sub/je/dec/jne) and the b != 0 arm written first so OpenDetail lands after it; left: ours has no `and esp,-8` + push ecx frame (the W4A stand-ins' CVec2 frames are 4-aligned EBP frames here; calling OnMessage through a volatile CState* or an aligned HarnessEntry changed nothing), so no `this` spill and no shared EBX zero; older note: the game homes `this` in EDI with a stack spill, keeps a shared zero in EBX (cmp eax,ebx) and ESI for the choice screen; here `this` is ESI and zero EDI)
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
        if (b != 0) {
            if (b != 3)
                return;
            switch (m_mode) {
            case 0:
                g_menuFlow.SetState(kState_138, 0);
                m_mode = 0;
                return;
            case 1:
                mode = 1;
                break;
            default:
                return;
            }
            break;
        }
        OpenDetail(&DetailScreen(), ChoiceScreen().m_choiceA, ChoiceScreen().m_choiceB);
        m_mode = 1;
        return;

    default:
        return;
    }
    ChoiceScreen().Show(mode);
    m_mode = 0;
}
