// Menu-flow state of the list of games to join (CB3OnlineJoinGameState; screen CB3OnlineJoinGamePageStorage).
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
#include "frontend/onlineflowscreens.h"    // OnlineListOpenOn
#include "frontend/online/reportplayer.h"
#include "gamemodes/modetext.h"             // FormatWithText (0x6D4C0)
#include "gamemodes/modec.h"                // g_feFade
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"                  // GetEventTrack, FindTrackIndex
#include "camera/tracktables.h"             // GetTrackRegion
#include "frontend/randomunlock.h"          // PickRandomCrashEvent

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

struct SFlowState144 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState144 *View144(CB3OnlineJoinGameState *s)
{
    return static_cast<SFlowState144 *>(static_cast<CState *>(s));
}

// FUNCTION: 0x0006d360 ?OnMessage@CB3OnlineJoinGameState@@
// The state's message handler: msg 3 opens the list, msg 5 maps a result of the screen (a) to the next state (1: into
// the lobby of the chosen game) or to the keyboard for the game's password (0x1B typed, 0x1A left).
void CB3OnlineJoinGameState::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3OnlineJoinGamePage *scr = (CB3OnlineJoinGamePage *)&g_screenMgr.m_onlineJoinGame;
    switch (msg) {
    case 3:
        View144(this)->m_mode = 0;
        g_onlineCarId = 0;
        g_onlineCarIdHi = 0;
        ((CB3OnlineJoinGamePage *)&g_screenMgr.m_onlineJoinGame)->Prepare(0, 0, 0, -1);
        break;
    case 5:
        switch (a) {
        case 1:
            if (View144(this)->m_mode == 0) {
                ((unsigned *)&g_tourTrack)[0] = FieldAt<unsigned>(scr, 8);
                ((unsigned *)&g_tourTrack)[1] = FieldAt<unsigned>(scr, 0xC);
                g_onlineRaceType = FieldAt<int>(scr, 0x34);
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
            }
            break;
        case 3:
            if (View144(this)->m_mode != 0)
                break;
            // fall through
        case 0x18:
            g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
            break;
        case 0x1B:
            scr->JoinWithPassword();
            break;
        case 0x1A:
            scr->HideDialog();
            break;
        case 0x24:
            g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
            break;
        case 0x19:
            return;
        }
        break;
    }
}
