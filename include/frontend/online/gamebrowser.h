// The screen that finds a game to join, CB3OnlineOptimatchMenuPage (0xA9560-0xAB320). As OPTIMATCH it shows a table of up to nine games
// that fit the player's wishes, those of players of a similar rank first; as QUICK MATCH it joins the first one that fits.
#ifndef FRONTEND_ONLINE_GAMEBROWSER_H
#define FRONTEND_ONLINE_GAMEBROWSER_H

#include "core/inobject.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/online/onlinetable.h"
#include "frontend/online/onlinefe.h"   // SLobbyRequest
#include "frontend/felist.h"            // CFeListPos
#include "cg1/unicode.h"
#include "cg1/fenode.h"                 // DrawFeCellFitB, FeGetCellTextSize (cell callbacks)

struct SOnlineServiceId { unsigned lo, hi; };   // the id of the player's car, as two words

// One game (a "session") found by the game-list query (0x50 bytes, filled by the callback 0xA9A90).
struct SOnlineGameEntry
{
    char         name[0x20];            // +0x00
    int          m_trackLo, m_trackHi, m_crashEventLo, m_crashEventHi;
    int          m_gameId;                  // +0x30 (-1 when unused)
    unsigned     rankDifference;              // +0x34 (sort key, ascending; 0x7FFFFFFF when unused)
    int          m_gameMode;
    int          players;               // +0x3C (sort key, descending)
    int          maxPlayers;            // +0x40 (sort key, descending)
    int          m_roomId;
    int          m_carClass;
    int          m_pad4C;
};
typedef char CheckSize_SOnlineGameEntry[sizeof(SOnlineGameEntry) == 0x50 ? 1 : -1];

class CB3OnlineOptimatchMenuPage : public CScreen
{
public:
    enum { ROWS = 9, COLS = 5 };        // the games shown; the table has one more row for the captions

    // The columns of the table.
    enum EColumn { COL_LOCK, COL_NAME, COL_MODE, COL_CAR_CLASS, COL_PLAYERS };

    // The values of m_mode.
    enum EMode
    {
        MODE_OPTIMATCH   = 0,           // the player chooses among the games that fit m_filter
        MODE_QUICK_MATCH = 1            // joins the first game that fits
    };

    // The values of m_state.
    enum EState
    {
        STATE_SEARCHING,                // 0 waits for the lobby's list of games
        STATE_BROWSING,                 // 1 the table is up
        STATE_NO_GAMES,                 // 2 none found: accept looks for a room to make one in
        STATE_ERROR,                    // 3 an error prompt is up
        STATE_ENTERING_ROOM,            // 4 waits to be in the room of the game to join
        STATE_JOINING,                  // 5 waits for the answer to the request to join
        STATE_TRYING_ROOMS,             // 6 waits to be in a room of m_ids; the next one if that fails
        STATE_JOIN_CHOSEN,              // 7 a game was chosen: goes to its room
        STATE_LISTING_ROOMS             // 8 waits for the list of rooms
    };

    void Update();                       // 0xAA4D0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate(int mode, void *filter);  // 0xA9590 (this on the stack)
    bool SelectRow(int row);            // 0xAA240 (this ESI, row EAX): fills the request block from a session
    void SetRowMode(int row, int gameMode);   // 0xAB130 (this EDX, row EAX, gameMode ECX)
    void ShowLobbyError(int code);      // 0xA98E0 (this EAX, code on the stack, ret 4)
    bool HasRoom(int row);         // 0xA9560 (this ECX, row EAX): the row's session has room left
    void SetRowCarClass(int row, int textIndex);   // 0xAB240 (this ECX, row EAX, textIndex EDX)
    void SetRowCount(int cur, int max, int row);    // 0xAB2A0 (this EDI, cur EAX, max ECX, row EDX)
    bool ShowJoinProgress(int row);     // 0xAA2F0 (this ECX, row EAX forwarded to SelectRow): state 7, the "joining" text box
    bool ShowResults();                 // 0xA9D10 (this on the stack, ret 4): shows the found games (or the empty-list prompt)

    // The table's cells and texts by row * 5 + column. Must be indexed with one number: that is how the game counts here.
    STableCell    &Cell(int i)  { return m_cells[0][i]; }
    CFeStyledCell &Label(int i) { return m_labels[0][i]; }

    int               m_pad04;
    int               m_trackLo, m_trackHi, m_gameId, m_gameMode;       // +0x08 of the chosen game
    char              m_name[0x20];                 // +0x18 its name
    SLobbyRequest     m_request;                    // +0x38 to join it
    SOnlineGameEntry  m_entries[ROWS];              // +0x60 (a tenth, at +0x330, is compared against by 0xA9A90)
    CFeListPos        m_cursor;                     // +0x330 the selected row and the number of games shown
    char              m_pad334[0x340 - 0x334];
    CFeStyledCell     m_labels[1 + ROWS][COLS];     // +0x340 the texts of the cells
    SOnlineIconCtx    m_lockIcons[ROWS];            // +0x12E0 the icon of a game with a password (never shown: those are left out)
    char              m_pad1520[4];
    UTF16            *m_rowText[ROWS];              // +0x1524 "players/most players"
    UTF16            *m_nameTexts[1 + ROWS];        // +0x1548 by row of the table (that of the captions is not used)
    UTF16            *m_workText;                   // +0x1570
    UTF16            *m_statusText;                 // +0x1574 "joining <game>"
    STable            m_table;                      // +0x1578
    STableTrack       m_rowTracks[1 + ROWS];        // +0x1598
    STableTrack       m_colTracks[COLS];            // +0x1610
    STableCell        m_cells[1 + ROWS][COLS];      // +0x164C row 0 = the captions
    char              m_pad18a4[0x18c4 - 0x18a4];
    unsigned          m_roomId;                     // +0x18C4 the room of the chosen game, or the one being tried
    int               m_idCount;                    // +0x18C8
    int               m_ids[20];                    // +0x18CC the lobby's rooms
    int               m_roomIndex;                       // +0x191C the id being tried (Update)
    int               m_count;                      // +0x1920 sessions found
    void             *m_filter;                     // +0x1924 a SLobbyFilter (frontend/screenviews.h): which games to show
    int               m_mode;                       // +0x1928 EMode
    unsigned          m_ownRank;                   // +0x192C
    int               m_cur;                        // +0x1930 the entry to fill next
    int               m_1934;                       // written, never read
    int               m_1938;                       // written, never read
    char              m_pad193C[4];
    bool              m_done;                       // +0x1940 the query finished
    char              m_roomListDone;                   // +0x1941
    char              m_state;                      // +0x1942 EState
    char              m_pad1943[0x1950 - 0x1943];   // (up to the next screen of g_screenMgr)
};
typedef char CheckLayout_CB3OnlineOptimatchMenuPage[sizeof(CB3OnlineOptimatchMenuPage) == 0x1950 &&
                                                    offsetof(CB3OnlineOptimatchMenuPage, m_cursor) == 0x330 &&
                                                    offsetof(CB3OnlineOptimatchMenuPage, m_lockIcons) == 0x12E0 &&
                                                    offsetof(CB3OnlineOptimatchMenuPage, m_table) == 0x1578 &&
                                                    offsetof(CB3OnlineOptimatchMenuPage, m_roomId) == 0x18C4 &&
                                                    offsetof(CB3OnlineOptimatchMenuPage, m_state) == 0x1942 ? 1 : -1];

#define g_onlineCarId IN_OBJECT(g_eventRequest, 0x80, int *)  // 0x00463B70
#define g_lobbyServiceId IN_OBJECT(g_onlineCarId, 0, SOnlineServiceId *)  // 0x00463B70 the player's car (g_onlineCarId, g_onlineCarIdHi)
struct CNetSession;
bool PlayerListChangedCallback(void *unused, CNetSession *session);    // 0x000FD710 (src/net/netsession.cpp; only its address is stored)
bool LeftGameCallback(int value, CNetSession *session); // 0x000FD720 (src/net/netsession.cpp; only its address is stored)

// Callbacks of the lobby library (cdecl; the screen is their user pointer).
bool OnlineListGames(int count, CB3OnlineOptimatchMenuPage *screen);                              // 0xA99F0
bool OnlineListAddId(int id, int name, int numPlayers, int limit, char last, CB3OnlineOptimatchMenuPage *screen); // 0xA9A50

int  __cdecl CompareGameEntries(const void *a, const void *b);                             // 0xAA1F0

// The callback that ListGames (0x1BB370) calls for each game of the lobby.
// `rank` = the mean rank of the game's players, `gameMode` = CB3OnlineGameOptionsPage::EMode; `format`: low byte = video format
// (0x14 = 50 Hz, else 0x24), top byte = language; `limits`: low byte = ERankLimit, second byte = the cars allowed.
typedef bool (*OnlineAddGameFn)(const char *name, int id, int trackLo, unsigned rank, int gameMode, int players,
                                int maxPlayers, int roomId, int format, int limits, int trackHi, int crashEventLo, int crashEventHi,
                                unsigned char flags, CB3OnlineOptimatchMenuPage *screen);
bool OnlineAddGame(const char *name, int id, int trackLo, unsigned rank, int gameMode, int players,
                   int maxPlayers, int roomId, int format, int limits, int trackHi, int crashEventLo, int crashEventHi,
                   unsigned char flags, CB3OnlineOptimatchMenuPage *screen);                      // 0xA9A90

#endif
