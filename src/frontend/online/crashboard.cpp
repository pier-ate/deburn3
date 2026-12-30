// The results of an online crash game: one column of figures with captions for the own player, or two for both players and
// then their total or the name of the better one.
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
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next
#include "gamemodes/onlinemodeglobals.h"                // g_localPlayerKey
#include "gamemodes/modetext.h"                         // FormatWithText
#include "cg1/wstring.h"                                // IntToWStr, g_minusSign, g_thousandSep
#include "core/textbank.h"
#include "hud/hudwidget.h"                              // SetPromptText
#include "frontend/textpanel.h"                         // CB3TextComponent::BuildText
#include "frontend/online/onlinescreens.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
// krFooterTextTop is the height of the middle of the text "... wins" (its pivot is 0.5, 0.5). The same number is also the width of
// the first two columns with their gaps and the gap before the third (40 + 150 + 5 + 140 + 5).
// krStatsTextHeight is the height of that text and of "pending", krHeadingTextHeight that of the names.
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

// The online result boards' shared per-frame update (0x8A730) and the help line.
struct CPad;
#define g_pads IN_OBJECT(g_game, 0x7584, CPad (*)[])  // 0x004AE724, stride 0x188
#define g_padOfPlayer1 IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, CPad *player);   // 0x8A730

// The columns of the board: the captions, the first player's figures, the total of both and the second player's figures.
enum { COL_CAPTION, COL_PLAYER, COL_TOTAL, COL_PLAYER_2 };
// Its rows. The last one has only the total of both players.
enum { ROW_NAME, ROW_CRASH_SCORE, ROW_BONUS, ROW_MULTIPLIER, ROW_SCORE, ROW_CARS_TOTALED, ROW_COMBINED_SCORE, BOARD_ROWS };

static inline void SetHelpLine(const unsigned short *help)
{
    CONV_ALIGN_OBJ();
    g_widgetMgr.m_helpBar.SetText(help, 1, 0, 140.0f);   // (the 140 is read at 0x395D54, carstatbars.cpp's constant)
}

// Update must call UpdateOnlineScreen through this helper: called directly, functions further down take their
// parameters in other registers.
static __forceinline void BoardUpdate(CB3OnlineCrashResultsPage *screen, CPad *player)
{
    UpdateOnlineScreen(screen, player);
}

// FUNCTION: 0x00096a90
// The screen's update: the part all online result boards share, then a new help text when the game mode (mode slot 17) gives
// another one than the one shown.
void CB3OnlineCrashResultsPage::Update()
{
    CONV_ALIGN_OBJ();
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        CPad *player = &g_pads[g_padOfPlayer1];
        BoardUpdate(this, player);
        if (g_game.current && g_game.current->mode) {
            CB3StageLogic *mode = g_game.current->mode;
            const unsigned short *help = mode->GetResultsPageString();
            if (m_shownHelp != help) {
                m_shownHelp = help;
                SetHelpLine(help);
            }
        }
    }
}

// FUNCTION: 0x00096b00 ?AddRow@CB3OnlineCrashResultsPage@@
// Takes in a player's result and sorts the table again.
void CB3OnlineCrashResultsPage::AddRow(const SOnlineBoardRow *newRow)
{
    StoreRow(newRow);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b30 ?ReplaceRow@CB3OnlineCrashResultsPage@@
// A new result of a player who is in the table already.
void CB3OnlineCrashResultsPage::ReplaceRow(const SOnlineBoardRow *newRow)
{
    ((CB3RoadRageResultsPage *)this)->CB3RoadRageResultsPage::ReplaceRow(newRow);    // 0x8A2F0: another class's slot 3, which does not use `this`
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
        int scoreA = rowA->m_score, scoreB = rowB->m_score;
        if (scoreA < scoreB) {
            return 1;
        }
        return (scoreA <= scoreB) - 1;
    }
}

void __stdcall LayoutCrashBoard(CB3OnlineCrashResultsPage *screen);        // 0x96BA0

extern CFeTextRecord g_feBoardRecordTemplate;               // 0x0056D850 (template)
extern UTF16 g_feBoardTexts[9][5][35];             // 0x00467A28
extern CFeTextRecord g_feBoardRecords[9][5];         // 0x0056C850
// The cell of the total of both players.
#define g_boardTotalRecord (g_feBoardRecords[ROW_COMBINED_SCORE][COL_TOTAL])         // 0x0056D250 (its record)
#define g_boardTotalText (g_feBoardTexts[ROW_COMBINED_SCORE][COL_TOTAL])         // 0x004682E8 (its text buffer)
extern struct SFeBoardCell g_feBoardCells[][5];  // 0x00467760
#define g_boardTotalCell (g_feBoardCells[ROW_COMBINED_SCORE][COL_TOTAL])  // 0x004678E0
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell);                    // 0x1C3DB0 (callback; only its address is stored)
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell);                         // 0x1C4850 (callback; only its address is stored)

// The board's cell and step tables (same layouts as src/frontend/screens/boardinput.cpp).
// g_feBoardCells 0x00467760 (SFeBoardCell[9][5]), g_feBoardTracks 0x00467980: frontend/online/boardinput.h
extern CFeTextRecord g_feBoardRecords[9][5];                         // 0x0056C850
extern char g_feBoardBars[16];                                    // 0x00467738
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3A80 (callback; only its address is stored)

// FUNCTION: 0x00096ba0 ?LayoutCrashBoard@@YGXPAVCB3OnlineCrashResultsPage@@@Z
// Lays the board's seven text rows out (a copy of the template record per row, its text id by row, the
// cell and step tables), then places the board's panel (wider for two players) and refreshes it.
void __stdcall LayoutCrashBoard(CB3OnlineCrashResultsPage *screen)
{
    InitBoardLayout();
    for (int i = 0; i < BOARD_ROWS; i++)
        g_feBoardTracks[i].gap = krCellGap;
    g_feBoardGrid.numRows = BOARD_ROWS;
    // The widths of the columns: captions and one or two players.
    // Both layouts must be written out in full, their equal stores included.
    CVec4 colour;
    bool flag;
    if (screen->m_twoPlayers) {
        BOARD_COLUMN(COL_CAPTION).size = krStatNameWidth;
        BOARD_COLUMN(COL_CAPTION).gap = krFirstColumnIndent;
        BOARD_COLUMN(COL_PLAYER).size = krStatValueWidth;
        BOARD_COLUMN(COL_PLAYER).gap = krColumnGap;
        BOARD_COLUMN(COL_TOTAL).size = 0.0f;
        BOARD_COLUMN(COL_TOTAL).gap = 0.0f;
        BOARD_COLUMN(COL_PLAYER_2).size = krUnitWidth;
        BOARD_COLUMN(COL_PLAYER_2).gap = krColumnGap;
        flag = false;
        colour = g_frontEndShared.m_selected;
    } else {
        BOARD_COLUMN(COL_CAPTION).size = krStatNameWidth;
        BOARD_COLUMN(COL_CAPTION).gap = krFirstColumnIndent;
        BOARD_COLUMN(COL_PLAYER).size = krStatValueWidth;
        BOARD_COLUMN(COL_PLAYER).gap = krColumnGap;
        flag = true;
        colour = g_frontEndShared.m_selected;
    }
    // The captions, one per row; the first row has none (the players' names stand there).
    for (int i = 0; i < BOARD_ROWS; i++) {
        // Copy of the template, field by field: CopyRowRecord of boardinput.cpp (used in 0x8B440) written out.
        CFeTextRecord &rec = g_feBoardRecords[i][0];
        const CFeTextRecord &tmpl = g_feBoardRecordTemplate;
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
        bool draw = true;
        switch (i) {
        case ROW_NAME:
            g_feBoardRecords[i][0].m_text = 0;
            draw = false;
            break;
        case ROW_CRASH_SCORE:
            g_feBoardRecords[i][0].m_text = g_textBank->strings[TEXT_CRASH_SCORE];
            break;
        case ROW_BONUS:
            g_feBoardRecords[i][0].m_text = g_textBank->strings[TEXT_BONUSES];
            break;
        case ROW_MULTIPLIER:
            g_feBoardRecords[i][0].m_text = g_textBank->strings[TEXT_MULTIPLIER];
            break;
        case ROW_SCORE:
            g_feBoardRecords[i][0].m_text = g_textBank->strings[TEXT_TOTAL_SCORE];
            break;
        case ROW_CARS_TOTALED:
            g_feBoardRecords[i][0].m_text = g_textBank->strings[TEXT_VEHICLES_TOTALED];
            break;
        case ROW_COMBINED_SCORE:
            if (screen->m_showTotal) {
                g_feBoardRecords[i][0].m_text = g_textBank->strings[TEXT_COMBINED_SCORE];
            } else {
                g_feBoardRecords[i][0].m_text = 0;
                draw = false;
            }
            break;
        }
        if (draw) {
            CVec2 leftPivot(0.0f, 0.5f);
            g_feBoardRecords[i][0].m_pivot = leftPivot;
            g_feBoardRecords[i][0].m_colour = colour;
            g_feBoardRecords[i][0].m_height = 20.0f;
            g_feBoardCells[i][0].draw = (PTableCellCb)DrawFeCellFitA;
            g_feBoardCells[i][0].measure = (PTableCellCb)FeGetCellTextSizeA;
            g_feBoardCells[i][0].record = &rec;
        } else {
            g_feBoardCells[i][0].draw = 0;
            g_feBoardCells[i][0].measure = 0;
            g_feBoardCells[i][0].record = 0;
        }
    }
    // The panel behind the table, wider for two players.
    if (screen->m_twoPlayers) {
        float left = krBoardX, top = krBoardStartY, width = krRankPanelSizeXInPixels, height = krPlayerTableRise;
        screen->m_anchor = CVec2(left, top);
        screen->m_pivot = CVec2(0.0f, 0.0f);
        screen->m_size = CVec2(width, height);
        CVec2 size(width, height);
        CVec2 zero(0.0f, 0.0f);
        CVec2 anchor(left, top);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &zero, flag, &g_feBoardGrid, (CFeSpriteDef **)g_feBoardBars);
        g_widgetMgr.m_table.FitToText();
    } else {
        float left = krRankStatsX, top = krStatsTopY, width = krTotalsPanelWidthInPixels, height = krStatsHeight;
        screen->m_anchor = CVec2(left, top);
        screen->m_pivot = CVec2(0.0f, 0.0f);
        screen->m_size = CVec2(width, height);
        CVec2 size(width, height);
        CVec2 zero(0.0f, 0.0f);
        CVec2 anchor(left, top);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &zero, flag, &g_feBoardGrid, (CFeSpriteDef **)g_feBoardBars);
        g_widgetMgr.m_table.FitToText();
    }
}

// The board's cell text (row, column), the per-column prompt styles, and the first style they copy.
extern UTF16 g_feBoardTexts[9][5][35];                             // 0x00467A28
extern SBoardStyle g_feBoardStyles[5];                              // 0x0056D6B0 (0x40 bytes apart)
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf, const SPromptOwner *owner,
                    const SPromptText *text);                   // 0x8A340 (callback; only its address is stored)

static __forceinline void CopyBoardStyle(SBoardStyle &s, const SBoardStyle &t)
{
    s.colour = t.colour;
    s.pivot = t.pivot;
    s.scale = t.scale;
    s.height = t.height;
    s.font = t.font;
    s.text = t.text;
    s.style = t.style;
    s.colourStyle = t.colourStyle;
}

// Copies the template style, then sets this column's fields. The copy must go through references of its own, the
// fields after it through the full table path.
static __forceinline void FillBoardStyle(int column, const UTF16 *text, float size)
{
    CopyBoardStyle(g_feBoardStyles[column], g_feBoardStyleTemplate);
    CVec2 rightPivot(1.0f, 0.5f);
    g_feBoardStyles[column].pivot = rightPivot;
    g_feBoardStyles[column].height = size;
    g_feBoardStyles[column].text = text;
}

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
// Fills column `column` of the board with entry `row` of g_onlineBoard: the player's name (a prompt-styled cell), then
// crash score, bonus, multiplier, total score and number of cars totaled as fit-to-cell text records. An unused entry gets
// "pending" as its name and no figures.
void __stdcall FillCrashBoardColumn(int row, int column)
{
    // Must be the full path at every use, not a reference local.
#define r g_onlineBoard[row]
    for (int j = 0; j < BOARD_ROWS; j++) {
        if (r.m_used) {
            // The text of the cell; a multiplier of 0 hides itself and the total score.
            bool show = true;
            char text[0x23];
            int value;
            switch (j) {
            case ROW_NAME:
                _snprintf(text, 0x23, "%s", r.m_player);
                Utf8ToUnicode(text, g_feBoardTexts[ROW_NAME][column], 0x23);
                break;
            case ROW_CRASH_SCORE:
                BoardNumber(g_feBoardTexts[ROW_CRASH_SCORE][column], r.m_crashScore);
                break;
            case ROW_BONUS:
                BoardNumber(g_feBoardTexts[ROW_BONUS][column], r.m_bonus);
                break;
            case ROW_MULTIPLIER:
                value = r.m_multiplier;
                if (value < 0) {
                    _snprintf(text, 0x23, "x0.5");
                } else if (value == 0) {
                    show = false;
                } else {
                    _snprintf(text, 0x23, "x%d", value);
                }
                Utf8ToUnicode(text, g_feBoardTexts[ROW_MULTIPLIER][column], 0x23);
                break;
            case ROW_SCORE:
                if (r.m_multiplier == 0) {
                    show = false;
                    break;
                }
                BoardNumber(g_feBoardTexts[ROW_SCORE][column], r.m_score);
                break;
            case ROW_CARS_TOTALED:
                _snprintf(text, 0x23, "%d", r.m_numTotaled);
                Utf8ToUnicode(text, g_feBoardTexts[ROW_CARS_TOTALED][column], 0x23);
                break;
            }
            // How the cell is drawn.
            if (j == ROW_NAME) {
                FillBoardStyle(column, g_feBoardTexts[0][column], krHeadingTextHeight);
                g_feBoardCells[0][column].draw = (PTableCellCb)DrawPromptText;
                g_feBoardCells[0][column].measure = (PTableCellCb)FeTextBoxSize;
                g_feBoardCells[0][column].record = &g_feBoardStyles[column];
            } else if (show) {
                g_feBoardRecords[j][column] = g_feBoardRecordTemplate;
                g_feBoardRecords[j][column].m_text = g_feBoardTexts[j][column];
                g_feBoardRecords[j][column].m_colour = g_frontEndShared.m_caption;
                CVec2 rightPivot(1.0f, 0.5f);
                g_feBoardRecords[j][column].m_pivot = rightPivot;
                g_feBoardCells[j][column].draw = (PTableCellCb)DrawFeCellFitA;
                g_feBoardCells[j][column].measure = (PTableCellCb)FeGetCellTextSizeA;
                g_feBoardCells[j][column].record = &g_feBoardRecords[j][column];
            } else {
                g_feBoardCells[j][column].draw = 0;
                g_feBoardCells[j][column].record = 0;
                g_feBoardCells[j][column].measure = 0;
            }
        } else if (j == ROW_NAME) {
            CopyBoardText(g_feBoardTexts[0][column], g_textBank->strings[TEXT_PENDING], 0x23);
            FillBoardStyle(column, g_feBoardTexts[0][column], krStatsTextHeight);
            g_feBoardCells[0][column].draw = (PTableCellCb)DrawPromptText;
            g_feBoardCells[0][column].measure = (PTableCellCb)FeTextBoxSize;
            g_feBoardCells[0][column].record = &g_feBoardStyles[column];
        } else {
            CopyBoardRecord(g_feBoardRecords[j][column], g_feBoardRecordTemplate);
            g_feBoardRecords[j][column].m_text = 0;
            g_feBoardCells[j][column].draw = 0;
            g_feBoardCells[j][column].measure = 0;
            g_feBoardCells[j][column].record = &g_feBoardRecords[j][column];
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
// Lays the sorted table out. For one player: only the local player's figures. For two: the first two entries side by side, and
// with m_showTotal the sum of their scores, otherwise a line below saying that the first one wins.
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
    FillCrashBoardColumn(me, COL_PLAYER);
    if (!m_twoPlayers)
        goto done;
    FillCrashBoardColumn(1, COL_PLAYER_2);
    if (m_showTotal) {
        int total = 0;
        for (const SOnlineBoardRow *r = g_onlineBoard; (int)&r->m_score < (int)&g_onlineBoard[2].m_score; r++) {
            if (r->m_used)
                total += r->m_score;
        }
        UTF16 *dst = g_boardTotalText;
        if (total < 0) {
            g_boardTotalText[0] = g_minusSign;
            total = -total;
            dst = g_boardTotalText + 1;
        }
        BoardDigits(dst, total, g_thousandSep);
        CFeTextRecord &rec = g_boardTotalRecord;
        const CFeTextRecord &tmpl = g_feBoardRecordTemplate;
        // The order and the types of the copies must stay.
        rec.m_shadowColour = tmpl.m_shadowColour;
        rec.m_shadowOffset = tmpl.m_shadowOffset;
        rec.m_height = tmpl.m_height;
        rec.m_outlineSize = tmpl.m_outlineSize;
        CVec2 leftPivot(0.0f, 0.5f);
        rec.m_scale = tmpl.m_scale;
        rec.m_font = tmpl.m_font;
        rec.m_style = tmpl.m_style;
        rec.m_text = g_boardTotalText;
        rec.m_pivot = leftPivot;
        rec.m_colour = g_frontEndShared.m_caption;
        g_boardTotalCell.draw = (PTableCellCb)DrawFeCellTextXformA;
        g_boardTotalCell.record = &rec;
        g_boardTotalCell.measure = (PTableCellCb)FeGetCellTextSizeA;
    } else if (g_onlineBoard[0].m_used && g_onlineBoard[1].m_used) {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        const CPlayerKey *key = g_onlineBoard[0].m_player;
        g_frontEndShared.m_strings.m_next += 0x40;
        {
            CUtf8Text name = { (const char *)key };
            BoardNameText(name, text, g_textBank->strings[TEXT_WINS]);
        }
        {
            // The two blocks must stay. Without `wrap` and with effects BuildText does not use the width 0 and the flags 0.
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
SFeBoardTrack g_feBoardTracks[14];                                 // 0x00467980
UTF16 g_feBoardTexts[9][5][35];                             // 0x00467A28
extern char g_feBoardWorkText[];
char g_feBoardWorkText[72];                                    // 0x00468678
char g_unknown4686AC[0x14];                              // 0x004686AC nothing touches these two
SOnlineBoardRow g_onlineBoard[8];                        // 0x004686C0
char g_unknown468880[0x1C];                              // 0x00468880
// ==== end of data ====
