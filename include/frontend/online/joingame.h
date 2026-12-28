// CB3OnlineJoinGamePage, the online list of games ("ACTIVE RACES"): the games of the lobby that the player can join
// (src/frontend/online/joingame.cpp, 0x9C330-0x9EA20). The lobby's callback fills m_listA; m_listB holds the nine rows shown.
#ifndef FRONTEND_ONLINE_JOINGAME_H
#define FRONTEND_ONLINE_JOINGAME_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/onlinetable.h"
#include "frontend/felist.h"            // CFeListPos
#include "cg1/unicode.h"
#include "cg1/fenode.h"                 // FeGetIconSize (0x1C4A00)
#include "frontend/fedraw.h"            // DrawFeIcon (0x1C4320)

#include "net/netsession_min.h"                // (the list also reads 0x004D617E, g_graphicsManager.m_pal50)

extern const int g_joinGameCarClassTexts[];   // 0x003938C4 text ids of the column of the cars allowed, by m_carClass
extern const int g_onlineColCaptions[]; // 0x003938F0 text ids of the five-column table's header row (by column; [0] unused)

// One game of the lobby list, as the callback 0x9C910 appends it to the screen's first table.
struct SOnlineListEntry1                // 0x48 bytes
{
    CgsID id;                           // +0x00 the track's id
    int   m_crashEventLo;                         // +0x08
    int   m_crashEventHi;                         // +0x0C
    char name[0x20];                    // +0x10
    int  m_gameMode;                          // +0x30 the game mode, CB3OnlineGameOptionsPage::EMode; MODE_NONE = an empty row
    int  m_numPlayers;                          // +0x34 (the largest value seen)
    int  m_maxPlayers;                          // +0x38
    int  m_gameId;                          // +0x3C
    int  m_carClass;                          // +0x40 the game's series lock (SLobbyGameInfo::m_seriesLock; -1 when unused)
    unsigned char m_flags;                 // +0x44 GAMEFLAG_: a password; its console runs at 50 or 60 Hz; 1 or 4: cannot be joined
    unsigned char valid;                // +0x45 the player's rank is within the game's limit
    char m_pad46[2];
};
typedef char CheckSize_SOnlineListEntry1[sizeof(SOnlineListEntry1) == 0x48 ? 1 : -1];

class CB3OnlineJoinGamePage : public CScreen
{
public:
    enum { ROWS = 9, COLS = 5 };        // the games shown at a time; the table has one more row for the captions

    // The columns of the table.
    enum EColumn { COL_LOCK, COL_NAME, COL_MODE, COL_CAR_CLASS, COL_PLAYERS };

    // The values of m_state.
    enum EState
    {
        STATE_BROWSING,                 // 0 the list is up
        STATE_JOINING,                  // 1 waits for the lobby's answer
        STATE_NO_GAMES,                 // 2 none found: asks again every 60 frames
        STATE_MOVING_TO_ROOM,           // 3 moves to the room of the game that was chosen elsewhere, then joins it
        STATE_ERROR,                    // 4 an error prompt is up
        STATE_PASSWORD                  // 5 the on-screen keyboard is up for the password
    };

    void Update();                       // 0x9D580
    void Release();                       // 0x20CD0 (the shared empty function)
    void ShowLobbyError(int code);      // 0x9C790 (this EAX, code ECX): closes the widgets, prompts the error
    void HideDialog();                  // 0x9EA00 (this EAX): closes the keyboard of the password
    int  IsEntryJoinable(int index);    // 0x9CB10 (this ECX, index EAX); must return int, although Update (0x9D580) uses it as a bool
    void SetRowIcon(bool on, int row);  // 0x9E590 (this EDI, on AL, row ECX)
    void SetRowMode(int row, int gameMode);   // 0x9E600 (this EDI, row EAX, gameMode ECX)
    void SetRowCarClass(int row, int textIndex);   // 0x9E740 (this ECX, row EAX, textIndex EDX)
    void SetRowCount(int cur, int row, int max);    // 0x9E7D0 (this EDI, cur EAX, row ECX, max on the stack, ret 4)
    bool Prepare(const char *gameName, int roomId, const char *password, int gameId);    // 0x9C360 (all on the stack, ret 0x14)
    void LayoutTable();                  // 0x9E160 (this EAX): lays the five-column table out
    void JoinWithPassword();                  // 0x9E880 (this ESI)
    bool JoinEntry(int index);          // 0x9D490 (this ECX, index EAX): joins the lobby game of list entry `index`
    bool UpdateList();                  // 0x9CB60 (this on the stack, ret 4): per-frame refresh of the game list (rebuilds the rows when the lobby delivered new entries)

    // The table's cells and texts by row * 5 + column. Must be indexed with one number: that is how the game counts here.
    STableCell    &Cell(int i)  { return m_cells[0][i]; }
    CFeStyledCell &Label(int i) { return m_labels[0][i]; }

    CgsID             m_trackId;        // +0x08 of the game being joined
    char              m_joinName[0x20]; // +0x10 its name
    int               m_joinGameId;     // +0x30
    int               m_joinMode;       // +0x34
    CFeStyledCell     m_labels[1 + ROWS][COLS];     // +0x40 the texts of the cells
    SOnlineIconCtx    m_lockIcons[ROWS];            // +0xFE0 the icon of a game with a password
    char              m_pad1220[4];
    UTF16            *m_rowText[ROWS];              // +0x1224 "players/most players"
    UTF16            *m_nameTexts[1 + ROWS];        // +0x1248 by row of the table (that of the captions is not used)
    UTF16            *m_workText;       // +0x1270
    UTF16            *m_joiningText;    // +0x1274 "joining <game>"
    STable            m_table;          // +0x1278
    STableTrack       m_rowTracks[1 + ROWS];        // +0x1298
    STableTrack       m_colTracks[COLS];            // +0x1310
    STableCell        m_cells[1 + ROWS][COLS];      // +0x134C row 0 = the captions
    char              m_password[0x20]; // +0x15A4
    char              m_wantedGameName[0x20]; // +0x15C4 the name of the game chosen on another screen ("" = none)
    SOnlineListEntry1 m_listA[ROWS];    // +0x15E8 filled by the lobby callback
    SOnlineListEntry1 m_listB[ROWS];    // +0x1870 the entries shown
    CFeListPos        m_cursor;         // +0x1AF8
    CFeListPos        m_scroll;         // +0x1AFC the cursor's place in the whole result list, for the scroll bar
    int               m_ticks;          // +0x1B00 frames since the lobby was asked
    int               m_first;          // +0x1B04 number of the first game shown
    int               m_count;          // +0x1B08 number of entries of m_listA
    int               m_numShown;       // +0x1B0C number of games in m_listB
    int               m_wantedGameId;     // +0x1B10 the game chosen on another screen
    bool              m_listChanged;    // +0x1B14 the callback has filled m_listA
    char              m_state;          // +0x1B15 EState
};
typedef char CheckSize_CB3OnlineJoinGamePage[sizeof(CB3OnlineJoinGamePage) == 0x1B20 ? 1 : -1];
typedef char CheckLayout_CB3OnlineJoinGamePage[offsetof(CB3OnlineJoinGamePage, m_lockIcons) == 0xFE0 &&
                                               offsetof(CB3OnlineJoinGamePage, m_table) == 0x1278 &&
                                               offsetof(CB3OnlineJoinGamePage, m_listA) == 0x15E8 &&
                                               offsetof(CB3OnlineJoinGamePage, m_state) == 0x1B15 ? 1 : -1];

// 0x9C910: the game-list callback (LobbyGameListCb layout, cdecl, `user` = the screen): adds one lobby
// game to the screen's table. Always returns true (keeps the walk going).
bool OnlineListGameCb(const char *name, int id, int trackLo, int rank, int gameMode, int players, int maxPlayers, int roomId,
                      unsigned char videoFormat, unsigned int limits, int trackHi, int crashEventLo, int crashEventHi, int flags,
                      CB3OnlineJoinGamePage *screen);

#endif
