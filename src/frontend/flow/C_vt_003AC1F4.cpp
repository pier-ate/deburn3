// Menu-flow state C_vt_003AC1F4 (g_menuFlow+0x2C8) (config/tu_split.csv tu 154, 0x69210-0x692AD,
// .CRT$XCU segment 147: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00069210
// Shows the choice screen (g_screenMgr+0x3294); accepting it opens the detail screen
// (g_screenMgr+0xFF8) for the two stored choices, "back" returns to state +0x138 or re-shows the
// choice screen in mode 1.
// esc511: ChoiceViewShow 0x89950 is called directly, not through the inline CChoiceView::Show
// forwarder: the provider realign (`and esp,-8`) counts aligned callees before inlining, so the
// forwarder hid one (esc54_names2 drift). Each arm makes its own Show call; the compiler merges the
// two tails and keeps the shared zero in EBX (a `mode` variable instead gave `test eax,eax`).
void C_vt_003AC1F4::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        ChoiceViewShow(&ChoiceScreen(), 0);
        m_mode = 0;
        return;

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
                ChoiceViewShow(&ChoiceScreen(), 1);
                m_mode = 0;
                return;
            }
            return;
        }
        OpenDetail(&DetailScreen(), ChoiceScreen().m_choiceA, ChoiceScreen().m_choiceB);
        m_mode = 1;
        return;
    }
}
