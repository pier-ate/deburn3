// Menu-flow state of the list of games to join (CB3OnlineJoinGameState; screen CB3OnlineJoinGamePage).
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
#include "net/sessionhost.h"         // IsSessionHost
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/flowscreens.h"
#include "frontend/online/gameoptions.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/creategame.h"
#include "cg1/xnetlink.h"               // SetTitleKey
#include "game/eventrequest.h"
#include "frontend/onlineflowscreens.h"    // OpenPlayerStats
#include "frontend/online/reportplayer.h"
#include "gamemodes/modetext.h"             // FormatWithText (0x6D4C0)
#include "gamemodes/onlinemodeglobals.h"    // g_frontEndShared
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"                  // GetEventTrack, FindTrackIndex
#include "camera/tracktables.h"             // GetTrackRegion
#include "frontend/randomunlock.h"          // PickRandomCrashEvent

// FUNCTION: 0x0006d360 ?OnMessage@CB3OnlineJoinGameState@@
// Entering opens the list. A result of the screen (a) leads into the lobby of the chosen game or to another state, or it comes
// from the keyboard for the game's password.
void CB3OnlineJoinGameState::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3OnlineJoinGamePage *scr = (CB3OnlineJoinGamePage *)&g_screenMgr.m_onlineJoinGame;
    switch (msg) {
    case STATEMSG_ENTER:
        m_mode = MODE_LIST;
        g_onlineCarId = 0;
        g_onlineCarIdHi = 0;
        ((CB3OnlineJoinGamePage *)&g_screenMgr.m_onlineJoinGame)->Prepare(0, 0, 0, -1);
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case CFrontEndShared::RESULT_DONE:
            if (m_mode == MODE_LIST) {
                g_tourTrack = scr->m_trackId;
                g_onlineRaceType = scr->m_joinMode;
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
            }
            break;
        case CFrontEndShared::RESULT_BACK:
            if (m_mode != MODE_LIST)
                break;
            // fall through
        case CFrontEndShared::RESULT_LEAVE_LIST:
            g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
            break;
        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            scr->JoinWithPassword();
            break;
        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            scr->HideDialog();
            break;
        case CFrontEndShared::RESULT_FRIENDS_LIST:
            g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
            break;
        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            return;
        }
        break;
    }
}
