// Menu-flow state of the debug unlock menu (CB3MyBurnoutDevelopmentState).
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
#include "frontend/flowscreens.h"
#include "frontend/frontendrequest.h"
#include "gamemodes/savestate.h"        // g_memCardMaster

// FUNCTION: 0x00067d80
// The debug unlock menu (CB3MyBurnoutDevelopmentPage, g_screenMgr+0xF14). Choices 2 and 3 show the awards of a
// race or of a crash event (CB3AwardPresentationState); anything else, or "back", returns to the driver details. Choice 2 must have its own SetState and return.
void CB3MyBurnoutDevelopmentState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutDevelopment.m_startPos = 0;
        g_screenMgr.m_myBurnoutDevelopment.m_target = 0;
        g_screenMgr.m_myBurnoutDevelopment.m_goal = 0;
        g_screenMgr.m_myBurnoutDevelopment.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 2:
            switch (g_screenMgr.m_myBurnoutDevelopment.m_startPos) {
            case 2:
                g_frontEndRequest.m_crashEvent = false;
                g_frontEndRequest.m_countsForProfile = true;
                g_frontEndRequest.m_statRows = 9;
                g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
                return;
            case 3:
                g_frontEndRequest.m_crashEvent = true;
                g_frontEndRequest.m_countsForProfile = true;
                g_frontEndRequest.m_statRows = 0;
                break;
            default:
                g_menuFlow.SetState(kMenuStateMyBurnout, 0);
                return;
            }
            g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
            break;

        case 3:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
}
