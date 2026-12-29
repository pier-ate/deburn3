// Menu-flow state of the title film before the title screen (CB3TitleSequenceState).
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

// FUNCTION: 0x0006c280
// State at g_menuFlow+0x568. Entering it remembers the state it came from (no reader is known), stops the music and plays
// film 0, the title film, over the whole screen; when the film is over or was skipped, the title screen follows. The 1000
// seconds are only a length that no film reaches.
void CB3TitleSequenceState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        return;
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE_2:
            g_menuFlow.SetState(kMenuStateTitleScreen, 0);
            break;
        }
        return;
    case FLOW_MSG_ENTER:
        m_from = ((CState *)b)->m_id;
        g_musicPlayer.SetMode(MUSICMODE_NONE);
        g_screenMgr.m_playVideo.Show(TEXT_NONE, 0, true, 1000.0f);
        return;
    }
}
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
