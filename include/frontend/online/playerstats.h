// CB3OnlinePlayerStatsPage (g_screenMgr+0xBDA0, size <= 0xC20, src/frontend/online/playerstats.cpp, 0xAE320-0xAF4D0): the
// statistics of another player. First a summary of six values, then on request the whole list of 15 values, of which
// seven rows around the selected one are seen.
#ifndef FRONTEND_ONLINE_PLAYERSTATS_H
#define FRONTEND_ONLINE_PLAYERSTATS_H

#include "frontend/online/onlinescreens.h"
#include "cg1/wstring.h"

struct CFont;

// A styled text cell of a row (0x50 bytes; the same record as CFeStyledCell in cg1/render2d).
struct CListCell
{
    char                  m_pad[0x20];
    CVec4                 colour;       // +0x20
    CVec2                 pivot;        // +0x30 (0, 0.5) left or (1, 0.5) right aligned
    CVec2                 scale;        // +0x38
    float                 height;       // +0x40
    CFont                *font;         // +0x44
    const UTF16          *text;         // +0x48
    unsigned int          style;        // +0x4C
};
typedef char CheckSize_CListCell[sizeof(CListCell) == 0x50 ? 1 : -1];

// The table of the whole list (at screen+0xAB0) in the layout of CFeGrid, with its rows and cells behind it.
// A row's measures: x the gap above it, y its height.
struct CListItem { float x, y; bool flag; };                        // 0xC
// Not a footer: the measures of the two columns, the gap in front of each (a, d) and its width (b, e).
struct CListFooter { float a, b; bool c; float d, e; bool f; };     // 0x18
struct CListRow                                                     // 0x18: two (draw, text, cell) triples
{
    void *draw0, *text0;
    CListCell *cell0;
    void *draw1, *text1;
    CListCell *cell1;
};
// The table of the whole list: seven rows around the selected value, each with a name and a number. `mode` is the number of
// columns.
struct CListState
{
    float        posX, posY;            // +0x00 (-1, -1)
    int          count;                 // +0x08
    int          mode;                  // +0x0C
    CListItem   *items;                 // +0x10
    CListFooter *footer;                // +0x14
    CListRow    *rows;                  // +0x18
    UTF16       *workText;              // +0x1C
    CListItem    itemArr[7];            // +0x20
    CListFooter  footerObj;             // +0x74
    CListRow     rowArr[7];             // +0x8C
};
typedef char CheckSize_CListState[sizeof(CListState) == 0x134 ? 1 : -1];

// The 0xAE800 layout: the same state as CListState with six items and six rows (0x110 bytes).
struct CListState6
{
    float        posX, posY;            // +0x00 (-1, -1)
    int          count;                 // +0x08
    int          mode;                  // +0x0C
    CListItem   *items;                 // +0x10
    CListFooter *footer;                // +0x14
    CListRow    *rows;                  // +0x18
    UTF16       *workText;              // +0x1C
    CListItem    itemArr[6];            // +0x20
    CListFooter  footerObj;             // +0x68
    CListRow     rowArr[6];             // +0x80
};
typedef char CheckSize_CListState6[sizeof(CListState6) == 0x110 ? 1 : -1];

struct CTitleMark                       // 0x18, referenced by the title cell
{
    CVec2        pos;                   // +0x00
    float        height;                // +0x08
    float        scale;                 // +0x0C
    CFont       *font;                  // +0x10
    short        firstLine, lastLine;                  // +0x14
};
struct CTitleCell                       // 0x30: the car name cell drawn by 0x1C4030
{
    CVec4        colour;                // +0x00
    CVec2        pivot;                 // +0x10
    float        w, h;                  // +0x18
    const UTF16 *text;                  // +0x20
    CTitleMark  *mark;                  // +0x24
    int          flags, drawKind;            // +0x28
};
typedef char CheckSize_CTitleCell[sizeof(CTitleCell) == 0x30 ? 1 : -1];
struct CIconCell                        // 0x30: the car icon drawn by 0x1C4320
{
    CVec4        colour;                // +0x00
    CVec2        size;                 // +0x10
    CVec2        pivot;                  // +0x18
    CVec2        uv0;                  // +0x20
    CVec2        uv1;                  // +0x28
};
typedef char CheckSize_CIconCell[sizeof(CIconCell) == 0x30 ? 1 : -1];
struct CTexture;


class CB3OnlinePlayerStatsPage : public CScreen
{
public:
    void Update();
    void Release();
    void UpdateList();                  // 0xAF380 (this on the stack, ret 4): refills the seven rows
    bool ShowWholeList();                  // 0xAF090 (this=ESI): builds the list layout and shows it
    void ShowSummary();                  // 0xAE800 (this=EBX)
    // 0xAEE30 (this=EAX, index=ECX, dst and flag on the stack, ret 8).
    bool FormatValue(int index, UTF16 *dst, int flag);

    int     m_score, m_money, m_favouriteCar, m_takedowns, m_trackDistance, m_distanceTrack, m_carDistance, m_distanceCar;   // +0x04 the values from the server, read by FormatValue
    int     m_onlineRaces, m_onlineCrashes, m_raceEventsCompleted, m_crashEventsCompleted, m_goldMedals, m_signatureTakedowns, m_takedownTargets, m_gameComplete;   // +0x24
    // +0x44..0x608: the first layout (0xAE800): six captions and value buffers, six rows of two cells,
    // a title cell, an icon cell, and a six-row list state (the same records as m_list below).
    const UTF16 *m_caption[6];          // +0x44 text bank strings
    UTF16  *m_buf[6];                   // +0x5C value text buffers
    char    m_pad74[0x80 - 0x74];
    CListCell m_cells[12];              // +0x80 two cells per row
    UTF16  *m_workText;                 // +0x440 room for a text that is cut to its column
    char    m_pad444[0x450 - 0x444];
    CTitleCell m_title;                 // +0x450
    CTitleMark m_titleMark;             // +0x480
    char    m_pad498[0x4a0 - 0x498];
    CIconCell m_icon;                   // +0x4A0
    CTexture *m_iconTex;                // +0x4D0
    char    m_pad4d4[0x4e0 - 0x4d4];
    CListState6 m_list6;                // +0x4E0
    CFeSpriteDef *m_sprites6[6];        // +0x5F0
    int     m_numRows;                      // +0x608 the row count handed to the text box
    UTF16  *m_other[7];                 // +0x60C
    char    m_pad628[0x630 - 0x628];
    CListCell m_cellB[7];               // +0x630 the value cells
    UTF16  *m_text[7];                  // +0x860 row captions
    char    m_pad87c[0x880 - 0x87c];
    CListCell m_cellA[7];               // +0x880 the caption cells
    CListState m_list;                  // +0xAB0
    CFeSpriteDef *m_sprites[7];         // +0xBE4 the rows' text sprites
    int     m_index;                    // +0xC00 the selected caption
    CFeListPos m_pos;                   // +0xC04 (0xAE320: up/down/accept through Prev/Next)
    CMenuItem m_items[2];               // +0xC08 the menu
    UTF16  *m_name;                     // +0xC18 the player's name
    signed char m_state;                  // +0xC1C 0 waiting for the server, 1 summary and menu, 2 whole list, 3 error message
    char    m_pad0c1d[0xc20 - 0xc1d];
};

#endif
