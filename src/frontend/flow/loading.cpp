// Menu-flow state of the loading screen (CB3LoadingState).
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

// FUNCTION: 0x00067840
// Shows the loading screen (CB3LoadingScreenPage, g_screenMgr+0xBFC). It never changes the state itself: CB3FrontEnd::Prepare
// does when the menus are loaded, CB3MenuFlowFSM::EnterFromGame or the game mode when the world of an event is. Leaving always
// sets g_eventState to EVENTSTATE_MENUS, also when an event follows.
void CB3LoadingState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        if (g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        g_eventState = EVENTSTATE_MENUS;
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_loadingScreen.Activate();
        break;
    }
}
