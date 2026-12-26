// Menu-flow states C_vt_003AC100 (g_menuFlow+0xA8), C_vt_003AC1B4 (+0x548) and C_vt_003AC160
// (+0x18) (config/tu_split.csv tu 132, 0x67760-0x67879, .CRT$XCU segment 125: headers H1 H2 H3
// H5 H4 H6 H7).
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
#include "core/rdataconst.h"
#include "frontend/flow.h"

// FUNCTION: 0x00067760
// The debug/cheat menu (screen C_vt_003ABF74, g_screenMgr+0xC0); "accept" or "back" go to +0x90.
void C_vt_003AC100::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_s00C0.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            g_menuFlow.SetState(kState_090, 0);
            break;
        case 3:
            g_menuFlow.SetState(kState_090, 0);
            break;
        }
        break;
    }
}
