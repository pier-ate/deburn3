// The results board of an online race in two groups: a row per racer with rank, name, time (or a status text, or a
// strip of icons) and score. The class CB3RoadRageResultsPage owns it.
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
static const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };   // 0x003926E4 text ids of the ranks; must be static (lapboard.cpp has its own copy)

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
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the board's text record template
extern CFeTextRecord g_fe_56D850;               // 0x0056D850 the record template

// FUNCTION: 0x0008b210
// Opens the board screen with the widget mask `mask`: empties the first six rows, sets the caption
// and starts the fade-in.
bool __stdcall PrepareRoadRageResultsPage(int mask, CB3RoadRageResultsPage *screen)
{
    CVec4 aligned16;                    // ONLY-MATCHING: not used, makes the stack frame 16-byte aligned
    ((CB3OnlineCrashResultsPage *)screen)->Open(mask);
    for (int i = 0; i < 6; i++) {
        g_onlineBoard[i].m_used = 0;
        *(int *)&g_onlineBoard[i].m_pad30[4] = 0;
    }
    g_widgetMgr.m_heading.SetText(14, g_textBank->strings[0x241]);
    g_widgetMgr.m_promptBar.Refresh();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    // Two separate reads, in this order.
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.Update();
    }
    BoardShow(screen);
    return true;
}
int __cdecl CompareBoardRows(const void *pa, const void *pb);

// FUNCTION: 0x0008b300
// Slot 2: adds the row, sorts the board and refreshes the screen.
void CB3RoadRageResultsPage::AddRow(int arg)
{
    CONV_ALIGN_OBJ();
    ((CB3OnlineCrashResultsPage *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareBoardRows);
    bool flag;
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        BoardShow(this);
        flag = true;
    } else {
        flag = false;
    }
    BoardApply(flag);
}

// FUNCTION: 0x0008b370 ?CompareBoardRows@@YAHPBX0@Z
// qsort callback of the board: empty rows last, then the flagged rows (descending +0x10, descending
// score, ascending +0x14), the second-flag rows by float key, the rest by score.
int __cdecl CompareBoardRows(const void *pa, const void *pb)
{
    const char *a = (const char *)pa;
    const char *b = (const char *)pb;
    if (!b[0])
        return -1;
    if (!a[0])
        return 1;
    if (a[1] && !b[1])
        return 1;
    if (b[1] && !a[1])
        return -1;
    if (a[1]) {
        if (*(int *)(a + 0x10) < *(int *)(b + 0x10))
            return 1;
        if (*(int *)(a + 0x10) > *(int *)(b + 0x10))
            return -1;
        if (*(int *)(a + 0x2C) < *(int *)(b + 0x2C))
            return 1;
        if (*(int *)(a + 0x2C) > *(int *)(b + 0x2C))
            return -1;
        if (*(int *)(a + 0x14) < *(int *)(b + 0x14))
            return -1;
        if (*(int *)(a + 0x14) > *(int *)(b + 0x14))
            return 1;
    } else {
        if (a[3]) {
            if (b[3]) {
                if (*(float *)(b + 8) > *(float *)(a + 8))
                    return -1;
                return 1;
            }
        }
        if (a[3])
            return -1;
        if (b[3])
            return 1;
        if (!a[2] && b[2])
            return -1;
        if (a[2] && !b[2])
            return 1;
        if (*(int *)(a + 0x2C) < *(int *)(b + 0x2C))
            return 1;
        if (*(int *)(a + 0x2C) > *(int *)(b + 0x2C))
            return -1;
    }
    return 0;
}

extern CFeTextRecord g_fe_56C850[9][5];         // 0x0056C850 the results board records
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3A80
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                         // 0x1C4850

// Copies the record template (0x50 bytes). The pairs must be copied as CVec2, +0x40 as a float.
static __forceinline void CopyRowRecord(CFeTextRecord &rec, const CFeTextRecord &t)
{
    rec.m_00 = t.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&t.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&t.m_18;
    rec.m_colour = t.m_colour;
    *(CVec2 *)&rec.m_pivotX = *(const CVec2 *)&t.m_pivotX;
    *(CVec2 *)&rec.m_scaleX = *(const CVec2 *)&t.m_scaleX;
    *(float *)&rec.m_height = *(const float *)&t.m_height;
    rec.m_font = t.m_font;
    rec.m_text = t.m_text;
    rec.m_style = t.m_style;
}

// One board cell: the template record with its text, left aligned half-height size and the caption colour,
// registered with the row's cell callbacks.
static __forceinline void FillBoardCell(int row, int col, int textId, const CVec4 &caption)
{
    CopyRowRecord(g_fe_56C850[row][col], g_fe_56D850);
    g_fe_56C850[row][col].m_text = (const char *)g_textBank->strings[textId];
    *(CVec2 *)&g_fe_56C850[row][col].m_pivotX = CVec2(0.0f, 0.5f);
    g_fe_56C850[row][col].m_colour.v = caption.v;
    g_fe_467760[row][col].a = (int)DrawFeCellFitA;
    g_fe_467760[row][col].c = (int)&g_fe_56C850[row][col];
    g_fe_467760[row][col].b = (int)FeDrawCellTextA;
}

// FUNCTION: 0x0008b440 ?BoardRowText@@YAXXZ
// Lays out the board's fixed texts: the row gaps, which split the racers into still driving and finished, each row's
// rank text (a record copied from the template) and the title in the middle of each group.
// `nA + 1` must be written out at every use.
void BoardRowText()
{
    int nA = 0;                         // racers still driving: the first group
    int nB = 0;                         // racers that have finished: the second group
    for (int n = 0; n < g_raceState.numRacers; n++) {
        if (g_raceState.racers[n]->progress.finished)
            nB++;
        else
            nA++;
    }
    g_fe_467980[1].a = krBoardTopMargin;
    g_fe_467980[0].a = 0.0f;
    // Row nA + 1, after the first group, is the second group's header.
    for (int c = 2; c < nA + 1; c++)
        g_fe_467980[c].a = 6.5f;
    g_fe_467980[nA + 1].a = krGroupHeadingHeightInPixels;
    for (int c = nA + 2; c < nA + 1 + nB; c++)
        g_fe_467980[c].a = 6.5f;

    CVec4 caption;
    caption = g_feFade.m_caption;
    int i;
    for (i = 1; i < nA + 1; i++)
        FillBoardCell(i, 1, kBoardRankIds[i - 1], caption);
    for (; i < RawAt<int>(g_fe_56D810, 8); i++)
        FillBoardCell(i, 1, kBoardRankIds[i - (nA + 1)], caption);

    switch (nA) {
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
    FillBoardCell(i, 0, 0xBA0 / 4, caption);
    switch (nB) {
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
    FillBoardCell(nA + 1 + i, 0, 0xBA4 / 4, caption);
}
SFeStep g_fe_467760[9][5];                               // 0x00467760
extern CFeTextRecord g_fe_56D850;
void BoardRowText();                                 // 0x8B440 (no arguments)

// The same copy again, for BoardShow and BoardApply.
static __forceinline void CopyBoardRecord(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    rec.m_00 = tmpl.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&tmpl.m_18;
    rec.m_colour = tmpl.m_colour;
    *(CVec2 *)&rec.m_pivotX = *(const CVec2 *)&tmpl.m_pivotX;
    *(CVec2 *)&rec.m_scaleX = *(const CVec2 *)&tmpl.m_scaleX;
    *(float *)&rec.m_height = *(const float *)&tmpl.m_height;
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
    RawAt<int>(g_fe_56D810, 8) = g_raceState.numRacers + 1;
    BoardRowText();
    g_fe_467980[9].b = 110.0f;
    g_fe_467980[9].a = -110.0f;
    g_fe_467980[10].b = krRankColumnWidth;
    g_fe_467980[10].a = 0.0f;
    g_fe_467980[11].b = krNameColumnWidth;
    g_fe_467980[11].a = krColumnGap;
    g_fe_467980[12].b = krTimeColumnWidth;
    g_fe_467980[12].a = krColumnGap;
    g_fe_467980[13].b = krScoreColumnWidth;
    g_fe_467980[13].a = krColumnGap;
    for (int row = 2; row < RawAt<int>(g_fe_56D810, 12); row++) {
        CopyBoardRecord(g_fe_56C850[0][row], g_fe_56D850);
        if (row == 3)
            g_fe_56C850[0][row].m_text = (const char *)g_textBank->strings[0xB9C / 4];
        else if (row == 4)
            g_fe_56C850[0][row].m_text = (const char *)g_textBank->strings[0xBAC / 4];
        else
            g_fe_56C850[0][row].m_text = 0;
        *(CVec2 *)&g_fe_56C850[0][row].m_pivotX = CVec2(0.0f, 0.0f);
        if (g_fe_56C850[0][row].m_text) {
            g_fe_467760[0][row].a = (int)DrawFeCellFitA;
            g_fe_467760[0][row].c = (int)&g_fe_56C850[0][row];
            g_fe_467760[0][row].b = (int)FeDrawCellTextA;
        }
    }
    // The points must be made twice from the same four values.
    {
        float x0 = krBoardAnchorX, y0 = krBoardTop, x2 = krPanelSpan, y2 = krTableHeight;
        RawAt<CVec2>(screen, 8) = CVec2(x0, y0);
        RawAt<CVec2>(screen, 0x10) = CVec2(0.0f, 0.0f);
        RawAt<CVec2>(screen, 0x18) = CVec2(x2, y2);
        CVec2 size(x2, y2);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(x0, y0);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &pivot, false, g_fe_56D810, g_fe_467738);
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

// One entry of the table at 0x004686C0 as BoardApply reads it (SOnlineBoardRow keeps only the used flag and
// the score named).
struct SBoardEntry
{
    char  used;                                 // +0x00
    char  f1;                                   // +0x01 set: draw the icon strip
    char  f2;                                   // +0x02
    char  f3;                                   // +0x03 set: show the time
    char  pad04[4];
    float time;                                 // +0x08
    char  pad0c[4];
    int   count;                                // +0x10 icon count (clamped to 5)
    char  pad14[0x2c - 0x14];
    int   score;                                // +0x2C
    char  pad30[4];
    const char *name;                           // +0x34
};
typedef char CheckSize_SBoardEntry[sizeof(SBoardEntry) == 0x38 ? 1 : -1];
typedef SBoardIconCtx SBoardIconSlot;           // 0x50 apart (16-aligned), from 0x0056DB60
typedef char CheckSize_SBoardIconSlot[sizeof(SBoardIconSlot) == 0x50 ? 1 : -1];

extern UTF16 g_fe_467A28[9][5][35];             // 0x00467A28 (shared with 0x96FE0)
extern SBoardIconSlot g_fe_56DB60[8];           // 0x0056DB60 the icon-strip contexts
extern int g_strikePipLayers[17];               // 0x004608F0 the HUD's icon textures
#define g_strikePipTexture ((struct CTexture *)g_strikePipLayers[1])   // 0x004608F4 the icon texture
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3750
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const struct SBoardTint *tint,
                            const SBoardIconCtx *ctx);

// The board's rows and its text cells (5 per row). Must be indexed in full at every use.
#define BOARD_ROWS  ((SBoardEntry *)g_onlineBoard)
#define BOARD_CELLS g_fe_56C850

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
static __forceinline void BoardApplyDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}
static __forceinline void BoardApplyTime(UTF16 *out, float seconds)
{
    FormatTime(out, seconds);
}

// FUNCTION: 0x0008bff0 ?BoardApply@@YGX_N@Z
// Fills the results board's cells. The first `n` rows belong to racers still driving and stay blank; the others show
// the board entries in order: name (column 2), time, status text or icon strip (column 3) and score (column 4), each
// a copy of the record template plus its draw callback.
// One `idx` and one `pos` must serve all loops, and the texts must be copied where they are written twice.
void __stdcall BoardApply(bool flag)
{
    int n = g_raceState.numRacers;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        if (*((char *)g_raceState.racers[i] + 0x1170))
            n--;
    }
    for (int r = 0; r < *(int *)(g_fe_56D810 + 8); r++) {
        if (BOARD_ROWS[r].used && !BOARD_ROWS[r].f1)
            n--;
    }
    int idx;
    int pos;
    pos = 0;
    for (idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        UTF16 *name = g_fe_467A28[idx - 1][1];
        if (idx <= n) {
            CopyCellText(name, g_textBank->strings[0x958 / 4], 0x23);
        } else if (BOARD_ROWS[pos].used) {
            Utf8ToUnicode(BOARD_ROWS[pos].name, name, 0x23);
            pos++;
        } else {
            CopyCellText(name, g_textBank->strings[0x958 / 4], 0x23);
        }
        CopyBoardRecord(BOARD_CELLS[idx][2], g_fe_56D850);
        BOARD_CELLS[idx][2].m_text = (const char *)g_fe_467A28[idx - 1][1];
        BOARD_CELLS[idx][2].m_colour = g_feFade.m_selected;
        *(CVec2 *)&BOARD_CELLS[idx][2].m_pivotX = CVec2(0.0f, 0.5f);
        g_fe_467760[idx][2].a = (int)DrawFeCellFitA;
        g_fe_467760[idx][2].c = (int)&BOARD_CELLS[idx][2];
    }
    pos = 0;
    for (idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && BOARD_ROWS[pos].used) {
            UTF16 *text = g_fe_467A28[idx - 1][2];
            if (!BOARD_ROWS[pos].f1) {
                CopyBoardRecord(BOARD_CELLS[idx][3], g_fe_56D850);
                *(CVec2 *)&BOARD_CELLS[idx][3].m_pivotX = CVec2(0.5f, 0.0f);
                if (BOARD_ROWS[pos].f3) {
                    BoardApplyTime(text, BOARD_ROWS[pos].time);
                    BOARD_CELLS[idx][3].m_colour = g_feFade.m_selected;
                    g_fe_467760[idx][3].a = (int)DrawFeCellFitB;
                } else {
                    if (BOARD_ROWS[pos].f2) {
                        CopyCellText(text, g_textBank->strings[0x2c60 / 4], 0x23);
                        BOARD_CELLS[idx][3].m_colour = g_feFade.m_caption2;
                    } else {
                        CopyCellText(text, g_textBank->strings[0xba8 / 4], 0x23);
                        BOARD_CELLS[idx][3].m_colour = g_feFade.m_caption;
                    }
                    g_fe_467760[idx][3].a = (int)DrawFeCellFitA;
                }
                // Must stand here once, not in each arm.
                BOARD_CELLS[idx][3].m_text = (const char *)g_fe_467A28[idx - 1][2];
                g_fe_467760[idx][3].c = (int)&BOARD_CELLS[idx][3];
            } else {
                g_fe_56DB60[idx - 1].count = Min_114E0(5, BOARD_ROWS[pos].count);
                g_fe_56DB60[idx - 1].texture = g_strikePipTexture;
                g_fe_56DB60[idx - 1].size = CVec2(28.0f, 28.0f);
                g_fe_56DB60[idx - 1].colour = g_feFade.m_selected;
                g_fe_56DB60[idx - 1].uv0 = CVec2(0.0f, 0.0f);
                g_fe_56DB60[idx - 1].uv1 = CVec2(1.0f, 1.0f);
                g_fe_467760[idx][3].a = (int)BoardIconStrip;    // must stand before the pivot
                g_fe_56DB60[idx - 1].pivot = CVec2(0.0f, 0.5f);
                g_fe_467760[idx][3].c = (int)&g_fe_56DB60[idx - 1];
            }
            pos++;
        }
    }
    pos = 0;
    for (idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && BOARD_ROWS[pos].used) {
            UTF16 *text = g_fe_467A28[idx - 1][3];
            UTF16 *digits = text;
            int score = BOARD_ROWS[pos].score;
            if (score < 0) {
                *digits = g_minusSign;
                score = -score;
                digits++;
            }
            BoardApplyDigits(digits, score);
            CopyBoardRecord(BOARD_CELLS[idx][4], g_fe_56D850);
            BOARD_CELLS[idx][4].m_text = (const char *)g_fe_467A28[idx - 1][3];
            BOARD_CELLS[idx][4].m_colour = g_feFade.m_caption;
            g_fe_467760[idx][4].a = (int)DrawFeCellFitB;
            g_fe_467760[idx][4].c = (int)&BOARD_CELLS[idx][4];
            pos++;
        }
    }
    if (flag)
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
        spr.draw((CFeSprite *)&out, (char *)&spr + 0x20);
    }
}
SBoardIconSlot g_fe_56DB60[8];                           // 0x0056DB60
