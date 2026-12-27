// Menu-flow state of the online rankings (CB3OnlineRankingsState, g_menuFlow+0x6D8). +0x18 says which screen is shown: 0 the menu,
// 1 the choice of a track or crash event, 2 and 3 the menu for that track or event, 4 to 6 the table opened from 0, 2
// or 3, 7 an error message, 8 a player's statistics; +0x19 is the table to go back to from 8.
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
#include "net/netsession_min.h"

// One handler per sub-state for the shown screen's results. `noinline` must stay.
__declspec(noinline) bool RankingsErrorResult(int result);
__declspec(noinline) bool RankingsTableResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsTrackTableResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsCrashTableResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsChoiceResult(CB3OnlineRankingsState *state, int result);
__declspec(noinline) bool RankingsTrackMenuResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsMenuResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsCrashMenuResult(int result, CB3OnlineRankingsState *state);
__declspec(noinline) bool RankingsStatsResult(int result, CB3OnlineRankingsState *state);

struct SFlowState108 : CState
{
    char m_mode;                        // +0x18
    char m_pick;                        // +0x19
};

static inline SFlowState108 *View(CB3OnlineRankingsState *s)
{
    return static_cast<SFlowState108 *>(static_cast<CState *>(s));
}

static inline COnlineScreenSelection *SelectionScreen()
{
    return reinterpret_cast<COnlineScreenSelection *>(&g_screenMgr.m_onlineSelectTrack);
}

static inline CB3OnlineCrashRecordsMenuPage *VehicleScreenA()
{
    return reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu);
}

static inline CB3OnlineCrashRecordsMenuPage *VehicleScreenB()
{
    return reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu);
}

static inline CB3OnlineRankingsMenuPage *MenuScreen()
{
    return reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu);
}

// FUNCTION: 0x0006f350
// The menu: entries 0..4 open a table of their own, entry 5 the choice of a track or crash event.
bool RankingsMenuResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    default:
        switch (MenuScreen()->m_list.pos) {
        case 0:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 0, 0);
            View(state)->m_mode = 4;
            return true;
        case 1:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 1, 0);
            View(state)->m_mode = 4;
            return true;
        case 2:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 2, 0);
            View(state)->m_mode = 4;
            return true;
        case 3:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 3, 0);
            View(state)->m_mode = 4;
            return true;
        case 4:
            PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 4, 0);
            View(state)->m_mode = 4;
            return true;
        case 5:
            SelectionScreen()->Prepare();
            View(state)->m_mode = 1;
            return true;
        }
        break;
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case 3:
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f470
// The choice was made: opens the menu for the track (m_kind == 1) or for the crash event.
bool RankingsChoiceResult(CB3OnlineRankingsState *state, int result)
{
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu)->Activate();
        return true;
    }
    if (SelectionScreen()->m_kind == COnlineScreenSelection::ROW_TRACK) {
        View(state)->m_mode = 2;
        reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Open(SelectionScreen()->m_track);
        return true;
    }
    View(state)->m_mode = 3;
    reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Activate(SelectionScreen()->m_crashEvent);
    return true;
}

// FUNCTION: 0x0006f500
// The track's menu of two entries: opens table 5 or 6 for the track.
bool RankingsTrackMenuResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case 3:
        SelectionScreen()->Prepare();
        View(state)->m_mode = 1;
        return true;
    }
    int p = VehicleScreenA()->m_list.pos - 1;
    CgsID v = SelectionScreen()->m_track;
    if (p != 0)
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 5, v);
    else
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 6, v);
    View(state)->m_mode = 5;
    return true;
}

// FUNCTION: 0x0006f590
// The crash event's menu of two entries: opens table 7 or 8 for the event.
bool RankingsCrashMenuResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case 3:
        SelectionScreen()->Prepare();
        View(state)->m_mode = 1;
        return true;
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    }
    int p = VehicleScreenB()->m_list.pos - 1;
    CgsID v = SelectionScreen()->m_crashEvent;
    if (p != 0)
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 7, v);
    else
        PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 8, v);
    View(state)->m_mode = 6;
    return true;
}

// FUNCTION: 0x0006f620
// The table of a track: 0x2C shows the chosen player's statistics, 3 goes back to the track's menu.
bool RankingsTrackTableResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case 0x2c:
        View(state)->m_pick = 5;
        OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, (char *)&g_screenMgr.m_onlineRecordsDisplayMenu + 4);
        View(state)->m_mode = 8;
        return true;
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case 3:
        View(state)->m_mode = 2;
        reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Open(SelectionScreen()->m_track);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f690
// The table of a crash event, as above.
bool RankingsCrashTableResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case 0x2c:
        View(state)->m_pick = 6;
        OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, (char *)&g_screenMgr.m_onlineRecordsDisplayMenu + 4);
        View(state)->m_mode = 8;
        return true;
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case 3:
        View(state)->m_mode = 3;
        reinterpret_cast<CB3OnlineCrashRecordsMenuPage *>(&g_screenMgr.m_onlineTrackRecordsMenu)->Activate(SelectionScreen()->m_crashEvent);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f700
// A table opened from the first menu, as above.
bool RankingsTableResult(int result, CB3OnlineRankingsState *state)
{
    switch (result) {
    case 0x2c:
        View(state)->m_pick = 4;
        OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, (char *)&g_screenMgr.m_onlineRecordsDisplayMenu + 4);
        View(state)->m_mode = 8;
        return true;
    case 0x24:
        g_menuFlow.SetState(kMenuStateOnlineBuddies, 1);
        return true;
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<CB3OnlineRankingsMenuPage *>(&g_screenMgr.m_onlineRankingsMenu)->Activate();
        break;
    }
    return true;
}

// FUNCTION: 0x0006f760
bool RankingsErrorResult(int result)
{
    if (result != 0x24) {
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
    if (result != 0x24) {
        View(state)->m_mode = View(state)->m_pick;
        switch (View(state)->m_pick) {
        case 6: {
            CgsID v = SelectionScreen()->m_crashEvent;
            switch (VehicleScreenB()->m_list.pos) {
            case 1:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 8, v);
                return true;
            case 0:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 7, v);
                return true;
            }
            break;
        }
        case 5: {
            CgsID v = SelectionScreen()->m_track;
            switch (VehicleScreenA()->m_list.pos) {
            case 1:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 6, v);
                return true;
            case 0:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 5, v);
                return true;
            }
            break;
        }
        case 4:
            switch (MenuScreen()->m_list.pos) {
            case 0:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 0, 0);
                return true;
            case 1:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 1, 0);
                return true;
            case 2:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 2, 0);
                return true;
            case 3:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 3, 0);
                return true;
            case 4:
                PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 4, 0);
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
// Message handler. msg 0 resets the sub-state, 2 closes the rank query, 3 is "state entered"
// (b points at the message: its +8 is the entered state's id) and opens the screen for the
// sub-state, 5 forwards the result code to the per-sub-state handler.
void CB3OnlineRankingsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case 0:
        View(this)->m_mode = 0;
        return;
    case 3:
        if (*(const CgsID *)(b + 8) == kMenuStateOnlineBuddies) {
            if (!g_netSession.m_lobby.OpenRankQuery("PS2.en"))
                goto error;
            switch (View(this)->m_mode) {
            case 1:
                SelectionScreen()->Prepare();
                return;
            case 2:
                reinterpret_cast<CB3OnlineTrackRecordsMenuPage *>(&g_screenMgr.m_onlineCrashRecordsMenu)->Open(SelectionScreen()->m_track);
                return;
            case 3:
                VehicleScreenB()->Activate(SelectionScreen()->m_crashEvent);
                return;
            case 4:
                switch (MenuScreen()->m_list.pos) {
                case 1:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 1, 0);
                    return;
                case 2:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 2, 0);
                    return;
                case 3:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 3, 0);
                    return;
                case 4:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 4, 0);
                    return;
                default:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 0, 0);
                    return;
                }
            case 5: {
                CgsID v = SelectionScreen()->m_track;
                switch (VehicleScreenA()->m_list.pos) {
                case 1:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 6, v);
                    break;
                default:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 5, v);
                    break;
                }
                return;
            }
            case 6: {
                CgsID v = SelectionScreen()->m_crashEvent;
                switch (VehicleScreenB()->m_list.pos) {
                case 1:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 8, v);
                    break;
                default:
                    PrepareRecordsDisplayPage(&g_screenMgr.m_onlineRecordsDisplayMenu, 7, v);
                    break;
                }
                return;
            }
            case 8:
                OnlineListOpenOn(&g_screenMgr.m_onlinePlayerStats, (char *)&g_screenMgr.m_onlineRecordsDisplayMenu + 4);
                return;
            case 7:
                return;
            default:
                goto activate;
            }
        }
        if (!g_netSession.m_lobby.OpenRankQuery("PS2.en")) {
        error:
            View(this)->m_mode = 7;
            g_screenMgr.m_error.Show(0x81, 0x44F, 2);
            return;
        }
        View(this)->m_mode = 0;
    activate:
        MenuScreen()->Activate();
        return;
    case 2:
        g_netSession.m_lobby.CloseRankQuery();
        return;
    case 5:
        switch (View(this)->m_mode) {
        case 0:
            RankingsMenuResult(b, this);
            return;
        case 1:
            RankingsChoiceResult(this, b);
            return;
        case 2:
            RankingsTrackMenuResult(b, this);
            return;
        case 3:
            RankingsCrashMenuResult(b, this);
            return;
        case 4:
            RankingsTableResult(b, this);
            return;
        case 5:
            RankingsTrackTableResult(b, this);
            return;
        case 6:
            RankingsCrashTableResult(b, this);
            return;
        case 7:
            RankingsErrorResult(b);
            return;
        case 8:
            RankingsStatsResult(b, this);
            return;
        }
        return;
    }
}
