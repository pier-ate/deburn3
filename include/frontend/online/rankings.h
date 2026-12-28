// The online leaderboards CB3OnlineRecordsDisplayMenuPage (src/frontend/online/rankings.cpp,
// 0xB0460-0xB2520): the best players of a board, those around the player, or the player's friends.
#ifndef FRONTEND_ONLINE_RANKINGS_H
#define FRONTEND_ONLINE_RANKINGS_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/onlinetable.h"

class CB3OnlineRecordsDisplayMenuPage : public CScreen
{
public:
    enum { SHOWN_RANKS = 5 };
    // The rows of the table: the player's own rank, the captions, the ranks shown.
    enum { ROW_OWN, ROW_CAPTIONS, ROW_FIRST_RANK, ROWS = ROW_FIRST_RANK + SHOWN_RANKS };
    // The columns of the table.
    enum EColumn { COL_POSITION, COL_VALUE, COL_NAME, COL_COUNTRY, COL_CAR, COLS };

    // The boards (m_board), by their titles.
    enum EBoard
    {
        BOARD_TOP_DRIVERS,              // 0 "world's top drivers": the Burnout points
        BOARD_CRASH_MASTERS,            // 1 the crash total
        BOARD_ONLINE_TAKEDOWNS,         // 2 "aggressive online racers"
        BOARD_ONCOMING,                 // 3 the longest way in the oncoming lane
        BOARD_DRIFT,                    // 4 the longest drift
        BOARD_TRACK_TAKEDOWNS,          // 5 per track
        BOARD_LAP_TIME,                 // 6 per track
        BOARD_CRASH,                    // 7 per crash junction
        BOARD_TEAM_CRUSH                // 8 per crash junction
    };

    // The values of m_phase.
    enum EPhase
    {
        PHASE_MENU,                     // 0 the menu that asks what to show
        PHASE_WAIT_LOBBY,               // 1 then asks for the player's own rank
        PHASE_WAIT_OWN_RANK,            // 2 then asks for the ranks to show
        PHASE_WAIT_RANKS,               // 3
        PHASE_BROWSING,                 // 4
        PHASE_FAILED                    // 5 the failure prompt is up
    };

    // The entries of that menu: "my leaderboard", "top 100" and the friends.
    enum EPage { PAGE_OWN, PAGE_TOP_100, PAGE_FRIENDS, PAGES };

    void Update();                       // 0xB0A30: dispatches on m_phase
    void Release();                       // 0x20CD0 (the shared empty function)
    // 0xB2350 (this EAX, `noEntries` on the stack, ret 4): shows the failure prompt, for a failed request or an empty list.
    void ShowResultPrompt(int noEntries);
    // Phase handlers of Update (m_phase 0..5).
    void UpdateMenu();                  // 0xB1080 (this EDI)
    void RequestOwnRank();                  // 0xB0D20 (this EAX)
    void RequestRows();                  // 0xB0AC0 (this on the stack, ret 4)
    void FillOwnRow();                  // 0xB1A70 (this EBX)
    void UpdateWaitRanks();                  // 0xB0E50 (this EAX)
    void UpdateBrowsing();                  // 0xB1190 (this EAX)
    void SetupTableData();                  // 0xB08A0 (this EAX)
    void OpenMenu();                  // 0xB06F0 (this EAX)
    void BuildTable();                  // 0xB1660 (this EAX)
    void PollBack();                    // 0xB15A0 (this ESI): waits for the OK of the failure prompt

    // The table's cells and texts by row * 5 + column. Must be indexed with one number where these are used.
    STableCell    &Cell(int i)  { return m_cells[0][i]; }
    CFeStyledCell &Label(int i) { return m_labels[0][i]; }

    char             m_name[0x10];      // +0x004 the picked entry's name
    CFeStyledCell    m_labels[ROWS][COLS];      // +0x020
    unsigned short  *m_texts[ROWS][COLS];       // +0xB10 0x20 characters each
    SOnlineCarIcon   m_carIcons[ROWS];  // +0xBA0
    unsigned short  *m_workText;        // +0xC80
    STable           m_table;           // +0xC88
    STableTrack      m_rowTracks[ROWS]; // +0xCA8
    STableTrack      m_colTracks[COLS]; // +0xCFC
    STableCell       m_cells[ROWS][COLS];       // +0xD38
    CFeListPos m_view;                  // +0xEDC the cursor in the visible rows
    CFeListPos m_list;                  // +0xEE0 the position in the whole list (the scroll bar's)
    CgsID m_key;                        // +0xEE8 the track or crash junction the board is about
    int  m_first;                       // +0xEF0 the first visible entry
    char m_padef4[0xef8 - 0xef4];
    int  m_start;                       // +0xEF8 the list position of entry 0
    int  m_startCopy;                   // +0xEFC set together with m_start, never read
    int  m_total;                       // +0xF00 the number of entries
    char m_board;                       // +0xF04 EBoard
    char m_phase;                       // +0xF05 EPhase
    CFeListPos m_page;                  // +0xF06 the menu's cursor: EPage
    CMenuItem  m_menu[PAGES];           // +0xF0C
    char m_padf24[0xf30 - 0xf24];
};
typedef char CheckSize_COnlineScreen3ABF9C[sizeof(CB3OnlineRecordsDisplayMenuPage) == 0xf30 ? 1 : -1];
typedef char CheckLayout_COnlineScreen3ABF9C[offsetof(CB3OnlineRecordsDisplayMenuPage, m_table) == 0xC88 &&
                                             offsetof(CB3OnlineRecordsDisplayMenuPage, m_view) == 0xEDC &&
                                             offsetof(CB3OnlineRecordsDisplayMenuPage, m_menu) == 0xF0C ? 1 : -1];

// 0xB1EA0 (screen and first row on the stack, ret 8): fills the rows from `first`.
bool __stdcall SetupRankingData(CB3OnlineRecordsDisplayMenuPage *screen, int first);

// 0xB23F0 (rank=EAX, dst and board on the stack, ret 8): text of an entry's value.
void __stdcall FormatRankField(int rank, unsigned short *dst, int board);

#endif
