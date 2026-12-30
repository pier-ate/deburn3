// Menu-flow state of the PROGRESS screen, a part of the driver details (CB3MyBurnoutProgressState, g_menuFlow+0x2E8).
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

// FUNCTION: 0x00069160
// Shows screen CB3MyBurnoutProgressPage (g_screenMgr+0x1004). Accept goes on to the driver's statistics
// (CB3MyBurnoutStatsState), back returns to the driver details.
void CB3MyBurnoutProgressState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        g_screenMgr.m_myBurnoutProgress.m_selection = 0;
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutProgress.Show();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
            g_menuFlow.SetState(kMenuStateMyBurnoutStats, 0);
            break;
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
}
