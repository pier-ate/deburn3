// Menu-flow state that shows the title of the result after an event (CB3EventFinishedState, g_menuFlow+0x210).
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
#include "frontend/flowviews.h"
#include "frontend/loadscreen.h"
#include "core/conv.h"

// FUNCTION: 0x000672c0
// The title ("1st PLACE" ..) belongs to a race. A crash event has shown its own aftermath already, before it entered this
// state, so it goes straight on.
void CB3EventFinishedState::OnMessage(int msg, int a, int b, int c)
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (g_game.IsCrashMode()) {
            g_eventState = EVENTSTATE_ENDED;
            g_menuFlow.SetState(kMenuStateLoading, 0);
        } else {
            g_screenMgr.m_eventFinished.Activate();
        }
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_2:
            FlowGoToResults();
            break;
        }
        return;
    }
}

// FUNCTION: 0x00067330
// What follows the title: the results; or, when there is a replay and its world is still being loaded, the loading screen, from
// which CB3MenuFlowFSM::EnterFromGame opens the replay. (The name is misleading: no end of a session is looked for.)
void FlowGoToResults()
{
    if (g_frontEndRequest.m_canReplay && g_frontEndShared.m_loading) {
        g_eventState = EVENTSTATE_ENDED;
        g_menuFlow.SetState(kMenuStateLoading, 0);
        return;
    }
    ChangeState(&g_menuFlow, kMenuStatePostEvent, 0);
}
