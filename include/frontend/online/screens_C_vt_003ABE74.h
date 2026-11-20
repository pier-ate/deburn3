// The online game-browser screen C_vt_003ABE74 (g_screenMgr+0x...; config/tu_split.csv tu 265,
// 0xA9560-0xAB320). A table of up to ten sessions (m_entries) found through the lobby client's
// game-list query, drawn as rows of five cells. Layout from the member offsets in the TU's functions.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABE74_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABE74_H

#include "frontend/online/onlinescreens.h"
#include "cg1/unicode.h"
#include "cg1/fenode.h"                 // DrawFeCellFitB, FeDrawCellText (cell callbacks)

// One session found by the game-list query (0x50 bytes, filled by the callback 0xA9A90).
struct SOnlineServiceId { unsigned lo, hi; };   // a 64-bit id (kept as two words: it sits in a class with a vptr)

struct SOnlineGameEntry
{
    char         name[0x20];            // +0x00
    int          m_20, m_24, m_28, m_2c;
    int          m_30;                  // +0x30 (-1 when unused)
    unsigned     distance;              // +0x34 (sort key, ascending; 0x7FFFFFFF when unused)
    int          m_38;
    int          players;               // +0x3C (sort key, descending)
    int          maxPlayers;            // +0x40 (sort key, descending)
    int          m_44;
    int          m_48;
    int          m_4c;
};
typedef char CheckSize_SOnlineGameEntry[sizeof(SOnlineGameEntry) == 0x50 ? 1 : -1];

// A draw callback pair of one table cell (the 2D library's DrawFeCellFitB 0x1C3750 and
// FeDrawCellText 0x1C4750, cg1/fenode.h).
struct SOnlineCell                      // 0xC bytes
{
    void (*draw)();                     // +0x00 DrawFeCellFitB
    void (*drawText)();                 // +0x04 FeDrawCellText
    void *data;                         // +0x08
};

struct SOnlineRow                       // 0x3C bytes: five cells
{
    SOnlineCell cell[5];
};

// A text label of the table (0x50 bytes; the text pointer is at +0x28).
struct SOnlineLabel
{
    float colour[4];                    // +0x00
    char  m_10[0x28 - 0x10];
    const unsigned short *text;         // +0x28
    char  m_2c[0x50 - 0x2c];
};

class COnlineScreen3ABE74 : public CScreen
{
public:
    void Slot0();                       // 0xAA4D0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate(int mode, void *filter);  // 0xA9590 (this on the stack)
    bool SelectRow(int row);            // 0xAA240 (this ESI, row EAX): fills the request block from a session
    void SetRowHeader(int row, int kind);   // 0xAB130 (this EDX, row EAX, kind ECX)
    void ShowLobbyError(int code);      // 0xA98E0 (this EAX, code on the stack, ret 4)
    bool IsBelowLimit(int row);         // 0xA9560 (this ECX, row EAX): the row's session has room left
    void SetRowLabel(int row, int textIndex);   // 0xAB240 (this ECX, row EAX, textIndex EDX)
    void SetRowCount(int cur, int max, int row);    // 0xAB2A0 (this EDI, cur EAX, max ECX, row EDX)
    bool ShowJoinProgress(int row);     // 0xAA2F0 (this ECX, row EAX forwarded to SelectRow): state 7, the "joining" text box
    bool ShowResults();                 // 0xA9D10 (this on the stack, ret 4): shows the found games (or the empty-list prompt)
    unsigned short *&JoinText() { return *(unsigned short **)((char *)this + 0x1574); }     // +0x1574 the status text buffer

    // The table's cells and labels, indexed row * 5 + column.
    SOnlineCell  &Cell(int i)  { return ((SOnlineCell *)((char *)this + 0x164C))[i]; }
    SOnlineRow   &Row(int i)   { return ((SOnlineRow *)((char *)this + 0x164C))[i]; }
    SOnlineLabel &Label(int i) { return ((SOnlineLabel *)((char *)this + 0x360))[i]; }

    int               m_04;
    int               m_08, m_0c, m_10, m_14;       // +0x08 the request block built by 0xAA240
    char              m_name[0x20];                 // +0x18 the chosen session's name
    int               m_38;                         // +0x38
    const char       *m_3c;                         // +0x3C
    const void       *m_40;                         // +0x40
    SOnlineServiceId  m_serviceId;                  // +0x44
    int               m_4c;
    void            (*m_50)();                      // +0x50 net session callbacks (0xFD710 / 0xFD720)
    void             *m_54;
    void            (*m_58)();                      // +0x58
    void             *m_5c;
    SOnlineGameEntry  m_entries[9];                 // +0x060 (a tenth, at +0x330, is compared against by 0xA9A90)
    unsigned short    m_sel;                        // +0x330 selected row
    unsigned short    m_selCount;                   // +0x332 rows shown
    char              m_pad334[0x1524 - 0x334];     // +0x360 labels (Label(row * 5 + column))
    unsigned short   *m_rowText[9];                 // +0x1524
    char              m_pad1548[4];
    unsigned short   *m_rowTextB[9];                // +0x154C (0x40-byte buffers; p454_fe)
    unsigned short   *m_1570;                       // +0x1570 (a 0x40-byte buffer)
    unsigned short   *m_1574;                       // +0x1574 the status text buffer (JoinText())
    char              m_pad1578[0x164c - 0x1578];
    char              m_pad164c[0x18c4 - 0x164c];
    unsigned          m_18c4;                       // +0x18C4 (the chosen session's +0x44)
    // (the id count follows)   // +0x164C cells (Cell(row * 5 + column))
    int               m_idCount;                    // +0x18C8
    int               m_ids[20];                    // +0x18CC
    int               m_191c;                       // +0x191C the id being tried (Slot0)
    int               m_count;                      // +0x1920 sessions found
    void             *m_filter;                     // +0x1924
    int               m_mode;                       // +0x1928
    unsigned          m_distance;                   // +0x192C
    int               m_cur;                        // +0x1930 entries filled / selected
    int               m_1934;
    int               m_1938;
    char              m_193c[4];
    bool              m_done;                       // +0x1940 the query finished
    char              m_flag1941;                   // +0x1941
    char              m_state;                      // +0x1942
};

extern SOnlineServiceId g_lobbyServiceId;      // 0x00463B70 the lobby service's 64-bit id
extern const char     g_lobbyRequestData[];     // 0x003830E0
struct CNetSession;
bool Func_FD710(void *unused, CNetSession *session);    // 0x000FD710 (src/net/netsession.cpp; only its address is stored)
bool NotifyLobbyEvent(int value, CNetSession *session); // 0x000FD720 (src/net/netsession.cpp; only its address is stored)

// Callbacks of the lobby library (cdecl; the screen is their user pointer).
bool OnlineListGames(int count, COnlineScreen3ABE74 *screen);                              // 0xA99F0
bool OnlineListAddId(int id, int b, int c, int d, char flag, COnlineScreen3ABE74 *screen); // 0xA9A50

// One session as the lobby library hands it to the game-list callback 0xA9A90 (passed by value on the
// stack, 0x38 bytes; the screen follows).
struct SOnlineGameInfo
{
    const char    *name;                // +0x00
    int            m_30;                // +0x04 (stored at entry +0x30)
    unsigned       idLo;                // +0x08 track id
    unsigned       distance;            // +0x0C
    int            m_38;                // +0x10 (the filter's level is compared against it)
    int            players;             // +0x14
    int            maxPlayers;          // +0x18
    int            m_44;                // +0x1C
    union {
        unsigned    fmtGroup;           // +0x20 top byte: group
        signed char format;             // +0x20 video format (0x24 NTSC / 0x14 PAL)
    };
    unsigned       typeWord;            // +0x24 low byte: distance class 1..3, second byte: stored at entry +0x48
    unsigned       idHi;                // +0x28
    int            m_28;                // +0x2C
    int            m_2c;                // +0x30
    unsigned char  flags;               // +0x34 bits 1, 2, 4 reject the session
    char           pad35[3];
};
typedef char CheckSize_SOnlineGameInfo[sizeof(SOnlineGameInfo) == 0x38 ? 1 : -1];

// The game-list filter COnlineScreen3ABE74::m_filter points at.
struct SOnlineFilter
{
    int   group;                        // +0x00
    short type;                         // +0x04 1..3 distance class
    short level;                        // +0x06 5 = any
};

bool OnlineAddGame(SOnlineGameInfo game, COnlineScreen3ABE74 *screen);                    // 0xA9A90
int  __cdecl CompareGameEntries(const void *a, const void *b);                             // 0xAA1F0

#endif
