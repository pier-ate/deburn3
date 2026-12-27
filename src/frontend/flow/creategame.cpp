// Menu-flow state of making an online game (CB3OnlineGameCreateState): the game's settings (screen CB3OnlineGameCreateOptionsPageStorage), its options (screen
// CB3OnlineGameOptionsPageStorage), then the wait until the server has made it (screen CB3OnlineGameCreatePageStorage).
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

struct SFlowState1A8 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState1A8 *View1A8(CB3OnlineGameCreateState *s)
{
    return static_cast<SFlowState1A8 *>(static_cast<CState *>(s));
}

#define g_gameOptionsScreen (*(CB3OnlineGameOptionsPage *)&g_screenMgr.m_onlineGameOptions)     // 0x00564900 the game-setup screen

// A 64-bit id from its two halves (stored apart in the lobby records). Must be this union, not a shift.
static __forceinline CgsID JoinId(unsigned lo, unsigned hi)
{
    union { CgsID id; unsigned half[2]; } r;
    r.half[0] = lo;
    r.half[1] = hi;
    return r.id;
}

// FUNCTION: 0x0006d100 ?OnMessage@CB3OnlineGameCreateState@@
// The state's message handler: msg 0 clears the game's settings (the settings screen's m_game), msg 3 resets the
// lobby session and opens the settings screen, msg 5 acts on a screen's result (a): 0..2 go on to the next
// screen (m_mode: 0 settings, 1 options, 2 waiting; from there to the lobby state), 3 goes back.
// `kbd` is the settings screen. m_mode must be set before the ids.
void CB3OnlineGameCreateState::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3OnlineGameCreateOptionsPage *kbd = (CB3OnlineGameCreateOptionsPage *)&g_screenMgr.m_onlineGameCreateOptions;
    SLobbyGameInfo *game = &((CB3OnlineGameCreateOptionsPage *)&g_screenMgr.m_onlineGameCreateOptions)->m_game;
    switch (msg) {
    case 5:
        switch (a) {
        case 0:
        case 1:
        case 2:
            switch (View1A8(this)->m_mode) {
            case 2:
                g_netSession.SetGameID(g_netSession.m_lobby.m_userId);
                g_netSession.ClearBufferedMessages();
                {
                    const char *info = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
                    SetTitleKey(info == 0 ? 0 : info + 0x198);
                }
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
                break;
            case 1:
                g_onlineRaceType = game->m_mode;
                View1A8(this)->m_mode = 2;
                g_tourTrack = JoinId(game->m_trackLo, game->m_trackHi);
                g_tourEvent = JoinId(game->m_eventLo, game->m_eventHi);
                PrepareGameCreatePage(&g_screenMgr.m_onlineGameCreate, game);
                break;
            case 0:
                View1A8(this)->m_mode = 1;
                g_gameOptionsScreen.m_randomRegion = false;
                g_gameOptionsScreen.m_randomTrack = false;
                OpenOnlineGameOptions(game, &g_gameOptionsScreen, true);
                break;
            }
            break;
        case 3:
            switch (View1A8(this)->m_mode) {
            case 0:
            case 2:
                g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
                break;
            case 1:
                View1A8(this)->m_mode = 0;
                kbd->Activate();
                break;
            }
            break;
        case 0x1B:
            if (View1A8(this)->m_mode == 0)
                kbd->OnKeyboardDone();
            break;
        case 0x1A:
            if (View1A8(this)->m_mode == 0)
                kbd->ClearResult();
            break;
        case 0x19:
            return;
        }
        break;
    case 3:
        View1A8(this)->m_mode = 0;
        g_netSession.ClearAllPlayers();
        g_netSession.ResetNATStatusData();
        kbd->Activate();
        break;
    case 0:
        memset(game, 0, sizeof(*game));
        game->m_maxPlayers = 6;
        game->m_numLaps = 3;
        game->m_word18 = (game->m_word18 & 0xFF01FFFF) | 0x10000;      // m_redTeamInfiniteBoost = 1
        break;
    }
}
