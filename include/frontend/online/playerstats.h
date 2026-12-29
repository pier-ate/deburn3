// CB3OnlinePlayerStatsPage (g_screenMgr+0xBDA0, size <= 0xC20, src/frontend/online/playerstats.cpp, 0xAE320-0xAF4D0): the
// statistics of another player. First a summary of six rows, then on request the whole list of 15 values, of which
// seven rows around the selected one are seen.
#ifndef FRONTEND_ONLINE_PLAYERSTATS_H
#define FRONTEND_ONLINE_PLAYERSTATS_H

#include "frontend/online/onlinescreens.h"
#include "cg1/wstring.h"
#include "frontend/fegrid.h"            // CFeGrid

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

struct CTitleMark                       // 0x18, how the title cell's text is drawn: the same record as CFeTextBoxParams (frontend/textboxparams.h)
{
    CVec2        pos;                   // +0x00 the offset of the shadow
    float        height;                // +0x08
    float        lineGap;                 // +0x0C the room between two lines
    CFont       *font;                  // +0x10
    short        firstLine, lastLine;                  // +0x14
};
struct CTitleCell                       // 0x30: the cell with the caption "favorite car", drawn by 0x1C4030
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
    enum EState
    {
        STATE_WAITING,                  // 0 the server has not answered yet
        STATE_SUMMARY,                  // 1 the summary and the menu
        STATE_WHOLE_LIST,               // 2
        STATE_FAILED                    // 3 the error message
    };
    enum EMenuRow { ROW_WHOLE_LIST, ROW_CONTINUE, ROWS };
    enum EStat                          // the whole list, from the top
    {
        STAT_BURNOUT_POINTS, STAT_CRASH_DAMAGE, STAT_TAKEDOWNS, STAT_RACE_EVENTS, STAT_CRASH_EVENTS,
        STAT_EVENTS_COMPLETED, STAT_GOLD_MEDALS, STAT_FAVOURITE_CAR,
        STAT_LONGEST_ONCOMING, STAT_LONGEST_ONCOMING_TRACK, STAT_LONGEST_DRIFT, STAT_LONGEST_DRIFT_CAR,
        STAT_SIGNATURE_TAKEDOWNS, STAT_TAKEDOWN_TARGETS, STAT_GAME_COMPLETE,
        STATS
    };

    void Update();
    void Release();
    void UpdateList();                  // 0xAF380 (this on the stack, ret 4): refills the seven rows
    bool ShowWholeList();                  // 0xAF090 (this=ESI): builds the list layout and shows it
    void ShowSummary();                  // 0xAE800 (this=EBX)
    // 0xAEE30 (this=EAX, index=ECX, dst and wantValue on the stack, ret 8).
    bool FormatValue(int index, UTF16 *dst, int wantValue);

    // +0x04 the 16 values from the server, read by FormatValue. m_score = the Burnout points; the longest way in the oncoming lane and
    // its track are m_oncomingDistance and m_oncomingTrack, the longest drift and its car m_driftDistance and m_driftCar.
    int     m_score, m_crashDamage, m_favouriteCar, m_takedowns, m_oncomingDistance, m_oncomingTrack, m_driftDistance, m_driftCar;
    int     m_onlineRaces, m_onlineCrashes, m_raceEventsCompleted, m_crashEventsCompleted, m_goldMedals, m_signatureTakedowns, m_takedownTargets, m_gameComplete;   // +0x24
    // +0x44..0x608: the first layout (0xAE800): six captions and value buffers, six rows of two cells,
    // a title cell, an icon cell, and a table of six rows and two columns.
    const UTF16 *m_caption[6];          // +0x44 text bank strings
    UTF16  *m_summaryTexts[6];                   // +0x5C the values of the summary
    char    m_pad74[0x80 - 0x74];
    CListCell m_cells[12];              // +0x80 two cells per row
    UTF16  *m_workText;                 // +0x440 room for a text that is cut to its column; nothing sets it, so no text is cut
    char    m_pad444[0x450 - 0x444];
    CTitleCell m_title;                 // +0x450
    CTitleMark m_titleMark;             // +0x480
    char    m_pad498[0x4a0 - 0x498];
    CIconCell m_icon;                   // +0x4A0
    CTexture *m_iconTex;                // +0x4D0
    char    m_pad4d4[0x4e0 - 0x4d4];
    CFeGrid m_summaryGrid;              // +0x4E0 the table of the summary
    CFeGridMetric m_summaryRowSizes[6]; // +0x500
    CFeGridMetric m_summaryColSizes[2]; // +0x548
    CFeGridCell m_summaryGridCells[6][2];   // +0x560
    CFeSpriteDef *m_summaryBars[6];        // +0x5F0 the bars behind its rows, from the second row on
    int     m_numRows;                      // +0x608 handed to OpenHeadingAndBars, which has no use for it; nothing sets it
    UTF16  *m_valueTexts[7];                 // +0x60C the values of the seven rows
    char    m_pad628[0x630 - 0x628];
    CListCell m_cellB[7];               // +0x630 the value cells
    UTF16  *m_captionTexts[7];                  // +0x860 the captions of the seven rows
    char    m_pad87c[0x880 - 0x87c];
    CListCell m_cellA[7];               // +0x880 the caption cells
    CFeGrid m_listGrid;                 // +0xAB0 the table of the whole list
    CFeGridMetric m_listRowSizes[7];    // +0xAD0
    CFeGridMetric m_listColSizes[2];    // +0xB24
    CFeGridCell m_listGridCells[7][2];  // +0xB3C
    CFeSpriteDef *m_listBars[7];         // +0xBE4 the bars behind the rows
    int     m_index;                    // +0xC00 the selected value (EStat)
    CFeListPos m_pos;                   // +0xC04 the cursor of the menu
    CMenuItem m_items[2];               // +0xC08 the menu
    UTF16  *m_name;                     // +0xC18 the player's name
    signed char m_state;                  // +0xC1C EState
    char    m_pad0c1d[0xc20 - 0xc1d];
};

#endif
