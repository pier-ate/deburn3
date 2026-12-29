// The results board of an online Road Rage, in two groups, the blue and the red team: a row per racer with rank, name, status (a
// time, "ELIMINATED" or "SURVIVED", or an icon per takedown) and score, headed "BONUS". The class CB3RoadRageResultsPage owns it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/conv.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/crashboard.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "frontend/fetext.h"
#include "core/maths.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
#include "core/textbank.h"
#include "vehicle/collisionhull.h"      // Vec4Min (inline-asm componentwise min)
#include <stddef.h>
#include <stdlib.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krBoardTopMargin   = 8.0f;
const float krBoardRowPitch    = 13.0f;
const float krRankColumnWidth  = 40.0f;
const float krNameColumnWidth  = 120.0f;
const float krTimeColumnWidth  = 140.0f;
const float krScoreColumnWidth = 80.0f;
const float krColumnGap        = 5.0f;
static const int kBoardRankIds[6] = { TEXT_1ST, TEXT_1ST + 1, TEXT_1ST + 2, TEXT_1ST + 3, TEXT_1ST + 4, TEXT_1ST + 5 };   // 0x003926E4 text ids of the ranks; must be static (lapboard.cpp has its own copy)

// The game has an object here that leaves nothing in the image; a zero vector fits. Its name is a guess.
const CVec2 kBoardPivot(0.0f, 0.0f);
const float krBoardAnchorX = krRankColumnWidth + krTimeColumnWidth;     // 0x0056E008 180
const float krBoardTop = krListTop + 10.0f;                             // 0x0056DFA0 95
const float krPanelSpan = krMenuPageRightEdge - krBoardAnchorX;         // 0x0056DDE4 430
const float krTableHeight = (krListBottom - krListTop) - 20.0f;         // 0x0056E000 305
const float krGroupHeadingHeightInPixels = krColumnGap * 6.5f;          // 0x0056DF94 32.5

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants242(float r) { return r * krBoardRowPitch + r * krPopupWidth; }

// The two text-layout tables of the board (0x56D810 and 0x56D660 / 0x56D870), laid out by 0x8A0E0.
extern CFeTextRecord g_feBoardRecordTemplate;                       // 0x0056D850 the board's text record template

// The columns of the board.
enum { COL_TEAM, COL_RANK, COL_NAME, COL_STATUS, COL_SCORE };

// FUNCTION: 0x0008b210
// Opens the board screen with the button prompts `mask` (HINT_): empties the first six rows, sets the caption
// and starts the fade-in.
bool __stdcall PrepareRoadRageResultsPage(int mask, CB3RoadRageResultsPage *screen)
{
    CVec4 aligned16;                    // ONLY-MATCHING: not used, makes the stack frame 16-byte aligned
    ((CB3OnlineCrashResultsPage *)screen)->Open(mask);
    for (int i = 0; i < 6; i++) {
        g_onlineBoard[i].m_used = 0;
        g_onlineBoard[i].m_player = 0;
    }
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_BOARD_RESULTS]);
    g_widgetMgr.m_promptBar.Refresh();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    // Two separate reads, in this order.
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = CB3BackgroundComponent::STYLE_LOADING;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        fader.LayPattern();
    }
    BoardShow(screen);
    return true;
}
int __cdecl CompareBoardRows(const void *pa, const void *pb);

// FUNCTION: 0x0008b300
// Adds the row of a player whose result has come in, sorts the board and refreshes the screen (called by flow/afterrace.cpp).
void CB3RoadRageResultsPage::AddRow(const SOnlineBoardRow *newRow)
{
    CONV_ALIGN_OBJ();
    ((CB3OnlineCrashResultsPage *)this)->StoreRow(newRow);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareBoardRows);
    bool fit;                           // the table is up (not while a question stands in its place)
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        BoardShow(this);
        fit = true;
    } else {
        fit = false;
    }
    BoardApply(fit);
}

// FUNCTION: 0x0008b370 ?CompareBoardRows@@YAHPBX0@Z
// qsort callback of the board: empty rows last, before them the rows that show takedowns (most takedowns, then the highest
// score first), before those the rest: the rows with a time, fastest first, then the survivors, then by score.
int __cdecl CompareBoardRows(const void *pa, const void *pb)
{
    const SOnlineBoardRow *a = (const SOnlineBoardRow *)pa;
    const SOnlineBoardRow *b = (const SOnlineBoardRow *)pb;
    if (!b->m_used)
        return -1;
    if (!a->m_used)
        return 1;
    if (a->m_showTakedowns && !b->m_showTakedowns)
        return 1;
    if (b->m_showTakedowns && !a->m_showTakedowns)
        return -1;
    if (a->m_showTakedowns) {
        if (a->m_takedowns < b->m_takedowns)
            return 1;
        if (a->m_takedowns > b->m_takedowns)
            return -1;
        if (a->m_score < b->m_score)
            return 1;
        if (a->m_score > b->m_score)
            return -1;
        if (a->m_tieBreak < b->m_tieBreak)
            return -1;
        if (a->m_tieBreak > b->m_tieBreak)
            return 1;
    } else {
        if (a->m_showTime) {
            if (b->m_showTime) {
                if (b->m_time > a->m_time)
                    return -1;
                return 1;
            }
        }
        if (a->m_showTime)
            return -1;
        if (b->m_showTime)
            return 1;
        if (!a->m_eliminated && b->m_eliminated)
            return -1;
        if (a->m_eliminated && !b->m_eliminated)
            return 1;
        if (a->m_score < b->m_score)
            return 1;
        if (a->m_score > b->m_score)
            return -1;
    }
    return 0;
}

extern CFeTextRecord g_feBoardRecords[9][5];         // 0x0056C850 the results board records
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3A80
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell);                         // 0x1C4850

// Copies the record template (0x50 bytes), member by member.
static __forceinline void CopyRowRecord(CFeTextRecord &rec, const CFeTextRecord &t)
{
    rec.m_shadowColour = t.m_shadowColour;
    rec.m_shadowOffset = t.m_shadowOffset;
    rec.m_outlineSize = t.m_outlineSize;
    rec.m_colour = t.m_colour;
    rec.m_pivot = t.m_pivot;
    rec.m_scale = t.m_scale;
    rec.m_height = t.m_height;
    rec.m_font = t.m_font;
    rec.m_text = t.m_text;
    rec.m_style = t.m_style;
}

// One board cell: the template record with its text, at the left and halfway up the cell, in the caption colour.
static __forceinline void FillBoardCell(int row, int col, int textId, const CVec4 &caption)
{
    CopyRowRecord(g_feBoardRecords[row][col], g_feBoardRecordTemplate);
    g_feBoardRecords[row][col].m_text = g_textBank->strings[textId];
    g_feBoardRecords[row][col].m_pivot = CVec2(0.0f, 0.5f);
    g_feBoardRecords[row][col].m_colour.v = caption.v;
    g_feBoardCells[row][col].draw = (PTableCellCb)DrawFeCellFitA;
    g_feBoardCells[row][col].record = &g_feBoardRecords[row][col];
    g_feBoardCells[row][col].measure = (PTableCellCb)FeGetCellTextSizeA;
}

// FUNCTION: 0x0008b440 ?BoardRowText@@YAXXZ
// Lays out the board's fixed texts: the row gaps, which split the racers into the two teams (by `isPursuer`), each row's
// rank text (a record copied from the template) and the team's name in the middle of each group.
// `numBlue + 1` must be written out at every use.
void BoardRowText()
{
    int numBlue = 0;                    // the first group, the blue team
    int numRed = 0;                     // the pursuers: the second group, the red team
    for (int n = 0; n < g_raceState.numRacers; n++) {
        if (g_raceState.racers[n]->progress.isPursuer)
            numRed++;
        else
            numBlue++;
    }
    // The gaps above the rows; the widest one is between the teams.
    g_feBoardTracks[1].gap = krBoardTopMargin;
    g_feBoardTracks[0].gap = 0.0f;
    // Row numBlue + 1 is the first of the second group.
    for (int row = 2; row < numBlue + 1; row++)
        g_feBoardTracks[row].gap = 6.5f;
    g_feBoardTracks[numBlue + 1].gap = krGroupHeadingHeightInPixels;
    for (int row = numBlue + 2; row < numBlue + 1 + numRed; row++)
        g_feBoardTracks[row].gap = 6.5f;

    // The ranks, from the first again in the red team.
    CVec4 caption;
    caption = g_frontEndShared.m_caption;
    int i;
    for (i = 1; i < numBlue + 1; i++)
        FillBoardCell(i, COL_RANK, kBoardRankIds[i - 1], caption);
    for (; i < g_feBoardGrid.numRows; i++)
        FillBoardCell(i, COL_RANK, kBoardRankIds[i - (numBlue + 1)], caption);

    // The names of the teams, in the middle row of 1 to 5 players.
    switch (numBlue) {
    case 1:
    case 2:
        i = 0;
        break;
    case 3:
    case 4:
        i = 1;
        break;
    case 5:
        i = 2;
    }
    i++;
    FillBoardCell(i, COL_TEAM, TEXT_BLUE_TEAM, caption);     // "BLUE TEAM"
    switch (numRed) {
    case 1:
    case 2:
        i = 0;
        break;
    case 3:
    case 4:
        i = 1;
        break;
    case 5:
        i = 2;
    }
    FillBoardCell(numBlue + 1 + i, COL_TEAM, TEXT_RED_TEAM, caption);    // "RED TEAM"
}
SFeBoardCell g_feBoardCells[9][5];                               // 0x00467760
extern CFeTextRecord g_feBoardRecordTemplate;
void BoardRowText();                                 // 0x8B440 (no arguments)

// The same copy again, for BoardShow and BoardApply.
static __forceinline void CopyBoardRecord(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    rec.m_shadowColour = tmpl.m_shadowColour;
    rec.m_shadowOffset = tmpl.m_shadowOffset;
    rec.m_outlineSize = tmpl.m_outlineSize;
    rec.m_colour = tmpl.m_colour;
    rec.m_pivot = tmpl.m_pivot;
    rec.m_scale = tmpl.m_scale;
    rec.m_height = tmpl.m_height;
    rec.m_font = tmpl.m_font;
    rec.m_text = tmpl.m_text;
    rec.m_style = tmpl.m_style;
}

// FUNCTION: 0x0008bd20 ?BoardShow@@YGXPAVCB3RoadRageResultsPage@@@Z
// Lays the results board out: the fixed texts, the column widths and gaps, the captions of row 0 (only columns 3 and
// 4 have one), then the screen's corner points and the board widget's set-up, and fills the cells.
// The captions must use full member paths, no row pointer.
void __stdcall BoardShow(CB3RoadRageResultsPage *screen)
{
    InitBoardLayout();
    g_feBoardGrid.numRows = g_raceState.numRacers + 1;
    BoardRowText();
    // The team's name stands to the left of the table's edge, where the ranks begin.
    BOARD_COLUMN(COL_TEAM).size = 110.0f;
    BOARD_COLUMN(COL_TEAM).gap = -110.0f;
    BOARD_COLUMN(COL_RANK).size = krRankColumnWidth;
    BOARD_COLUMN(COL_RANK).gap = 0.0f;
    BOARD_COLUMN(COL_NAME).size = krNameColumnWidth;
    BOARD_COLUMN(COL_NAME).gap = krColumnGap;
    BOARD_COLUMN(COL_STATUS).size = krTimeColumnWidth;
    BOARD_COLUMN(COL_STATUS).gap = krColumnGap;
    BOARD_COLUMN(COL_SCORE).size = krScoreColumnWidth;
    BOARD_COLUMN(COL_SCORE).gap = krColumnGap;
    for (int col = COL_NAME; col < g_feBoardGrid.numCols; col++) {
        CopyBoardRecord(g_feBoardRecords[0][col], g_feBoardRecordTemplate);
        if (col == COL_STATUS)
            g_feBoardRecords[0][col].m_text = g_textBank->strings[TEXT_STATUS];    // "STATUS"
        else if (col == COL_SCORE)
            g_feBoardRecords[0][col].m_text = g_textBank->strings[TEXT_BONUS];    // "BONUS"
        else
            g_feBoardRecords[0][col].m_text = 0;
        g_feBoardRecords[0][col].m_pivot = CVec2(0.0f, 0.0f);
        if (g_feBoardRecords[0][col].m_text) {
            g_feBoardCells[0][col].draw = (PTableCellCb)DrawFeCellFitA;
            g_feBoardCells[0][col].record = &g_feBoardRecords[0][col];
            g_feBoardCells[0][col].measure = (PTableCellCb)FeGetCellTextSizeA;
        }
    }
    // The points must be made twice from the same four values.
    {
        float x0 = krBoardAnchorX, y0 = krBoardTop, x2 = krPanelSpan, y2 = krTableHeight;
        screen->m_anchor = CVec2(x0, y0);
        screen->m_pivot = CVec2(0.0f, 0.0f);
        screen->m_size = CVec2(x2, y2);
        CVec2 size(x2, y2);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(x0, y0);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &pivot, false, &g_feBoardGrid, (CFeSpriteDef **)g_feBoardBars);
    }
    g_widgetMgr.m_table.FitToText();
    BoardApply(true);
}

// The icon strip's sprite layout (callback of the results board, 0x8C670).
struct SBoardIconCtx : SOnlineIconCtx           // 0x44 bytes: an icon plus the repeat count
{
    int  count;                                 // +0x40 (SOnlineIconCtx is padded to 0x40)
};
typedef char CheckSize_SBoardIconCtx[offsetof(SBoardIconCtx, count) == 0x40 ? 1 : -1];
// The part of a sprite its draw callback reads. BoardIconStrip must use this for its second local, not a whole CFeSprite.
struct SBoardQuad
{
    CVec2 pos;
    CVec2 size;
    CVec4 colour;
};
struct SBoardTint                              // the placement it is drawn into
{
    char  pad[0x20];
    CVec2 pos;                                  // +0x20
    CVec2 size;                                 // +0x28
    CVec4 colour;                               // +0x30
};

typedef SBoardIconCtx SBoardIconSlot;           // 0x50 apart (16-aligned), from 0x0056DB60
typedef char CheckSize_SBoardIconSlot[sizeof(SBoardIconSlot) == 0x50 ? 1 : -1];

extern UTF16 g_feBoardTexts[9][5][35];             // 0x00467A28 (shared with 0x96FE0)
extern SBoardIconSlot g_feBoardIconRows[8];           // 0x0056DB60 the icon-strip contexts
extern int g_hudIconTextures[17];               // 0x004608F0 the HUD's icon textures
#define g_skullTexture ((struct CTexture *)g_hudIconTextures[1])   // 0x004608F4 the icon texture
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3750
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const struct SBoardTint *tint,
                            const SBoardIconCtx *ctx);

// The board's text cells (5 per row). They and g_onlineBoard must be indexed in full at every use.
#define BOARD_CELLS g_feBoardRecords

// Bounded copy of a UTF-16 string (the body of WStrNCpy 0x1B2E20).
static __forceinline UTF16 *CopyCellText(UTF16 *dst, const UTF16 *src, int size)
{
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// Min (0x114E0, core/maths.h) must be called here, not inlined: hence the second name.
extern "C" int __cdecl Min_114E0(int a, int b);
#pragma comment(linker, "/alternatename:_Min_114E0=?Min@@YAHHH@Z")

// BoardApply must make these two calls through helpers: called directly, the functions take their parameters in other
// registers.
static __forceinline void BoardApplyDigits(UTF16 *out, unsigned number)
{
    IntToWStr(out, number, 1, 0);
}
static __forceinline void BoardApplyTime(UTF16 *out, float seconds)
{
    FormatTime(out, seconds);
}

// FUNCTION: 0x0008bff0 ?BoardApply@@YGX_N@Z
// Fills the results board's cells. The first `numPending` rows, for blue racers without a result yet, only say "Pending"; the
// others show the board entries in order: name, time, status text or icon strip, and score, each
// a copy of the record template plus its draw callback. `fit`: the table is laid out again for the new texts.
// One `idx` and one `pos` must serve all loops, and the texts must be copied where they are written twice.
void __stdcall BoardApply(bool fit)
{
    int numPending = g_raceState.numRacers;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (g_raceState.racers[i]->progress.isPursuer)
            numPending--;
    }
    for (int r = 0; r < g_feBoardGrid.numRows; r++) {
        if (g_onlineBoard[r].m_used && !g_onlineBoard[r].m_showTakedowns)
            numPending--;
    }
    // The names.
    int idx;
    int pos;
    pos = 0;
    for (idx = 1; idx < g_feBoardGrid.numRows; idx++) {
        UTF16 *name = g_feBoardTexts[idx - 1][1];
        if (idx <= numPending) {
            CopyCellText(name, g_textBank->strings[TEXT_PENDING], 0x23);       // "Pending"
        } else if (g_onlineBoard[pos].m_used) {
            Utf8ToUnicode((const char *)g_onlineBoard[pos].m_player, name, 0x23);
            pos++;
        } else {
            CopyCellText(name, g_textBank->strings[TEXT_PENDING], 0x23);
        }
        CopyBoardRecord(BOARD_CELLS[idx][COL_NAME], g_feBoardRecordTemplate);
        BOARD_CELLS[idx][COL_NAME].m_text = g_feBoardTexts[idx - 1][1];
        BOARD_CELLS[idx][COL_NAME].m_colour = g_frontEndShared.m_selected;
        BOARD_CELLS[idx][COL_NAME].m_pivot = CVec2(0.0f, 0.5f);
        g_feBoardCells[idx][COL_NAME].draw = (PTableCellCb)DrawFeCellFitA;
        g_feBoardCells[idx][COL_NAME].record = &BOARD_CELLS[idx][COL_NAME];
    }
    // Status: the time, ELIMINATED or SURVIVED, or a pip for each takedown, five at most.
    pos = 0;
    for (idx = 1; idx < g_feBoardGrid.numRows; idx++) {
        if (idx > numPending && g_onlineBoard[pos].m_used) {
            UTF16 *text = g_feBoardTexts[idx - 1][2];
            if (!g_onlineBoard[pos].m_showTakedowns) {
                CopyBoardRecord(BOARD_CELLS[idx][COL_STATUS], g_feBoardRecordTemplate);
                BOARD_CELLS[idx][COL_STATUS].m_pivot = CVec2(0.5f, 0.0f);
                if (g_onlineBoard[pos].m_showTime) {
                    BoardApplyTime(text, g_onlineBoard[pos].m_time);
                    BOARD_CELLS[idx][COL_STATUS].m_colour = g_frontEndShared.m_selected;
                    g_feBoardCells[idx][COL_STATUS].draw = (PTableCellCb)DrawFeCellFitB;
                } else {
                    if (g_onlineBoard[pos].m_eliminated) {
                        CopyCellText(text, g_textBank->strings[TEXT_ELIMINATED], 0x23);   // "ELIMINATED"
                        BOARD_CELLS[idx][COL_STATUS].m_colour = g_frontEndShared.m_caption2;
                    } else {
                        CopyCellText(text, g_textBank->strings[TEXT_SURVIVED], 0x23);   // "SURVIVED"
                        BOARD_CELLS[idx][COL_STATUS].m_colour = g_frontEndShared.m_caption;
                    }
                    g_feBoardCells[idx][COL_STATUS].draw = (PTableCellCb)DrawFeCellFitA;
                }
                // Must stand here once, not in each arm.
                BOARD_CELLS[idx][COL_STATUS].m_text = g_feBoardTexts[idx - 1][2];
                g_feBoardCells[idx][COL_STATUS].record = &BOARD_CELLS[idx][COL_STATUS];
            } else {
                g_feBoardIconRows[idx - 1].count = Min_114E0(5, g_onlineBoard[pos].m_takedowns);
                g_feBoardIconRows[idx - 1].texture = g_skullTexture;
                g_feBoardIconRows[idx - 1].size = CVec2(28.0f, 28.0f);
                g_feBoardIconRows[idx - 1].colour = g_frontEndShared.m_selected;
                g_feBoardIconRows[idx - 1].uv0 = CVec2(0.0f, 0.0f);
                g_feBoardIconRows[idx - 1].uv1 = CVec2(1.0f, 1.0f);
                g_feBoardCells[idx][COL_STATUS].draw = (PTableCellCb)BoardIconStrip;    // must stand before the pivot
                g_feBoardIconRows[idx - 1].pivot = CVec2(0.0f, 0.5f);
                g_feBoardCells[idx][COL_STATUS].record = &g_feBoardIconRows[idx - 1];
            }
            pos++;
        }
    }
    // The scores.
    pos = 0;
    for (idx = 1; idx < g_feBoardGrid.numRows; idx++) {
        if (idx > numPending && g_onlineBoard[pos].m_used) {
            UTF16 *text = g_feBoardTexts[idx - 1][3];
            UTF16 *digits = text;
            int score = g_onlineBoard[pos].m_score;
            if (score < 0) {
                *digits = g_minusSign;
                score = -score;
                digits++;
            }
            BoardApplyDigits(digits, score);
            CopyBoardRecord(BOARD_CELLS[idx][COL_SCORE], g_feBoardRecordTemplate);
            BOARD_CELLS[idx][COL_SCORE].m_text = g_feBoardTexts[idx - 1][3];
            BOARD_CELLS[idx][COL_SCORE].m_colour = g_frontEndShared.m_caption;
            g_feBoardCells[idx][COL_SCORE].draw = (PTableCellCb)DrawFeCellFitB;
            g_feBoardCells[idx][COL_SCORE].record = &BOARD_CELLS[idx][COL_SCORE];
            pos++;
        }
    }
    if (fit)
        g_widgetMgr.m_table.FitToText();
}

// FUNCTION: 0x0008c670
// Draws ctx->count copies of the icon, one every ctx->size.x to the right of origin + scale * pivot,
// each through the placement `tint` (position, scale and a colour multiplied in, clamped to 1).
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const SBoardTint *tint,
                            const SBoardIconCtx *ctx)
{
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    for (int i = 0; i < ctx->count; i++) {
        SBoardQuad out;
        CFeSprite spr;
        {
            float index = ((float)i);       // ONLY-MATCHING: the outer parentheses must stay
            CVec2 at = *origin + *scale * ctx->pivot + CVec2(index * ctx->size.x, 0.0f);
            spr.SetImage(&at, &ctx->pivot, &ctx->size, &ctx->colour, ctx->texture, &ctx->uv0, &ctx->uv1, 0);
        }
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        out.pos = tint->pos + tint->size * out.pos;
        out.size = tint->size * out.size;
        CVec4 lit = out.colour * tint->colour;
        out.colour = Vec4Min(lit, one);
        spr.draw((CFeSprite *)&out, spr.context);
    }
}
SBoardIconSlot g_feBoardIconRows[8];                           // 0x0056DB60
