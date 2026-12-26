// Menu-flow state C_vt_003AC1DC (g_menuFlow+0x380) (config/tu_split.csv tu 139,
// 0x68C50-0x68CF1, .CRT$XCU segment 132: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "frontend/flow.h"
#include "core/conv.h"

// FUNCTION: 0x00068c50
// esc22: case 0x19 held dead code in the original. A label whose arm is non-empty at switch lowering is kept
// (4 labels -> byte-index jump table over 3..0x1B; an empty `break` arm is dropped -> compare chain), and the
// eliminated double-class temp is this function's own W object: with the three aligned screen callees that
// makes 4 W, so the virtual realigns (`and esp,-8; push ecx`, R7b). CONV_ALIGN_NEED stands in for that code.
// Shows screen C_vt_003AC09C (g_screenMgr+0x180C) and forwards its results 0x1A/0x1B back to it.
void C_vt_003AC1DC::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s180C.Show();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            g_menuFlow.SetState(kState_338, 0);
            return;
        case 0x19:
            CONV_ALIGN_NEED();
            break;
        case 0x1B:      // the game's arm order (0x68C9B before 0x68CA7; switchcheck.py ARMORDER: the harness
            g_screenMgr.m_s180C.Func_7EE90();   // masks call targets, so 0x1A/0x1B's arms crossed still matched)
            return;
        case 0x1A:
            g_screenMgr.m_s180C.Func_7EF80();
            return;
        }
        break;
    }
}
