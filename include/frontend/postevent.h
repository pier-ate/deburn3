// CB3PostEventComponent: the results table after an event (g_widgetMgr+0x6620, size 0x208): up to eight rows, each a
// bundle of sprites with a type, laid out by the functions of 0xE3AF0-0xE9D20.
#ifndef FRONTEND_POSTEVENT_H
#define FRONTEND_POSTEVENT_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/scrollbar.h"           // CFeUVRect

class CB3PostEventComponent;

// 0xE3AF0 / 0xE3B30 (this=EDI): the string pool of the screens is reached as g_frontEndShared + 0x19F8
// (CFeStringPool::m_next of g_frontEndShared.m_strings, 0x557A78 + 0x1800); these two are CFeStringPool::AddTime
// (0x64180) and its money twin, compiled with the pool base 0x557880 as `this`.
struct CFeFrontEnd
{
    unsigned short *AddTime(float seconds);     // 0xE3AF0 (this=EDI, seconds=XMM0)
    unsigned short *AddMoney(int value);        // 0xE3B30 (this=EDI, value=EDX)

    char            m_pad00[0x19F8];
    unsigned short *m_next;                     // +0x19F8
};

// The sprites of one row of the table: its bar, and up to five texts or icons (0x24 bytes).
struct CFeRowItem
{
    CFeSpriteDef *m_bar;                    // +0x00
    CFeSpriteDef *m_shadow;                 // +0x04 a dark copy behind the bar; of a ROW_MAIN_ICON the globe
    int           m_node;                   // +0x08 (a CGt2dFrame) the row's node: slides the row in, holds its height
    CFeSpriteDef *m_centre;                 // +0x0C node at the middle of the bar, about which the row grows, or 0
    CFeSpriteDef *m_sprites[5];             // +0x10 what each is goes by the row's type (AddTargetAchievedText ..)

    void HighlightItem(float value, int slot);     // 0xE8A70 (this=EBX, ret 8)
};

// The results table: up to eight rows that slide in one after the other. What each row shows (standings, points, takedowns,
// medals, what was unlocked) is given by its type.
class CB3PostEventComponent : public CFeWidget
{
public:
    enum EPage                          // m_page
    {
        PAGE_RACE_STATS       = 0,      // the figures that can be records
        PAGE_SERIES_STANDINGS = 1,      // the points of a Grand Prix
        PAGE_MATCH_STANDINGS  = 2,      // the money of a crash tournament or of an online match
        PAGE_RACE_RESULTS     = 3,
        PAGE_TOTAL_WINS       = 4,
        PAGE_SUMMARY          = 5,      // the points or the takedowns, and the next car
        PAGE_CRASH_SUMMARY    = 6,      // the same for the money of a crash event
        PAGE_EMPTY            = 7
    };
    enum ESummary { SUMMARY_POINTS = 0, SUMMARY_TAKEDOWNS = 1, SUMMARY_CRASH = 2 };     // PrepareSummary's mode
    enum ERowType                       // m_rowTypes. Those from ROW_STANDING up can be highlighted
    {
        ROW_RECORD     = 0,             // with "RECORD" beside the value
        ROW_FIGURE     = 1,
        ROW_NAMES      = 2,             // the players' names above their columns
        ROW_UNLOCK     = 3,             // "2 new cars unlocked"
        ROW_TOTAL_WINS = 4,
        ROW_MAIN_ICON  = 5,
        ROW_STANDING   = 6,
        ROW_SCORE      = 7,             // a part of the summary's total
        ROW_MULTIPLIER = 8,
        ROW_TOTAL      = 9,
        ROW_GOAL       = 10,            // the player's total of all events
        ROW_NEXT_CAR   = 11,            // the total at which he wins the next car
        ROW_UNUSED     = 12
    };
    enum EBarKind                       // m_barKinds: the width of the row's bar
    {
        BAR_NARROW      = 0,            // 300
        BAR_340         = 1,
        BAR_MEDIUM      = 2,            // 380
        BAR_WIDE_CENTRE = 3,            // 480, in the middle of the screen; the others end at x = 600
        BAR_FULL        = 4,            // 560
        BAR_NONE        = 5
    };

    void UpdateFrame(int arg);
    void Release();

    void FadeTable();                    // 0xE7E40 (this on the stack, ret 4)
    void CentreItemY(int index, float y);       // 0xE83C0 (this=ECX, index=EAX, y=XMM0)
    void SetItemsOfType(int type, float value, int slot);   // 0xE8B70 (this=EDI, ret 0xC)
    void AddImage(const CFeUVRect *uv, int index, int slot);  // 0xE47B0 (this=EDX, index=ECX, uv=EAX, slot on the stack, ret 4)
    void AddMainIcon(int index);                 // 0xE4840 (this=EDX, index=ECX)
    void SetNewRecordPrompts(float alpha, float angle);  // 0xE7DB0 (this=ESI, alpha=XMM0, angle on the stack, ret 4)
    void AddCountingRow(int from, int to, int index, int type, int textIndex);  // 0xE6CB0 (this=EDI, a=EAX, b=ECX, index=EDX, type/textIndex on the stack, ret 8)
    void UpdateCountingNumber(float t, int index);        // 0xE7A70 (this=EAX, t=XMM0, index on the stack, ret 4)
    void AddTargetAchievedText(int index, int slot, int refSlot);  // 0xE44D0 (this=ECX, index=EAX, ret 8)
    void AddPromptText(int index, float scale, int slot, int textId);  // 0xE46D0 (this=ECX, index=EAX, scale=XMM2, ret 8)
    void Init();                                // 0xE3E90 (this=EAX)
    bool PrepareSeriesStandings();                          // 0xE54F0 (this=EDI)
    void PrepareStandingsEntry(int row, int racer, int slot);  // 0xE53E0 (this=EAX, slot=ESI, ret 8)
    bool PrepareRaceStats();                          // 0xE5390 (this=EAX)
    void SetupFigureRow(int barKind, int index, int textIndex, const unsigned short *value,
                        const unsigned short *value2);   // 0xE5B10 (this=ECX, barKind=EAX, index=ESI, ret 0xC)
    void SetupValueRow(int type, int index, const unsigned short *value, int textIndex); // 0xE6C40 (this=ECX, ret 4)
    void __stdcall SetupResultRow(int row, int slot, int racer);    // 0xE5570 (four stack args, ret 0x10)

    void SetRowType(int index, int type, int barKind);   // 0xE3F20 (this=EDI, index=EDX, ret 8)
    bool PrepareSummary(int mode);                  // 0xE78B0 (this=ECX, mode=EAX)
    void MoveItemLayers(int index, bool up);        // 0xE8260 (this=ECX, index=EAX, up=DL)
    void FindNextRowToMove(int count);                 // 0xE81C0 (this=ESI, count=ECX)
    void SlideRowsIn(float dt);                 // 0xE7EA0 (this=EDI, ret 4)
    void UpdateStandings(float dt);                  // 0xE84E0 (this=EDI, ret 4)
    void UpdateSummary(int arg);                   // 0xE8BC0 (this=EAX, ret 4)
    void AddTextureIcon(int index, int icon, int slot, float x);   // 0xE48E0 (this=EDX, index=ECX, icon=EAX, ret 8)
    void SetupRecordRow(int barKind, int index, int textIndex, const unsigned short *value,
                        const unsigned short *value2, bool flag1, bool flag2);  // 0xE4990 (barKind=EAX, this=ECX, index=ESI, ret 0x14)
    void AddSummaryScoreRows(int mode);                  // 0xE6F60 (this=ECX, mode=EAX)
    void AddNextCarRows(int mode);                  // 0xE7640 (this=ESI, mode=ECX)
    void AddTotalWinsRow(int n, float rightOffset, float leftOffset);  // 0xE68F0 (this=ESI, n=EDI, floats on the stack, ret 8)
    void AnimateNewRecordPrompt(float *pos, float *angle, float *alpha);  // 0xE7C40 (this=EAX, pos=ESI, angle/alpha on the stack, ret 8)
    void Clear();                          // 0xE4A30 (this=ESI)
    void AddRaceResultRows();                          // 0xE6200 (this=EAX)
    void AddRecordRows();                          // 0xE5270 (this=EAX)
    void LayoutSpreadRows(int begin, int end, float centerY, float spacing, float column);  // 0xE4CF0 (end=EAX, begin=EDI, this and column on the stack, ret 8; LayoutRows, then the first row goes to the left and the last to the right)
    void LayoutRows(int begin, int end, float centerY, float spacing, float column);  // 0xE4BD0 (end=EAX, begin=EDX, this and column on the stack, ret 8)
    void SwapRows(int a, int b);               // 0xE8420 (this=EAX, a=EDX, b=EBX; caller-pop)
    void AddUnlockRows();                          // 0xE66B0 (this=ESI): adds the tally rows with a non-zero count
    void AddUnlockRow(int index, int textA, int textB, int count);  // 0xE6320 (this=EAX, index=EDX, three on the stack, ret 0xC)

    CFeRowItem    m_items[8];           // +0x0C
    CFeSpriteDef *m_root;                // +0x12C
    unsigned short *m_recordText;       // +0x130 "RECORD"
    int           m_page;               // +0x134 EPage
    int           m_numItems;           // +0x138 number of items in use
    float         m_clock;              // +0x13C
    // Per value (its row in the summary, its place in the standings):
    unsigned short *m_valueTexts[8];    // +0x140 the counting number
    unsigned short *m_gainTexts[8];     // +0x160 "+n", what is still to come (page 1)
    int           m_oldValues[8];       // +0x180 it counts from here
    int           m_newValues[8];       // +0x1A0 to here
    signed char   m_places[8];          // +0x1C0 the place of the row in the new order
    signed char   m_rowTypes[8];        // +0x1C8 ERowType
    signed char   m_barKinds[8];        // +0x1D0 EBarKind
    short         m_tags[8][2];         // +0x1D8 the figures of the race results, 0x400 = the text is there
    signed char   m_scanPos;            // +0x1F8 -1 = the values still count, then the place FindNextRowToMove tests
    signed char   m_movingRow;          // +0x1F9 the row that changes places with the one above, -1 = none
    signed char   m_playerRow;          // +0x1FA the local player's row, -1 = none
    bool          m_raised;             // +0x1FB the moving row lies on the upper layers
    signed char   m_introDone;          // +0x1FC the player's row has pulsed for the first time
    signed char   m_countValues;        // +0x1FD the standings count their values first
    signed char   m_nextCarRow;         // +0x1FE the row of a car just won, -1 = none
    char          m_pad1FF;
    int           m_summaryMode;        // +0x200 ESummary
    bool          m_finished;           // +0x204 everything has been shown
    char          m_pad205[0x208 - 0x205];
};

typedef char CheckSize_CB3PostEventComponent[sizeof(CB3PostEventComponent) == 0x208 ? 1 : -1];

void __fastcall FeRowSetText(CB3PostEventComponent *w, int index, int slot, const unsigned short *text, float scale, float offset);   // 0xE41A0 (index=ECX, w=EDX, scale=XMM2, ret 0xC)

// 0xE80D0 (index=EAX, text=EDX, scale=XMM0, w and slot on the stack, ret 8): frees the item's text sprite when text is null, else re-lays it out.
void __stdcall FeRowUpdateText(int index, const unsigned short *text, float scale, CB3PostEventComponent *w, int slot);

void __fastcall FeRowSetCaption(CB3PostEventComponent *w, int index, int slot, int textId);   // 0xE4270 (w=EDX, index=ECX, ret 8)
// text must stay the third parameter.
void __fastcall FeRowSetLabel(CB3PostEventComponent *w, int index, const unsigned short *text, int slot, float scale, float offset);   // 0xE4340 (w=EDX, index=ECX, text=EBX, scale=XMM2, ret 8)

void FeRowSetNames(CB3PostEventComponent *w, int barKind, int index);   // 0xE79A0 (barKind=EAX, w=ECX, index=EBX; caller-pop)

bool ShowTotalWins(CB3PostEventComponent *w);   // 0xE6B70 (w=EAX; also declared in posteventpage.h)

void FeRowRefreshItem(int index, CB3PostEventComponent *w);   // 0xE6D40 (index=EAX, w=ECX; caller-pop)


// w must stay before index.
void __stdcall FeAddPromptSprite(bool flag, CB3PostEventComponent *w, int index, int dst, int src);  // 0xE4410 (flag=AL, index=ECX, w=EBX, ret 8)
int FeTextIdForType(int type);          // 0xE4BA0 (type=EAX)
int FeTextIdForBit(unsigned bit);            // 0xE6160 (bit=EAX)
// 0xE4E10 (three stack args, ret 0xC): the value text of the row of flag `flag` for player `mode` (0 or 1);
// *found = whether the player holds the record. Null when the row has no value.
const unsigned short * __stdcall FeRecordRowText(int flag, int mode, bool *found);
// 0xE5B90 (index=EAX, w/bit/mode on the stack, ret 0xC): the value text of row bit `bit` for player `mode`
// (0 or 1), null when it has none.
const unsigned short * __stdcall FeResultRowText(int index, CB3PostEventComponent *w, unsigned bit, int mode);
int FeTextIdForFlag(int flag);          // 0xE51F0 (flag=EAX)

// Constants of postevent.cpp under other names.
extern float g_pulseRowOutAnchorX;      // 0x0057198C 640: x of the rows that wait outside the screen at the right
extern float g_leftRowsLeftX;           // 0x005719D4 -640: of those at the left
extern float g_labelPlace;              // 0x00571A54 -30: a value's right end, from the right end of its bar

#endif
