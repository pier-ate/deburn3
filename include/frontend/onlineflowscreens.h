// Declarations used by the menu-flow states CB3OnlineRankingsState / CB3OnlineMenuState / CB3OnlineOpenConnectionState:
// functions of the online screens.
#ifndef FRONTEND_ONLINEFLOWSCREENS_H
#define FRONTEND_ONLINEFLOWSCREENS_H

#include "frontend/flow.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/felist.h"            // CFeListPos
#include "frontend/menuoption.h"        // COption

// g_screenMgr+0xC9C0 (CB3OnlineSelectTrackPage): the online records screen picks a track of one of the three
// regions or a crash event. The members of CB3OnlineSelectTrackPage (frontend/online/rankingchoice.h).
class COnlineScreenSelection : public CScreen
{
public:
    // The rows of the menu; m_kind is the row that was accepted (a track or an event).
    enum ERow { ROW_REGION, ROW_TRACK, ROW_CRASH_EVENT, ROWS };
    enum EState { STATE_MENU, STATE_CHANGE_VALUE };     // nothing sets the second one: the menu itself reads left and right

    bool Prepare();                  // 0xB2520 (this ESI, no stack arguments; returns true)

    // The result, read by the flow state that opened the screen.
    int         m_kind;                 // +0x04 ERow
    CgsID       m_track;                // +0x08 also set for an event: its track
    CgsID       m_crashEvent;           // +0x10

    CFeListPos  m_cursor;               // +0x18 the selected row and the number of rows
    COption     m_options[ROWS];        // +0x1C the rows
    int         m_regions[4];           // +0x58 ERegion
    int         m_regionTexts[4];       // +0x68
    int         m_numRegions;           // +0x78
    CgsID       m_tracks[20];           // +0x80 those of the chosen region
    int         m_trackTexts[20];       // +0x120
    int         m_numTracks;            // +0x170
    CgsID       m_crashEvents[102];     // +0x178
    int         m_crashEventTexts[102]; // +0x4A8
    int         m_numCrashEvents;       // +0x640
    int         m_region;               // +0x644 the chosen entry of each list
    int         m_trackChoice;          // +0x648
    int         m_crashEventChoice;     // +0x64C
    int         m_state;                // +0x650 EState
    char        m_pad654[0x660 - 0x654];    // (up to the next screen of g_screenMgr)
};
typedef char CheckLayout_COnlineScreenSelection[sizeof(COnlineScreenSelection) == 0x660 &&
                                                offsetof(COnlineScreenSelection, m_regions) == 0x58 &&
                                                offsetof(COnlineScreenSelection, m_crashEvents) == 0x178 &&
                                                offsetof(COnlineScreenSelection, m_region) == 0x644 ? 1 : -1];

// g_screenMgr+0x6E20 (0xB4650, a sibling of CB3OnlineCrashRecordsMenuPage::Activate): the records of one track, the most
// takedowns or the best lap times. The same layout, this in EAX.
class CB3OnlineTrackRecordsMenuPage : public CScreen
{
public:
    void Update();
    void Release();
    bool Open(CgsID track);             // 0xB4650 (this EAX, track on the stack, ret 8; returns true)
};

// 0xADFE0: opens the statistics of the player `name` (UTF-8): `screen` = CB3OnlinePlayerStatsPage, g_screenMgr+0xBDA0. All on the
// stack (ret 8). Returns true.
bool __stdcall OnlineListOpenOn(void *screen, const char *name);

// 0xB0460: opens the leaderboard screen g_screenMgr+0x6E40 on `board` (0 to 8), for some with a track or crash junction
// (`place`). All on the stack (ret 0x10).
bool __stdcall PrepareRecordsDisplayPage(void *screen, int board, CgsID place);   // returns true

// 0xAB850: g_screenMgr+0xD020 (CB3OnlinePlayersMenuPage) activation (this EAX, no stack arguments).
bool OnlineFriendsActivate(void *screen);       // returns true

#endif
