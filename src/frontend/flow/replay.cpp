// The menu flow's state of a replay (CB3ReplayState): shows the replay screen
// (g_screenMgr.m_replay). When the replay has run to its end it starts over: the world is loaded again (m_loading), the state
// closes the screen and goes to the loading screen, and CB3MenuFlowFSM::EnterFromGame comes back here. When the player leaves
// the replay the results follow.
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
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/flowviews.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/crasheventpick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"

// FUNCTION: 0x0006c180
void CB3ReplayState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        ScreenRefresh(false, &g_screenMgr.m_replay);
        return;
    case STATEMSG_UPDATE:
        if (g_frontEndShared.m_loading) {
            if (g_frontEndShared.m_screen)
                g_frontEndShared.Reset();
            g_eventState = EVENTSTATE_ENDED;
            g_menuFlow.SetState(kMenuStateLoading, 0);
        }
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_2:
            g_menuFlow.SetState(kMenuStatePostEvent, 0);
            break;
        }
        return;
    }
}
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
