// The results board of an online race (class CB3RaceResultsPage): a row per player with rank, name, best lap, total time and
// takedowns.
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

const float krWorstLapTime = 3.402823466e+38f;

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
#include "core/conv.h"
#include "core/rdataconst.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/posteventpage.h"
#include "frontend/afterrace.h"
#include "frontend/postevent.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/crashboard.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "frontend/online/boardinput.h"
#include "gamemodes/onlinemodeglobals.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "score/crashmessage.h"
#include "frontend/raceresults.h"
#include "frontend/helpbar.h"
#include "frontend/felist.h"
#include "frontend/online/onlinefe.h"
#include <stdlib.h>
#include <stdio.h>
#include <float.h>
#include "frontend/fetextrecord.h"
#include "frontend/fetext.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krRankTextHeight   = 35.0f;
const float krPlayerRowGap       = 13.0f;
const float krFirstColumnWidth = 40.0f;
extern const int kBoardHeadingTexts[4] = { TEXT_BOARD_NAME, TEXT_BOARD_BEST_LAP, TEXT_BOARD_TOTAL_TIME, TEXT_BOARD_TAKEDOWNS };   // 0x00392114
extern const int kBoardRankIds[6] = { TEXT_1ST, TEXT_1ST + 1, TEXT_1ST + 2, TEXT_1ST + 3, TEXT_1ST + 4, TEXT_1ST + 5 };   // 0x00392124
extern const char g_cpuNames[5][10] = { { "CPU 1" }, { "CPU 2" }, { "CPU 3" }, { "CPU 4" }, { "CPU 5" } };   // 0x0039213C read by afterrace.cpp

// The game has an object here that leaves nothing in the image; a zero vector fits. Its name is a guess.
const CVec2 kBoardPivot(0.0f, 0.0f);
extern const float krBoardAnchorX = krMenuRightMargin;                  // 0x0056C5C4 30
extern const float krBoardTop = krListTop + 10.0f;                      // 0x0056C59C 95
extern const float krPanelSpan = krMenuPageRightEdge - krMenuRightMargin; // 0x0056C570 580
extern const float krTableHeight = (krListBottom - krListTop) - 20.0f;  // 0x0056C5BC 305

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Some of them stand in the code as plain numbers and must stay so.
inline float UnplacedConstants237(float r) { return r * krWorstLapTime + r * krRankTextHeight + r * krPlayerRowGap + r * krFirstColumnWidth + r * krPopupWidth; }

// 0x8A730 (this=EAX, player=EDI): the online screens' shared per-frame update (boardinput.cpp).
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, CPad *player);
#include "frontend/drivermenu.h"        // FormatTextArgs
#include "frontend/feheap.h"            // CFeWidget
#include "game/racers.h"                // g_raceState

// 0x89330 lays the board out.
void __stdcall LayoutRaceBoard(CB3RaceResultsPage *screen);

// The columns of the board.
enum { COL_RANK, COL_NAME, COL_BEST_LAP, COL_TOTAL_TIME, COL_TAKEDOWNS };

// ONLY-MATCHING: gives 0x88890 a 16-byte aligned stack frame. The unused vector must stand in this helper, not in the
// function itself.
static __forceinline void BoardAlign16()
{
    CVec4 conv16;
    (void)conv16;
}

// The board's cell tables (same layouts as src/frontend/online/crashboard.cpp).
// SFeBoardCell / g_feBoardCells 0x00467760: frontend/online/boardinput.h
extern CFeTextRecord g_feBoardRecords[9][5];                         // 0x0056C850
extern CFeTextRecord g_feBoardRecordTemplate;                               // 0x0056D850 (template)
extern UTF16 g_feBoardTexts[9][5][35];                             // 0x00467A28
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3A80 (callback; only its address is stored)

static __forceinline void CopyCellText(UTF16 *dst, const UTF16 *src)
{
    UTF16 *end = dst + 0x22;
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

static __forceinline void CopyBoardCell(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    CONV_ALIGN16_OBJ();
    rec.m_outlineColour = tmpl.m_outlineColour;
    rec.m_shadowOffset = tmpl.m_shadowOffset;
    rec.m_outlineSize = tmpl.m_outlineSize;
    rec.m_colour = tmpl.m_colour;
    rec.m_pivot = tmpl.m_pivot;
    rec.m_height = tmpl.m_height;
    rec.m_scale = tmpl.m_scale;
    rec.m_font = tmpl.m_font;
    rec.m_text = tmpl.m_text;
    rec.m_style = tmpl.m_style;
}

// AddRow must make these two calls through helpers: called directly, the functions take their parameters in other
// registers.
static __forceinline void BoardFormatTime(UTF16 *out, float seconds)
{
    FormatTime(out, seconds);
}

static __forceinline void BoardSignedDigits(UTF16 *out, unsigned number)
{
    IntToWStr(out, number, 1, 0);
}

// The gap between the headings and the first row [0], column widths [1..4] and column gaps [5..8].
extern float g_boardCellSizes[9];  // 0x003EAFF4
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3750 (callback; only its address is stored)
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                                          // 0x1C4750 (callback; only its address is stored)
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell);                                         // 0x1C4850 (callback; only its address is stored)

// The same copy for LayoutRaceBoard; the two differ in order, and must.
static __forceinline void CopyCellRecordNA(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    CONV_ALIGN16_OBJ();
    rec.m_outlineColour = tmpl.m_outlineColour;                   // must be the operator=, not a copy of .v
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
#include "core/startvalue.h"
extern float g_boardCellSizes[9];
extern UTF16 g_feBoardTexts[9][5][35];

// FUNCTION: 0x00088890
// Opens the results board with the button prompts `mask` (HINT_): clears the eight board rows, shows the
// title text and starts the fade (Open 0x89FE0, then LayoutRaceBoard lays the screen out).
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen)
{
    BoardAlign16();
    reinterpret_cast<CB3OnlineCrashResultsPage *>(screen)->Open(mask);
    for (int i = 0; i < 8; i++) {
        SOnlineBoardRow &r = g_onlineBoard[i];
        r.m_used = 0;
        r.m_showTakedowns = 0;
        r.m_eliminated = 0;
        r.m_showTime = 0;
        r.m_finishReason = 0;
        r.m_time = 0.0f;
        r.m_bestLap = 0.0f;
        r.m_takedowns = 0;
        r.m_numTotaled = 0;
        r.m_crashScore = 0;
        r.m_multiplier = 0;
        r.m_bonus = 0;
        r.m_crashPickups = 0;
        r.m_scoreStolen = 0;
        r.m_score = 0;
        r.m_eventScore = 0;
        r.m_player = 0;
    }
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_BOARD_RESULTS]);
    g_widgetMgr.m_promptBar.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    // Two separate reads, in this order.
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = CB3BackgroundComponent::STYLE_LOADING;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.LayPattern();
    }
    LayoutRaceBoard(screen);
    return true;
}

// FUNCTION: 0x00088cc0
// The step of each frame, for CB3RoadRageResultsPage too: only the input; the rows come in through AddRow.
void CB3RaceResultsPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN)
        UpdateOnlineScreen(reinterpret_cast<CB3OnlineCrashResultsPage *>(this), &g_pads[g_padOfPlayer1]);
}

// FUNCTION: 0x00088cf0 ?AddRow@CB3RaceResultsPage@@UAEXPBUSOnlineBoardRow@@@Z
// Adds the row of a player whose result has come in (StoreRow), sorts the eight rows again and
// lays the four columns of the board out: name ("Pending" until the player's result is in), best lap, total time
// ("Timed Out" without one) and takedowns.
void CB3RaceResultsPage::AddRow(const SOnlineBoardRow *newRow)
{
    ((CB3OnlineCrashResultsPage *)this)->StoreRow(newRow);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), (int (__cdecl *)(const void *, const void *))CompareSortRecords);
    bool tableHidden;                   // a question stands in its place
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        LayoutRaceBoard(this);
        tableHidden = false;
    } else {
        tableHidden = true;
    }
    // Each cell: the template takes the cell's colour and text (the first time column also the centred pivot), then
    // a copy of it becomes the row's record.
    // The names.
    int j;
    int row;
    row = 0;
    for (j = 1; j < g_feBoardGrid.numRows; j++, row++) {
        const SOnlineBoardRow &r = g_onlineBoard[row];
        UTF16 *text = g_feBoardTexts[row][0];
        if (r.m_used) {
            char buf[0x23];
            _snprintf(buf, 0x23, "%s", (const char *)r.m_player);
            Utf8ToUnicode(buf, text, 0x23);
            // ONLY-MATCHING: both arms set the same colour.
            if (r.m_player)
                g_feBoardRecordTemplate.m_colour = g_frontEndShared.m_selected;
            else
                g_feBoardRecordTemplate.m_colour = g_frontEndShared.m_selected;
        } else {
            CopyCellText(text, g_textBank->strings[TEXT_PENDING]);
            g_feBoardRecordTemplate.m_colour = g_frontEndShared.m_selected;
        }
        g_feBoardRecordTemplate.m_text = text;
        CopyBoardCell(g_feBoardRecords[j][COL_NAME], g_feBoardRecordTemplate);
        g_feBoardRecords[j][COL_NAME].m_pivot = CVec2(0.0f, 0.5f);
        g_feBoardCells[j][COL_NAME].draw = (PTableCellCb)DrawFeCellFitA;
        g_feBoardCells[j][COL_NAME].record = &g_feBoardRecords[j][COL_NAME];
    }
    // The best laps.
    row = 0;
    for (j = 1; j < g_feBoardGrid.numRows; j++, row++) {
        const SOnlineBoardRow &r = g_onlineBoard[row];
        if (r.m_used) {
            UTF16 *text = g_feBoardTexts[row][1];
            if (FLT_MAX == r.m_bestLap)
                CopyCellText(text, g_textBank->strings[TEXT_TIMED_OUT]);     // "Timed Out"
            else
                BoardFormatTime(text, r.m_bestLap);
            g_feBoardRecordTemplate.m_colour = g_frontEndShared.m_caption;
            g_feBoardRecordTemplate.m_pivot = CVec2(0.5f, 0.5f);
            g_feBoardRecordTemplate.m_text = text;
            CFeTextRecord &rec = g_feBoardRecords[j][COL_BEST_LAP];
            CopyBoardCell(rec, g_feBoardRecordTemplate);
            g_feBoardCells[j][COL_BEST_LAP].draw = (PTableCellCb)DrawFeCellFitA;
            g_feBoardCells[j][COL_BEST_LAP].record = &rec;
        }
    }
    // The total times.
    row = 0;
    for (j = 1; j < g_feBoardGrid.numRows; j++, row++) {
        const SOnlineBoardRow &r = g_onlineBoard[row];
        if (r.m_used) {
            UTF16 *text = g_feBoardTexts[row][2];
            if (FLT_MAX == r.m_time)
                CopyCellText(text, g_textBank->strings[TEXT_TIMED_OUT]);
            else
                BoardFormatTime(text, r.m_time);
            g_feBoardRecordTemplate.m_text = text;
            g_feBoardRecordTemplate.m_colour = g_frontEndShared.m_caption;
            CFeTextRecord &rec = g_feBoardRecords[j][COL_TOTAL_TIME];
            CopyBoardCell(rec, g_feBoardRecordTemplate);
            g_feBoardCells[j][COL_TOTAL_TIME].draw = (PTableCellCb)DrawFeCellFitA;
            g_feBoardCells[j][COL_TOTAL_TIME].record = &rec;
        }
    }
    // The takedowns.
    row = 0;
    for (j = 1; j < g_feBoardGrid.numRows; j++, row++) {
        const SOnlineBoardRow &r = g_onlineBoard[row];
        if (r.m_used) {
            int value = r.m_takedowns;
            UTF16 *text = g_feBoardTexts[row][3];
            UTF16 *dst = text;
            if (r.m_takedowns < 0) {          // must read the member again, not `value`
                value = -value;         // must stand before the store
                *text = g_minusSign;
                dst = text + 1;
            }
            BoardSignedDigits(dst, value);
            g_feBoardRecordTemplate.m_colour = g_frontEndShared.m_caption;
            g_feBoardRecordTemplate.m_text = text;
            CFeTextRecord &rec = g_feBoardRecords[j][COL_TAKEDOWNS];
            CopyBoardCell(rec, g_feBoardRecordTemplate);
            g_feBoardCells[j][COL_TAKEDOWNS].draw = (PTableCellCb)DrawFeCellFitA;
            g_feBoardCells[j][COL_TAKEDOWNS].record = &rec;
        }
    }
    if (!tableHidden)
        g_widgetMgr.m_table.FitToText();
}

// FUNCTION: 0x000892f0
// qsort order of g_onlineBoard, of which SSortRecord (frontend/posteventpage.h) names only two members: rows in use (m_used)
// first, then by the total time (m_time), the fastest first.
int __cdecl CompareSortRecords(const SSortRecord *a, const SSortRecord *b)
{
    if (!b->m_valid)
        return -1;
    if (!a->m_valid)
        return 1;
    if (b->m_key > a->m_key)
        return -1;
    if (a->m_key > b->m_key)
        return 1;
    return 0;
}

// FUNCTION: 0x00089330 ?LayoutRaceBoard@@YGXPAVCB3RaceResultsPage@@@Z
// Lays the board out: the cell sizes, the headings of the three number columns, the
// rank labels in column 0 of the rows below and the panel (PrepareRowBackgrounds + FitToText).
void __stdcall LayoutRaceBoard(CB3RaceResultsPage *screen)
{
    InitBoardLayout();
    // The gaps above the rows and the widths of the columns.
    g_feBoardTracks[0].gap = 0.0f;
    g_feBoardTracks[1].gap = g_boardCellSizes[0];
    g_feBoardTracks[2].gap = 13.0f;
    g_feBoardTracks[3].gap = 13.0f;
    g_feBoardTracks[4].gap = 13.0f;
    g_feBoardTracks[5].gap = 13.0f;
    g_feBoardTracks[6].gap = 13.0f;
    BOARD_COLUMN(COL_RANK).gap = 0.0f;
    BOARD_COLUMN(COL_RANK).size = 40.0f;
    BOARD_COLUMN(COL_NAME).size = g_boardCellSizes[1];
    BOARD_COLUMN(COL_NAME).gap = g_boardCellSizes[5];
    BOARD_COLUMN(COL_BEST_LAP).size = g_boardCellSizes[2];
    BOARD_COLUMN(COL_BEST_LAP).gap = g_boardCellSizes[6];
    BOARD_COLUMN(COL_TOTAL_TIME).size = g_boardCellSizes[3];
    BOARD_COLUMN(COL_TOTAL_TIME).gap = g_boardCellSizes[7];
    BOARD_COLUMN(COL_TAKEDOWNS).size = g_boardCellSizes[4];
    BOARD_COLUMN(COL_TAKEDOWNS).gap = g_boardCellSizes[8];
    g_feBoardGrid.numRows = g_raceState.numRacers + 1;

    // The headings; the names have none.
    {
        CFeTextRecord &rec = g_feBoardRecords[0][COL_NAME];
        CopyCellRecordNA(rec, g_feBoardRecordTemplate);
        CVec2 centre(0.0f, 0.0f);
        rec.m_pivot = centre;
        rec.m_text = 0;
    }
    {
        CFeTextRecord &rec = g_feBoardRecords[0][COL_BEST_LAP];
        CopyCellRecordNA(rec, g_feBoardRecordTemplate);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = g_textBank->strings[TEXT_BOARD_BEST_LAP];
        rec.m_pivot = centre;
        if (rec.m_text) {
            g_feBoardCells[0][COL_BEST_LAP].draw = (PTableCellCb)DrawFeCellFitB;
            g_feBoardCells[0][COL_BEST_LAP].record = &rec;
            g_feBoardCells[0][COL_BEST_LAP].measure = (PTableCellCb)FeGetCellTextSize;
        }
    }
    {
        CFeTextRecord &rec = g_feBoardRecords[0][COL_TOTAL_TIME];
        CopyCellRecordNA(rec, g_feBoardRecordTemplate);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = g_textBank->strings[TEXT_BOARD_TOTAL_TIME];
        rec.m_pivot = centre;
        if (rec.m_text) {
            g_feBoardCells[0][COL_TOTAL_TIME].draw = (PTableCellCb)DrawFeCellFitB;
            g_feBoardCells[0][COL_TOTAL_TIME].record = &rec;
            g_feBoardCells[0][COL_TOTAL_TIME].measure = (PTableCellCb)FeGetCellTextSize;
        }
    }
    {
        CFeTextRecord &rec = g_feBoardRecords[0][COL_TAKEDOWNS];
        CopyCellRecordNA(rec, g_feBoardRecordTemplate);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = g_textBank->strings[TEXT_BOARD_TAKEDOWNS];
        rec.m_pivot = centre;
        if (rec.m_text) {
            g_feBoardCells[0][COL_TAKEDOWNS].draw = (PTableCellCb)DrawFeCellFitB;
            g_feBoardCells[0][COL_TAKEDOWNS].record = &rec;
            g_feBoardCells[0][COL_TAKEDOWNS].measure = (PTableCellCb)FeGetCellTextSize;
        }
    }
    // The ranks, 1st to 6th. The rows must be indexed with full member paths, no row pointer.
    for (int i = 1; i < g_feBoardGrid.numRows; i++) {
        CopyCellRecordNA(g_feBoardRecords[i][COL_RANK], g_feBoardRecordTemplate);
        g_feBoardRecords[i][COL_RANK].m_text = g_textBank->strings[kBoardRankIds[i - 1]];
        g_feBoardRecords[i][COL_RANK].m_pivot = CVec2(0.0f, 0.0f);
        g_feBoardRecords[i][COL_RANK].m_height = 35.0f;
        g_feBoardRecords[i][COL_RANK].m_colour = g_frontEndShared.m_caption;
        g_feBoardCells[i][COL_RANK].draw = (PTableCellCb)DrawFeCellFitA;
        g_feBoardCells[i][COL_RANK].record = &g_feBoardRecords[i][COL_RANK];
        g_feBoardCells[i][COL_RANK].measure = (PTableCellCb)FeGetCellTextSizeA;
    }

    // The place of the table on the screen.
    {
        float left = krBoardAnchorX, top = krBoardTop, width = krPanelSpan, height = krTableHeight;
        screen->m_anchor = CVec2(left, top);
        screen->m_pivot = CVec2(0.0f, 0.0f);
        screen->m_size = CVec2(width, height);
        CVec2 size(width, height);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(left, top);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &pivot, false, &g_feBoardGrid, (CFeSpriteDef **)g_feBoardBars);
    }
    g_widgetMgr.m_table.FitToText();
}
