// Menu-flow state of making an online game (CB3OnlineGameCreateState): the game's settings (screen CB3OnlineGameCreateOptionsPage), its options (screen
// CB3OnlineGameOptionsPage), then the wait until the server has made it (screen CB3OnlineGameCreatePage).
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
// The start of the program clears the game's settings (the settings screen's m_game); entering resets the lobby session and
// opens the settings screen. A screen's result (a) goes on to the next screen, from the last one to the game's lobby, or back.
// `settings` is the settings screen. m_mode must be set before the ids.
void CB3OnlineGameCreateState::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3OnlineGameCreateOptionsPage *settings = (CB3OnlineGameCreateOptionsPage *)&g_screenMgr.m_onlineGameCreateOptions;
    SLobbyGameInfo *game = &((CB3OnlineGameCreateOptionsPage *)&g_screenMgr.m_onlineGameCreateOptions)->m_game;
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (a) {
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE:
        case CFrontEndShared::RESULT_DONE_2:
            switch (m_mode) {
            case MODE_WAITING:
                // The lobby has made the game: into its own lobby. The title key is 32 bytes of the maker's record with
                // the lobby, from SLobbyUser::m_machineAddress (+0x198) on; nothing reads its bytes.
                g_netSession.SetGameID(g_netSession.m_lobby.m_gameId);
                g_netSession.ClearBufferedMessages();
                {
                    const char *info = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
                    SetTitleKey(info == 0 ? 0 : info + 0x198);
                }
                g_menuFlow.SetState(kMenuStateOnlineLobby, 0);
                break;
            case MODE_OPTIONS:
                g_onlineRaceType = game->m_mode;
                m_mode = MODE_WAITING;
                g_tourTrack = JoinId(game->m_trackLo, game->m_trackHi);
                g_tourEvent = JoinId(game->m_eventLo, game->m_eventHi);
                PrepareGameCreatePage(&g_screenMgr.m_onlineGameCreate, game);
                break;
            case MODE_SETTINGS:
                m_mode = MODE_OPTIONS;
                g_gameOptionsScreen.m_randomRegion = false;
                g_gameOptionsScreen.m_randomTrack = false;
                OpenOnlineGameOptions(game, &g_gameOptionsScreen, true);
                break;
            }
            break;
        case CFrontEndShared::RESULT_BACK:
            switch (m_mode) {
            case MODE_SETTINGS:
            case MODE_WAITING:
                g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
                break;
            case MODE_OPTIONS:
                m_mode = MODE_SETTINGS;
                settings->Activate();
                break;
            }
            break;
        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            if (m_mode == MODE_SETTINGS)
                settings->OnKeyboardDone();
            break;
        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            if (m_mode == MODE_SETTINGS)
                settings->CloseKeyboard();
            break;
        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            return;
        }
        break;
    case STATEMSG_ENTER:
        m_mode = MODE_SETTINGS;
        g_netSession.ClearAllPlayers();
        g_netSession.ResetNATStatusData();
        settings->Activate();
        break;
    case STATEMSG_INIT:
        memset(game, 0, sizeof(*game));
        game->m_maxPlayers = 6;
        game->m_numLaps = 3;
        game->m_word18 = (game->m_word18 & 0xFF01FFFF) | 0x10000;      // m_redTeamInfiniteBoost = 1
        break;
    }
}
