// Menu-flow state of the online rankings (CB3OnlineRankingsState, g_menuFlow+0x6D8): the menu of the tables, the choice of a track
// or crash event with its own menu, a table, and the statistics of a player chosen in it. The list of friends can be opened
// from every screen; coming back from it reopens the screen that was up.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants184(float r) { return r * krPopupWidth; }
#include "frontend/onlineflowscreens.h"
#include "net/netsession.h"
#include "frontend/online/rankings.h"

typedef CB3OnlineRecordsDisplayMenuPage TablePage;      // for the numbers of its boards

// One handler for the results of each screen. `noinline` must stay.
__declspec(noinline) bool RankingsErrorResult(int result);
__declspec(noinline) bool RankingsTableResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsTrackTableResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsCrashTableResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsChoiceResult(CB3OnlineRankingsState *state, int result);
__declspec(noinline) bool RankingsTrackMenuResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsMenuResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsCrashMenuResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsStatsResult(int result, CB3OnlineRankingsState *state);

static inline COnlineScreenSelection *SelectionScreen()
{
    return reinterpret_cast<COnlineScreenSelection *>(&g_screenMgr.m_onlineSelectTrack);
}

// The menus of a track's tables and of a crash event's tables. Both work with one class (their function table is shared).
static inline CB3OnlineCrashRecordsMenuPage *TrackMenuScreen()
{
    return reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu);
}

static inline CB3OnlineCrashRecordsMenuPage *CrashMenuScreen()
{
    return reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu);
}

static inline CB3OnlineRankingsMenuPage *MenuScreen()
{
    return reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu);
}

// FUNCTION: 0x0006f350
// The menu: every entry opens a table of its own, only the last one the choice of a track or crash event.
bool RankingsMenuResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    default:
        switch (MenuScreen()->m_list.pos) {
        case CB3OnlineRankingsState::ENTRY_TOP_DRIVERS:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TOP_DRIVERS, 0);
            state->m_mode = CB3OnlineRankingsState::MODE_TABLE;
            return true;
        case CB3OnlineRankingsState::ENTRY_CRASH_MASTERS:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_CRASH_MASTERS, 0);
            state->m_mode = CB3OnlineRankingsState::MODE_TABLE;
            return true;
        case CB3OnlineRankingsState::ENTRY_TAKEDOWNS:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_ONLINE_TAKEDOWNS, 0);
            state->m_mode = CB3OnlineRankingsState::MODE_TABLE;
            return true;
        case CB3OnlineRankingsState::ENTRY_ONCOMING:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_ONCOMING, 0);
            state->m_mode = CB3OnlineRankingsState::MODE_TABLE;
            return true;
        case CB3OnlineRankingsState::ENTRY_DRIFT:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_DRIFT, 0);
            state->m_mode = CB3OnlineRankingsState::MODE_TABLE;
            return true;
        case CB3OnlineRankingsState::ENTRY_BY_EVENT:
            SelectionScreen()->Prepare();
            state->m_mode = CB3OnlineRankingsState::MODE_CHOICE;
            return true;
        }
        break;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f470
// The choice was made: opens the menu for the track or for the crash event.
bool RankingsChoiceResult(CB3OnlineRankingsState *state, int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineRankingsState::MODE_MENU;
        reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu)->Activate();
        return true;
    }
    if (SelectionScreen()->m_kind == COnlineScreenSelection::ROW_TRACK) {
        state->m_mode = CB3OnlineRankingsState::MODE_TRACK_MENU;
        reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Open(SelectionScreen()->m_track);
        return true;
    }
    state->m_mode = CB3OnlineRankingsState::MODE_CRASH_MENU;
    reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Activate(SelectionScreen()->m_crashEvent);
    return true;
}

// FUNCTION: 0x0006f500
// The track's menu of two entries: opens the table of the takedowns or of the lap times on the track.
bool RankingsTrackMenuResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case CFrontEndShared::RESULT_BACK:
        SelectionScreen()->Prepare();
        state->m_mode = CB3OnlineRankingsState::MODE_CHOICE;
        return true;
    }
    int entry = TrackMenuScreen()->m_list.pos - CB3OnlineRankingsState::ENTRY_LAP_TIME;
    CgsID track = SelectionScreen()->m_track;
    if (entry != 0)
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TRACK_TAKEDOWNS, track);
    else
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_LAP_TIME, track);
    state->m_mode = CB3OnlineRankingsState::MODE_TRACK_TABLE;
    return true;
}

// FUNCTION: 0x0006f590
// The crash event's menu of two entries: opens the table of the crashes or of the team crushes.
bool RankingsCrashMenuResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_BACK:
        SelectionScreen()->Prepare();
        state->m_mode = CB3OnlineRankingsState::MODE_CHOICE;
        return true;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    }
    int entry = CrashMenuScreen()->m_list.pos - CB3OnlineRankingsState::ENTRY_TEAM_CRUSH;
    CgsID crashEvent = SelectionScreen()->m_crashEvent;
    if (entry != 0)
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_CRASH, crashEvent);
    else
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TEAM_CRUSH, crashEvent);
    state->m_mode = CB3OnlineRankingsState::MODE_CRASH_TABLE;
    return true;
}

// FUNCTION: 0x0006f620
// The table of a track: accept shows the chosen player's statistics, back returns to the track's menu.
bool RankingsTrackTableResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_PLAYER_STATS:
        state->m_returnMode = CB3OnlineRankingsState::MODE_TRACK_TABLE;
        OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, reinterpret_cast<CB3OnlineRecordsDisplayMenuPage *>(&g_screenMgr.m_onlineRecordsDisplayMenu)->m_name);
        state->m_mode = CB3OnlineRankingsState::MODE_STATISTICS;
        return true;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineRankingsState::MODE_TRACK_MENU;
        reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Open(SelectionScreen()->m_track);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f690
// The table of a crash event, as above.
bool RankingsCrashTableResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_PLAYER_STATS:
        state->m_returnMode = CB3OnlineRankingsState::MODE_CRASH_TABLE;
        OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, reinterpret_cast<CB3OnlineRecordsDisplayMenuPage *>(&g_screenMgr.m_onlineRecordsDisplayMenu)->m_name);
        state->m_mode = CB3OnlineRankingsState::MODE_STATISTICS;
        return true;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineRankingsState::MODE_CRASH_MENU;
        reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Activate(SelectionScreen()->m_crashEvent);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f700
// A table opened from the first menu, as above.
bool RankingsTableResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case CFrontEndShared::RESULT_PLAYER_STATS:
        state->m_returnMode = CB3OnlineRankingsState::MODE_TABLE;
        OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, reinterpret_cast<CB3OnlineRecordsDisplayMenuPage *>(&g_screenMgr.m_onlineRecordsDisplayMenu)->m_name);
        state->m_mode = CB3OnlineRankingsState::MODE_STATISTICS;
        return true;
    case CFrontEndShared::RESULT_FRIENDS_LIST:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case CFrontEndShared::RESULT_BACK:
        state->m_mode = CB3OnlineRankingsState::MODE_MENU;
        reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu)->Activate();
        break;
    }
    return true;
}

// FUNCTION: 0x0006f760
// The error message (MODE_ERROR) was answered: to the online menu. Its only cause, a failed OpenRankQuery, never happens.
bool RankingsErrorResult(int result)
{
    if (result != CFrontEndShared::RESULT_FRIENDS_LIST) {
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        return true;
    }
    g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
    return true;
}

// FUNCTION: 0x0006f7a0
// The statistics were closed: reopens the table they were called from.
bool RankingsStatsResult(int result, CB3OnlineRankingsState *state)
{
    if (result != CFrontEndShared::RESULT_FRIENDS_LIST) {
        state->m_mode = state->m_returnMode;
        switch (state->m_returnMode) {
        case CB3OnlineRankingsState::MODE_CRASH_TABLE: {
            CgsID crashEvent = SelectionScreen()->m_crashEvent;
            switch (CrashMenuScreen()->m_list.pos) {
            case CB3OnlineRankingsState::ENTRY_TEAM_CRUSH:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TEAM_CRUSH, crashEvent);
                return true;
            case CB3OnlineRankingsState::ENTRY_CRASH:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_CRASH, crashEvent);
                return true;
            }
            break;
        }
        case CB3OnlineRankingsState::MODE_TRACK_TABLE: {
            CgsID track = SelectionScreen()->m_track;
            switch (TrackMenuScreen()->m_list.pos) {
            case CB3OnlineRankingsState::ENTRY_LAP_TIME:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_LAP_TIME, track);
                return true;
            case CB3OnlineRankingsState::ENTRY_TRACK_TAKEDOWNS:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TRACK_TAKEDOWNS, track);
                return true;
            }
            break;
        }
        case CB3OnlineRankingsState::MODE_TABLE:
            switch (MenuScreen()->m_list.pos) {
            case CB3OnlineRankingsState::ENTRY_TOP_DRIVERS:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TOP_DRIVERS, 0);
                return true;
            case CB3OnlineRankingsState::ENTRY_CRASH_MASTERS:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_CRASH_MASTERS, 0);
                return true;
            case CB3OnlineRankingsState::ENTRY_TAKEDOWNS:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_ONLINE_TAKEDOWNS, 0);
                return true;
            case CB3OnlineRankingsState::ENTRY_ONCOMING:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_ONCOMING, 0);
                return true;
            case CB3OnlineRankingsState::ENTRY_DRIFT:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_DRIFT, 0);
                return true;
            }
            break;
        }
    } else {
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
    }
    return true;
}

// FUNCTION: 0x0006f900
// Entering opens the lobby's rank query and the menu, or the screen that was up when the list of friends was opened; leaving
// closes the query. A result goes to the handler of the screen that is up.
// "PS2.en" is the name of the rankings on EA's server, the Xbox game uses it too. OpenRankQuery always returns true, so that the error
// message is never seen; its text (TEXT_LOBBY_KICKED_FROM_ROOM, with an OK) belongs to something else.
void CB3OnlineRankingsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        m_mode = MODE_MENU;
        return;
    case FLOW_MSG_ENTER:
        // Back from the list of friends: reopen the screen that was up.
        if (((CState *)b)->m_id == kMenuStateOnlineBuddies) {
            if (!g_netSession.m_lobby.OpenRankQuery("PS2.en"))
                goto error;
            switch (m_mode) {
            case MODE_CHOICE:
                SelectionScreen()->Prepare();
                return;
            case MODE_TRACK_MENU:
                reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Open(SelectionScreen()->m_track);
                return;
            case MODE_CRASH_MENU:
                CrashMenuScreen()->Activate(SelectionScreen()->m_crashEvent);
                return;
            case MODE_TABLE:
                switch (MenuScreen()->m_list.pos) {
                case ENTRY_CRASH_MASTERS:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_CRASH_MASTERS, 0);
                    return;
                case ENTRY_TAKEDOWNS:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_ONLINE_TAKEDOWNS, 0);
                    return;
                case ENTRY_ONCOMING:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_ONCOMING, 0);
                    return;
                case ENTRY_DRIFT:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_DRIFT, 0);
                    return;
                default:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TOP_DRIVERS, 0);
                    return;
                }
            case MODE_TRACK_TABLE: {
                CgsID track = SelectionScreen()->m_track;
                switch (TrackMenuScreen()->m_list.pos) {
                case ENTRY_LAP_TIME:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_LAP_TIME, track);
                    break;
                default:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TRACK_TAKEDOWNS, track);
                    break;
                }
                return;
            }
            case MODE_CRASH_TABLE: {
                CgsID crashEvent = SelectionScreen()->m_crashEvent;
                switch (CrashMenuScreen()->m_list.pos) {
                case ENTRY_TEAM_CRUSH:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_TEAM_CRUSH, crashEvent);
                    break;
                default:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, TablePage::BOARD_CRASH, crashEvent);
                    break;
                }
                return;
            }
            case MODE_STATISTICS:
                OpenPlayerStats(&g_screenMgr.m_onlinePlayerStats, reinterpret_cast<CB3OnlineRecordsDisplayMenuPage *>(&g_screenMgr.m_onlineRecordsDisplayMenu)->m_name);
                return;
            case MODE_ERROR:
                return;
            default:
                goto activate;
            }
        }
        if (!g_netSession.m_lobby.OpenRankQuery("PS2.en")) {
        error:
            m_mode = MODE_ERROR;
            g_screenMgr.m_error.Show(TEXT_ERROR_TITLE, TEXT_LOBBY_KICKED_FROM_ROOM, MSGBOX_OK);
            return;
        }
        m_mode = MODE_MENU;
    activate:
        MenuScreen()->Activate();
        return;
    case FLOW_MSG_LEAVE:
        g_netSession.m_lobby.CloseRankQuery();
        return;
    case FLOW_MSG_RESULT:
        switch (m_mode) {
        case MODE_MENU:
            RankingsMenuResult(b, this);
            return;
        case MODE_CHOICE:
            RankingsChoiceResult(this, b);
            return;
        case MODE_TRACK_MENU:
            RankingsTrackMenuResult(b, this);
            return;
        case MODE_CRASH_MENU:
            RankingsCrashMenuResult(b, this);
            return;
        case MODE_TABLE:
            RankingsTableResult(b, this);
            return;
        case MODE_TRACK_TABLE:
            RankingsTrackTableResult(b, this);
            return;
        case MODE_CRASH_TABLE:
            RankingsCrashTableResult(b, this);
            return;
        case MODE_ERROR:
            RankingsErrorResult(b);
            return;
        case MODE_STATISTICS:
            RankingsStatsResult(b, this);
            return;
        }
        return;
    }
}
