// Menu-flow state C_vt_003AC178 (g_menuFlow+0x138) (config/tu_split.csv tu 149, 0x69760-0x698C4,
// .CRT$XCU segment 142: headers H1 H2 H3 H5 H4 H6 H7).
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

// FUNCTION: 0x00069760
// A seven-entry menu on screen C_vt_003ABEE4 (g_screenMgr+0x2F0); each entry leads to a state.
void C_vt_003AC178::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        g_screenMgr.m_s02F0.m_selection = 0;
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_s02F0.Activate();
        if (c != 0)
            m_mode = c;
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            switch (g_screenMgr.m_s02F0.m_selection) {
            case 0: g_menuFlow.SetState(kState_2E8, 0); return;
            case 1: g_menuFlow.SetState(kState_318, 0); return;
            case 2: g_menuFlow.SetState(kState_2C8, 0); return;
            case 3: g_menuFlow.SetState(kState_338, 0); return;
            case 4: g_menuFlow.SetState(kState_3C8, 0); return;
            case 5: g_menuFlow.SetState(kState_478, 0); return;
            case 6: g_menuFlow.SetState(kState_290, 0); return;
            }
            g_menuFlow.SetState(kState_0C0, 0);
            break;

        case 3:
            if (m_mode == 1)
                g_menuFlow.SetState(kState_1A8, 1);
            else
                g_menuFlow.SetState(kState_0C0, 0);
            break;
        }
        break;
    }
}
