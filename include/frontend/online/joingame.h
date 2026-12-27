// The online screen CB3OnlineJoinGamePageStorage (src/frontend/online/joingame.cpp, 0x9C330-0x9EA20): a list of games in the
// lobby that the player can join. Two tables of nine 0x48-byte entries (m_listA at +0x15F8, m_listB at
// +0x1880) drawn as rows of five cells (0x3C bytes) with 0x190-byte labels.
#ifndef FRONTEND_ONLINE_JOINGAME_H
#define FRONTEND_ONLINE_JOINGAME_H

#include "frontend/online/onlinescreens.h"
#include "cg1/unicode.h"
#include "cg1/fenode.h"                 // FeDrawIconTextAt (0x1C4A00)
#include "frontend/fedraw.h"            // DrawFeIcon (0x1C4320)

#include "net/netsession_min.h"                // 0x004D617E (a region/language flag the list filter reads)

struct SOnlineListEntry2                // 0x48 bytes
{
    char name[0x20];                    // +0x00
    int  gameMode;
    int  cur;                           // +0x24
    int  max;                           // +0x28
    int  gameId;
    int  carClass;                          // +0x30 (-1 when unused)
    unsigned char flags;                // +0x34 (1 and 4: unusable; 0x10: only when g_graphicsManager.m_pal50, 0x20: only when not)
    unsigned char valid;                // +0x35
    char m_36[0x48 - 0x36];
};
typedef char CheckSize_SOnlineListEntry2[sizeof(SOnlineListEntry2) == 0x48 ? 1 : -1];

// Column 0's icon callbacks are DrawFeIcon (0x1C4320, frontend/fedraw.h) and FeDrawIconTextAt
// (0x1C4A00, cg1/fenode.h).
// The other cells use DrawFeCellFitB (0x1C3750) and FeDrawCellText (0x1C4750), cg1/fenode.h.
struct SOnlineCell                     // 0xC bytes
{
    void (*draw)();                     // +0x00
    void (*drawText)();                 // +0x04
    void *data;                         // +0x08
};
struct SOnlineLabel                     // 0x50 bytes
{
    CVec4 colour;                       // +0x00
    char  m_10[0x28 - 0x10];
    const unsigned short *text;         // +0x28
    char  m_2c[0x50 - 0x2c];
};
struct SOnlineBar                       // 0x40 bytes: a highlight bar behind a row
{
    CVec4 colour;                       // +0x00
    char  m_10[0x40 - 0x10];
};
extern const int g_onlineRowTexts2[];   // 0x003938C4 text ids of the table's captions
extern const int g_onlineColCaptions[]; // 0x003938F0 text ids of the five-column table's header row (by column; [0] unused)

class CB3OnlineJoinGamePage : public CScreen
{
public:
    void Update();                       // 0x9DDD0
    void Release();                       // 0x20CD0 (the shared empty function)
    void ShowLobbyError(int code);      // 0x9C790 (this EAX, code ECX): closes the widgets, prompts the error
    void HideDialog();                  // 0x9EA00 (this EAX)
    int  IsEntryJoinable(int index);    // 0x9CB10 (this ECX, index EAX); must return int, although Update (0x9D580) uses it as a bool
    void SetRowIcon(bool on, int row);  // 0x9E590 (this EDI, on AL, row ECX)
    void SetRowHeader(int row, int kind);   // 0x9E600 (this EDI, row EAX, kind ECX)
    void SetRowLabel(int row, int textIndex);   // 0x9E740 (this ECX, row EAX, textIndex EDX)
    void SetRowCount(int cur, int row, int max);    // 0x9E7D0 (this EDI, cur EAX, row ECX, max on the stack, ret 4)
    bool Prepare(const char *hostName, int roomId, const char *roomName, int value);    // 0x9C360 (this and four ints on the stack, ret 0x14)
    void LayoutTable();                  // 0x9E160 (this EAX): lays the five-column table out
    void JoinWithPassword();                  // 0x9E880 (this ESI)
    bool JoinEntry(int index);          // 0x9D490 (this ECX, index EAX): joins the lobby game of list entry `index`
    bool UpdateList();                  // 0x9CB60 (this on the stack, ret 4): per-frame refresh of the game list (rebuilds the rows when the lobby delivered new entries)

    // The table's cells, labels and bars; cells and labels are indexed row * 5 + column.
    SOnlineCell  &Cell(int i)  { return ((SOnlineCell *)((char *)this + 0x134C))[i]; }
    SOnlineLabel &Label(int i) { return ((SOnlineLabel *)((char *)this + 0x60))[i]; }
    SOnlineBar   &Bar(int i)   { return ((SOnlineBar *)((char *)this + 0xFE0))[i]; }

    char              m_pad04[0x1224 - 0x04];
    unsigned short   *m_rowText[9];     // +0x1224
    char              m_pad1248[0x1880 - 0x1248];
    SOnlineListEntry2 m_listB[9];       // +0x1880
    int               m_count;          // +0x1B08 number of entries
    char              m_pad1b0c[0x1b15 - 0x1b0c];
    char              m_state;          // +0x1B15
    char              m_pad1b16[0x1b20 - 0x1b16];   // (up to the next screen of g_screenMgr)
};

// One game of the lobby list the callback 0x9C910 appends to the screen's first table (nine 0x48-byte
// entries from +0x15E8, the count at +0x1B08; m_listB's sibling).
struct SOnlineListEntry1
{
    CgsID id;                           // +0x00 the track's id
    int   m_crashEventLo;                         // +0x08
    int   m_crashEventHi;                         // +0x0C
    char name[0x20];                    // +0x10
    int  m_kind;                          // +0x30
    int  m_numPlayers;                          // +0x34 (the largest value seen)
    int  m_maxPlayers;                          // +0x38
    int  m_gameId;                          // +0x3C
    int  m_carClass;                          // +0x40
    unsigned char m_flags;                 // +0x44
    unsigned char valid;                // +0x45
    char m_46[2];
};
typedef char CheckSize_SOnlineListEntry1[sizeof(SOnlineListEntry1) == 0x48 ? 1 : -1];

// 0x9C910: the game-list callback (LobbyGameListCb layout, cdecl, `user` = the screen): adds one lobby
// game of the "fles" kind to the screen's table. Always returns true (keeps the walk going).
bool OnlineListGameCb(const char *name, int id, int idLo, int value, int c, int players, int d, int e,
                      unsigned char kind, unsigned int g, int idHi, int i, int j, int flags,
                      CB3OnlineJoinGamePage *screen);

#endif
