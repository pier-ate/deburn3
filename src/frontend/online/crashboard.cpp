// The score table shown during an online crash game (crash inferred from its multiplier row, x0.5 and up): one column
// of figures per player and, when two players are shown, their total or their two names.
#define OWN_g_textBank            // must stay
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
#include "core/inobject.h"
#include <stdlib.h>
#include <float.h>
#include <stdio.h>
#include "core/conv.h"
#include "frontend/online/crashboard.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"                 // g_feFade.m_strings.m_next
#include "gamemodes/modec.h"                            // g_localPlayerKey
#include "gamemodes/modetext.h"                         // FormatWithText
#include "cg1/wstring.h"                                // IntToWStr, g_minusSign, g_thousandSep
#include "core/textbank.h"
#include "hud/hudwidget.h"                              // SetPromptText
#include "frontend/textpanel.h"                         // CB3TextComponent::BuildText
#include "frontend/online/onlinescreens.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krStatsTextHeight   = 35.0f;
const float krStatNameWidth     = 150.0f;
const float krStatValueWidth    = 140.0f;
const float krFirstColumnIndent = 40.0f;
const float krColumnGap         = 5.0f;
const float krRankTextHeight    = 20.0f;
const float krFooterTextTop     = 340.0f;
const float krCellGap           = 10.0f;
const float krTableEndMargin    = 20.0f;
const float krPageColumnWidth   = 140.0f;
const float krHeadingTextHeight = 28.0f;

const float krUnitWidth = krPageColumnWidth;                            // 0x0056E774 140
const float krTotalsPanelWidthInPixels = krFirstColumnIndent + krStatNameWidth + krColumnGap + krStatValueWidth + krTableEndMargin; // 0x0056E6F0 355
const float krStatsHeight = (krListBottom - krListTop) - 20.0f;         // 0x0056E6EC 305
const float krRankStatsX = (krMenuTotalWidth - krTotalsPanelWidthInPixels) * 0.5f; // 0x0056E6B8 142.5
const float krStatsTopY = krListTop + 10.0f;                            // 0x0056E750 95
const float krRankPanelSizeXInPixels = krUnitWidth + krFooterTextTop + krTableEndMargin; // 0x0056E710 500
const float krPlayerTableRise = (krListBottom - krListTop) - 20.0f;     // 0x0056E6E0 305
const float krBoardX = (krMenuTotalWidth - krRankPanelSizeXInPixels) * 0.5f; // 0x0056E6BC 70
const float krBoardStartY = krListTop + 10.0f;                          // 0x0056E6FC 95

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Some of them stand in the code as plain numbers and must stay so.
inline float UnplacedConstants252(float r) { return r * krRankTextHeight + r * krPopupHeight + r * krPopupWidth; }

// The online screens' shared per-frame update (0x8A730) and the title text box.
struct COnlinePlayerInput;
#define g_onlinePlayers IN_OBJECT(g_game, 0x7584, COnlinePlayerInput (*)[])  // 0x004AE724, stride 0x188
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, COnlinePlayerInput *player);   // 0x8A730

// The game mode's slot 17 (+0x44) returns the title text (the base declares `void V17()`).
struct CModeTitle
{
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16();
    virtual int GetTitle();
};

static inline void SetTitleText(const unsigned short *title)
{
    CONV_ALIGN_OBJ();
    g_widgetMgr.m_helpBar.SetText(title, 1, 0, 140.0f);   // the title's width (0x395D54, carstatbars.cpp's constant)
}

// Update must call UpdateOnlineScreen through this helper: called directly, functions further down take their
// parameters in other registers.
static __forceinline void BoardUpdate(CB3OnlineCrashResultsPage *screen, COnlinePlayerInput *player)
{
    UpdateOnlineScreen(screen, player);
}

// FUNCTION: 0x00096a90
// The screen's update: updates the table, then re-sets the title text when the game mode's title (mode slot 17)
// changes.
void CB3OnlineCrashResultsPage::Update()
{
    CONV_ALIGN_OBJ();
    if (g_feFade.m_phase == 5) {
        COnlinePlayerInput *player = (COnlinePlayerInput *)((char *)g_onlinePlayers + g_onlineActivePlayer * 0x188);
        BoardUpdate(this, player);
        if (g_game.current && g_game.current->mode) {
            CB3StageLogic *mode = g_game.current->mode;
            int title = ((CModeTitle *)mode)->GetTitle();
            int *shown = (int *)((char *)this + 0x40);
            if (*shown != title) {
                *shown = title;
                SetTitleText((const unsigned short *)title);
            }
        }
    }
}

// FUNCTION: 0x00096b00 ?AddRow@CB3OnlineCrashResultsPage@@
void CB3OnlineCrashResultsPage::AddRow(int arg)
{
    ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b30 ?ReplaceRow@CB3OnlineCrashResultsPage@@
void CB3OnlineCrashResultsPage::ReplaceRow(int arg)
{
    ((CB3RoadRageResultsPage *)this)->CB3RoadRageResultsPage::ReplaceRow(arg);     // 0x8A2F0: another class's slot 3, which does not use `this`
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b60 ?CompareOnlineRows@@
// qsort order: descending score, unused rows last.
int __cdecl CompareOnlineRows(const void *a, const void *b)
{
    const SOnlineBoardRow *rowA = (const SOnlineBoardRow *) a;
    const SOnlineBoardRow *rowB = (const SOnlineBoardRow *) b;
    if (!rowB->m_used) {
        return -1;
    }
    if (!rowA->m_used) {
        return 1;
    } else {
        int sa = rowA->m_score, sb = rowB->m_score;
        if (sa < sb) {
            return 1;
        }
        return (sa <= sb) - 1;
    }
}

void __stdcall LayoutCrashBoard(CB3OnlineCrashResultsPage *screen);        // 0x96BA0

extern CFeTextRecord g_fe_56D850;               // 0x0056D850 (template)
extern UTF16 g_fe_467A28[9][5][35];             // 0x00467A28
extern CFeTextRecord g_fe_56C850[9][5];         // 0x0056C850
// The caption uses a cell of the board.
#define g_boardCaptionRecord (g_fe_56C850[6][2])         // 0x0056D250 (the caption's record)
#define g_boardCaptionText (g_fe_467A28[6][2])         // 0x004682E8 (the caption's text buffer)
struct SFeCellDraw { void *draw; void *xform; CFeTextRecord *record; };
extern struct SFeStep g_fe_467760[][5];  // 0x00467760
#define g_boardCaptionDraw IN_OBJECT(g_fe_467760, 0x180, SFeCellDraw *)  // 0x004678E0
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell);                    // 0x1C3DB0 (callback; only its address is stored)
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                         // 0x1C4850 (callback; only its address is stored)

// The board's cell and step tables (same layouts as src/frontend/screens/boardinput.cpp).
// g_fe_467760 0x00467760 (SFeStep[9][5]), g_fe_467980 0x00467980: frontend/online/boardinput.h
extern CFeTextRecord g_fe_56C850[9][5];                         // 0x0056C850
extern char g_fe_467738[16];                                    // 0x00467738
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3A80 (callback; only its address is stored)

// FUNCTION: 0x00096ba0 ?LayoutCrashBoard@@YGXPAVCB3OnlineCrashResultsPage@@@Z
// Lays the board's seven text rows out (a copy of the template record per row, its text id by row, the
// cell and step tables), then places the board's panel (two layouts, by the totals flag) and refreshes it.
void __stdcall LayoutCrashBoard(CB3OnlineCrashResultsPage *screen)
{
    InitBoardLayout();
    for (int i = 0; i < 7; i++)
        g_fe_467980[i].a = krCellGap;
    *(int *)(g_fe_56D810 + 8) = 7;
    // Both layouts must be written out in full, their equal stores included.
    CVec4 colour;
    bool flag;
    if (screen->m_twoPlayers) {
        g_fe_467980[9].b = krStatNameWidth;
        g_fe_467980[9].a = krFirstColumnIndent;
        g_fe_467980[10].b = krStatValueWidth;
        g_fe_467980[10].a = krColumnGap;
        g_fe_467980[11].b = 0.0f;
        g_fe_467980[11].a = 0.0f;
        g_fe_467980[12].b = krUnitWidth;
        g_fe_467980[12].a = krColumnGap;
        flag = false;
        colour = g_feFade.m_selected;
    } else {
        g_fe_467980[9].b = krStatNameWidth;
        g_fe_467980[9].a = krFirstColumnIndent;
        g_fe_467980[10].b = krStatValueWidth;
        g_fe_467980[10].a = krColumnGap;
        flag = true;
        colour = g_feFade.m_selected;
    }
    for (int i = 0; i < 7; i++) {
        // Copy of the template, field by field: CopyRowRecord of boardinput.cpp (used in 0x8B440) written out.
        CFeTextRecord &rec = g_fe_56C850[i][0];
        const CFeTextRecord &tmpl = g_fe_56D850;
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
        bool draw = true;
        switch (i) {
        case 0:
            g_fe_56C850[i][0].m_text = 0;
            draw = false;
            break;
        case 1:
            g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2db];
            break;
        case 2:
            g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2dd];
            break;
        case 3:
            g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2dc];
            break;
        case 4:
            g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2de];
            break;
        case 5:
            g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2df];
            break;
        case 6:
            if (screen->m_showTotal) {
                g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2ef];
            } else {
                g_fe_56C850[i][0].m_text = 0;
                draw = false;
            }
            break;
        }
        if (draw) {
            CVec2 centre(0.0f, 0.5f);
            *(int *)&g_fe_56C850[i][0].m_pivotX = *(const int *)&centre.x;
            *(int *)&g_fe_56C850[i][0].m_pivotY = *(const int *)&centre.y;
            g_fe_56C850[i][0].m_colour = colour;
            *(float *)&g_fe_56C850[i][0].m_height = 20.0f;
            g_fe_467760[i][0].a = (int)DrawFeCellFitA;
            g_fe_467760[i][0].b = (int)FeDrawCellTextA;
            g_fe_467760[i][0].c = (int)&rec;
        } else {
            g_fe_467760[i][0].a = 0;
            g_fe_467760[i][0].b = 0;
            g_fe_467760[i][0].c = 0;
        }
    }
    if (screen->m_twoPlayers) {
        float v1 = krBoardX, v2 = krBoardStartY, v3 = krRankPanelSizeXInPixels, v4 = krPlayerTableRise;
        *(CVec2 *)((char *)screen + 0x08) = CVec2(v1, v2);
        *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
        *(CVec2 *)((char *)screen + 0x18) = CVec2(v3, v4);
        CVec2 size(v3, v4);
        CVec2 zero(0.0f, 0.0f);
        CVec2 anchor(v1, v2);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &zero, flag, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_table.FitToText();
    } else {
        float v1 = krRankStatsX, v2 = krStatsTopY, v3 = krTotalsPanelWidthInPixels, v4 = krStatsHeight;
        *(CVec2 *)((char *)screen + 0x08) = CVec2(v1, v2);
        *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
        *(CVec2 *)((char *)screen + 0x18) = CVec2(v3, v4);
        CVec2 size(v3, v4);
        CVec2 zero(0.0f, 0.0f);
        CVec2 anchor(v1, v2);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &zero, flag, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_table.FitToText();
    }
}

// The board's cell text (row, column), the per-column prompt styles, and the first style they copy.
extern UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
extern SBoardStyle g_fe_56D6B0[5];                              // 0x0056D6B0 (0x40 bytes apart)
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf, const SPromptOwner *owner,
                    const SPromptText *text);                   // 0x8A340 (callback; only its address is stored)

static __forceinline void CopyBoardStyle(SBoardStyle &s, const SBoardStyle &t)
{
    s.colour = t.colour;
    *(int *)&s.m_pivotX = *(const int *)&t.m_pivotX;        // these must be copied as ints, m_height as a float
    *(int *)&s.m_pivotY = *(const int *)&t.m_pivotY;
    *(int *)&s.m_scaleX = *(const int *)&t.m_scaleX;
    *(int *)&s.m_scaleY = *(const int *)&t.m_scaleY;
    s.m_height = t.m_height;
    *(int *)&s.m_font = *(const int *)&t.m_font;
    s.text = t.text;
    *(int *)&s.m_2c = *(const int *)&t.m_2c;
    *(int *)&s.m_30 = *(const int *)&t.m_30;
}

// Copies the template style, then sets this column's fields. The copy must go through references of its own, the
// fields after it through the full table path.
static __forceinline void FillBoardStyle(int column, const UTF16 *text, float size)
{
    CopyBoardStyle(g_fe_56D6B0[column], *(const SBoardStyle *)&g_fe_56D660);
    CVec2 centre(1.0f, 0.5f);
    *(int *)&g_fe_56D6B0[column].m_pivotX = *(const int *)&centre.x;
    *(int *)&g_fe_56D6B0[column].m_pivotY = *(const int *)&centre.y;
    g_fe_56D6B0[column].m_height = size;
    g_fe_56D6B0[column].text = text;
}

static __forceinline void CopyBoardRecord(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    rec.m_00 = tmpl.m_00;
    *(int *)&rec.m_10 = *(const int *)&tmpl.m_10;
    *(int *)&rec.m_14 = *(const int *)&tmpl.m_14;
    *(int *)&rec.m_18 = *(const int *)&tmpl.m_18;
    *(int *)&rec.m_1c = *(const int *)&tmpl.m_1c;
    rec.m_colour = tmpl.m_colour;
    *(int *)&rec.m_pivotX = *(const int *)&tmpl.m_pivotX;
    *(int *)&rec.m_pivotY = *(const int *)&tmpl.m_pivotY;
    rec.m_scaleX = tmpl.m_scaleX;
    rec.m_scaleY = tmpl.m_scaleY;
    *(float *)&rec.m_height = *(const float *)&tmpl.m_height;
    rec.m_font = tmpl.m_font;
    rec.m_text = tmpl.m_text;
    rec.m_style = tmpl.m_style;
}

// Copies at most n - 1 characters and terminates.
static __forceinline void CopyBoardText(UTF16 *dst, const UTF16 *src, int n)
{
    UTF16 *end = dst + n - 1;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

#define BOARD_ROW_INT(r, off) (*(const int *)((const char *)&(r) + (off)))

// FillCrashBoardColumn and Refresh must call IntToWStr through this helper: called directly, it takes its parameters in other
// registers.
static __forceinline void BoardDigits(UTF16 *p, unsigned n, UTF16 sep)
{
    IntToWStr(p, n, 0, sep);
}

// The text of one signed number.
static __forceinline void BoardNumber(UTF16 *dst, int value)
{
    if (value < 0) {
        value = -value;         // must come before the store
        *dst = g_minusSign;
        dst++;
    }
    BoardDigits(dst, value, g_thousandSep);
}

// FUNCTION: 0x00096fe0 ?FillCrashBoardColumn@@YGXHH@Z
// Lays out column `column` of the board for seven rows: the player's name (a prompt-styled cell), then
// the numbers (kills, ..., score) as fit-to-cell text records. An unused entry gets the placeholder text
// (row 0) or an empty record.
void __stdcall FillCrashBoardColumn(int row, int column)
{
    // Must be the full path at every use, not a reference local.
#define r g_onlineBoard[row]
    for (int j = 0; j < 7; j++) {
        if (r.m_used) {
            bool show = true;
            char text[0x23];
            int value;
            switch (j) {
            case 0:
                _snprintf(text, 0x23, "%s", r.m_player);
                Utf8ToUnicode(text, g_fe_467A28[0][column], 0x23);
                break;
            case 1:
                BoardNumber(g_fe_467A28[1][column], BOARD_ROW_INT(r, 0x18));
                break;
            case 2:
                BoardNumber(g_fe_467A28[2][column], BOARD_ROW_INT(r, 0x24));
                break;
            case 3:
                value = BOARD_ROW_INT(r, 0x20);
                if (value < 0) {
                    _snprintf(text, 0x23, "x0.5");
                } else if (value == 0) {
                    show = false;
                } else {
                    _snprintf(text, 0x23, "x%d", value);
                }
                Utf8ToUnicode(text, g_fe_467A28[3][column], 0x23);
                break;
            case 4:
                if (BOARD_ROW_INT(r, 0x20) == 0) {
                    show = false;
                    break;
                }
                BoardNumber(g_fe_467A28[4][column], r.m_score);
                break;
            case 5:
                _snprintf(text, 0x23, "%d", BOARD_ROW_INT(r, 0x1c));
                Utf8ToUnicode(text, g_fe_467A28[5][column], 0x23);
                break;
            }
            if (j == 0) {
                FillBoardStyle(column, g_fe_467A28[0][column], krHeadingTextHeight);
                g_fe_467760[0][column].a = (int)DrawPromptText;
                g_fe_467760[0][column].b = (int)FeTextBoxSize;
                g_fe_467760[0][column].c = (int)&g_fe_56D6B0[column];
            } else if (show) {
                g_fe_56C850[j][column] = g_fe_56D850;
                g_fe_56C850[j][column].m_text = (const char *)g_fe_467A28[j][column];
                g_fe_56C850[j][column].m_colour = g_feFade.m_caption;
                CVec2 centre(1.0f, 0.5f);
                *(int *)&g_fe_56C850[j][column].m_pivotX = *(const int *)&centre.x;
                *(int *)&g_fe_56C850[j][column].m_pivotY = *(const int *)&centre.y;
                g_fe_467760[j][column].a = (int)DrawFeCellFitA;
                g_fe_467760[j][column].b = (int)FeDrawCellTextA;
                g_fe_467760[j][column].c = (int)&g_fe_56C850[j][column];
            } else {
                g_fe_467760[j][column].a = 0;
                g_fe_467760[j][column].c = 0;
                g_fe_467760[j][column].b = 0;
            }
        } else if (j == 0) {
            CopyBoardText(g_fe_467A28[0][column], g_textBank->strings[0x256], 0x23);
            FillBoardStyle(column, g_fe_467A28[0][column], krStatsTextHeight);
            g_fe_467760[0][column].a = (int)DrawPromptText;
            g_fe_467760[0][column].b = (int)FeTextBoxSize;
            g_fe_467760[0][column].c = (int)&g_fe_56D6B0[column];
        } else {
            CopyBoardRecord(g_fe_56C850[j][column], g_fe_56D850);
            g_fe_56C850[j][column].m_text = 0;
            g_fe_467760[j][column].a = 0;
            g_fe_467760[j][column].b = 0;
            g_fe_467760[j][column].c = (int)&g_fe_56C850[j][column];
        }
    }
#undef r
}

// Refresh must call FormatWithText through this helper, for the same reason.
static __forceinline void BoardNameText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// FUNCTION: 0x00097520 ?Refresh@CB3OnlineCrashResultsPage@@QAEXXZ
// Lays the sorted table out: the local player's row is shown first, and with the totals flag the
// caption gets the sum of the first two scores, otherwise the first two players' names.
void CB3OnlineCrashResultsPage::Refresh()
{
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        LayoutCrashBoard(this);
    }
    int me;
    if (m_twoPlayers) {
        me = 0;
    } else {
        me = 0;
        int i = 0;
        for (const SOnlineBoardRow *r = g_onlineBoard; (int)&r->m_player < (int)&g_onlineBoard[8].m_player; r++, i++) {
            if (r->m_player == &g_localPlayerKey) {
                me = i;
                break;
            }
        }
    }
    FillCrashBoardColumn(me, 1);
    if (!m_twoPlayers)
        goto done;
    FillCrashBoardColumn(1, 3);
    if (m_showTotal) {
        int total = 0;
        for (const SOnlineBoardRow *r = g_onlineBoard; (int)&r->m_score < (int)&g_onlineBoard[2].m_score; r++) {
            if (r->m_used)
                total += r->m_score;
        }
        UTF16 *dst = g_boardCaptionText;
        if (total < 0) {
            g_boardCaptionText[0] = g_minusSign;
            total = -total;
            dst = g_boardCaptionText + 1;
        }
        BoardDigits(dst, total, g_thousandSep);
        CFeTextRecord &rec = g_boardCaptionRecord;
        const CFeTextRecord &tmpl = g_fe_56D850;
        // The order and the types of the copies must stay.
        rec.m_00 = tmpl.m_00;
        *(int *)&rec.m_10 = *(const int *)&tmpl.m_10;
        *(float *)&rec.m_height = *(const float *)&tmpl.m_height;
        *(int *)&rec.m_14 = *(const int *)&tmpl.m_14;
        *(int *)&rec.m_18 = *(const int *)&tmpl.m_18;
        *(int *)&rec.m_1c = *(const int *)&tmpl.m_1c;
        CVec2 centre(0.0f, 0.5f);
        rec.m_scaleX = tmpl.m_scaleX;
        rec.m_scaleY = tmpl.m_scaleY;
        rec.m_font = tmpl.m_font;
        rec.m_style = tmpl.m_style;
        rec.m_text = (const char *)g_boardCaptionText;
        *(int *)&rec.m_pivotX = *(const int *)&centre.x;
        *(int *)&rec.m_pivotY = *(const int *)&centre.y;
        rec.m_colour = g_feFade.m_caption;
        g_boardCaptionDraw.draw = (void *)DrawFeCellTextXformA;
        g_boardCaptionDraw.record = &rec;
        g_boardCaptionDraw.xform = (void *)FeDrawCellTextA;
    } else if (g_onlineBoard[0].m_used && g_onlineBoard[1].m_used) {
        unsigned short *text = g_feFade.m_strings.m_next;
        const CPlayerKey *key = g_onlineBoard[0].m_player;
        g_feFade.m_strings.m_next += 0x40;
        {
            CUtf8Text name = { (const char *)key };
            BoardNameText(name, text, g_textBank->strings[0x2F0]);
        }
        {
            // The two blocks must stay. With these flags BuildText makes a prompt text and does not use a8 and a9.
            CVec2 pivot(0.5f, 0.5f);
            CVec2 pos(320.0f, krFooterTextTop);
            g_widgetMgr.m_text.BuildText(false, &pos, &pivot, text, krStatsTextHeight, 0.0f, 0, 1);
        }
    }
done:
    g_widgetMgr.m_table.FitToText();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// The table's cells and rows, used by the other online score tables too.
SFeCell g_fe_467980[14];                                 // 0x00467980
UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
extern char g_fe_468678[];
char g_fe_468678[72];                                    // 0x00468678
SOnlineBoardRow g_onlineBoard[8];                        // 0x004686C0
// ==== end of data ====
