// The results board of an online event with lap times (class CB3RaceResultsPage): a row per player with rank, name, two times
// and score.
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
#include "core/rdataconst.h"            // g_k3A7950 g_k3A1234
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
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "frontend/loadscreen.h"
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
const float krHeadingGap       = 13.0f;
const float krFirstColumnWidth = 40.0f;
extern const int kBoardHeadingTexts[4] = { 0x246, 0x247, 0x248, 0x249 };   // 0x00392114
extern const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };   // 0x00392124
extern const char g_cpuNames[5][10] = { { "CPU 1" }, { "CPU 2" }, { "CPU 3" }, { "CPU 4" }, { "CPU 5" } };   // 0x0039213C read by afterrace.cpp

// The game has an object here that leaves nothing in the image; a zero vector fits. Its name is a guess.
const CVec2 kBoardPivot(0.0f, 0.0f);
extern const float krBoardAnchorX = krMenuRightMargin;                  // 0x0056C5C4 30
extern const float krBoardTop = krListTop + 10.0f;                      // 0x0056C59C 95
extern const float krPanelSpan = krMenuPageRightEdge - krMenuRightMargin; // 0x0056C570 580
extern const float krTableHeight = (krListBottom - krListTop) - 20.0f;  // 0x0056C5BC 305

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Some of them stand in the code as plain numbers and must stay so.
inline float UnplacedConstants237(float r) { return r * krWorstLapTime + r * krRankTextHeight + r * krHeadingGap + r * krFirstColumnWidth + r * krPopupWidth; }

// 0x8A730 (this=EAX, player=EDI): the online screens' shared per-frame update (C_vt_003AC084.cpp).
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, COnlinePlayerInput *player);
#include "frontend/drivermenu.h"        // FormatTextArgs
#include "frontend/feheap.h"            // g_feHeapLayers
#include "game/racers.h"                // g_raceState

// 0x89330 lays the board out.
void __stdcall LayoutRaceBoard(CB3RaceResultsPage *screen);

// One row of g_onlineBoard as the reset below writes it (SOnlineBoardRow keeps the rest as padding).
struct SBoardRowReset
{
    char  m_used, m_b1, m_b2, m_b3;     // +0x00
    int   m_04;
    float m_08, m_0C;
    int   m_10, m_14;
    int   m_18, m_1C, m_20, m_24;
    char  m_28, m_29, m_2A, m_2B;
    int   m_score, m_30, m_name;
};

// ONLY-MATCHING: gives 0x88890 a 16-byte aligned stack frame. The unused vector must stand in this helper, not in the
// function itself.
static __forceinline void BoardAlign16()
{
    CVec4 conv16;
    (void)conv16;
}

// The board's cell tables (same layouts as src/frontend/online/crashboard.cpp).
// SFeStep / g_fe_467760 0x00467760: frontend/online/boardinput.h
extern CFeTextRecord g_fe_56C850[9][5];                         // 0x0056C850
extern CFeTextRecord g_fe_56D850;                               // 0x0056D850 (template)
extern UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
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
    rec.m_00 = tmpl.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&tmpl.m_18;
    rec.m_colour = tmpl.m_colour;
    *(CVec2 *)&rec.m_pivotX = *(const CVec2 *)&tmpl.m_pivotX;
    *(float *)&rec.m_height = *(const float *)&tmpl.m_height;
    *(CVec2 *)&rec.m_scaleX = *(const CVec2 *)&tmpl.m_scaleX;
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

static __forceinline void BoardSignedDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}

// The board's row gap [0], column widths [1..4] and column gaps [5..8].
extern float g_boardCellSizes[9];  // 0x003EAFF4
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3750 (callback; only its address is stored)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                          // 0x1C4750 (callback; only its address is stored)
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                                         // 0x1C4850 (callback; only its address is stored)

// The same copy for LayoutRaceBoard; the two differ in order and in the types they copy by, and must.
static __forceinline void CopyCellRecordNA(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    CONV_ALIGN16_OBJ();
    rec.m_00 = tmpl.m_00;                   // must be the operator=, not a copy of .v
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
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
#include "core/startvalue.h"
extern float g_boardCellSizes[9];
extern UTF16 g_fe_467A28[9][5][35];

// FUNCTION: 0x00088890
// Opens a leaderboard screen with the widget mask `mask`: clears the eight board rows, shows the
// title text and starts the fade (Open 0x89FE0, then LayoutRaceBoard lays the screen out).
bool __stdcall PrepareResultsPage(int mask, CB3RaceResultsPage *screen)
{
    BoardAlign16();
    reinterpret_cast<CB3OnlineCrashResultsPage *>(screen)->Open(mask);
    SBoardRowReset *rows = reinterpret_cast<SBoardRowReset *>(g_onlineBoard);
    for (int i = 0; i < 8; i++) {
        SBoardRowReset &r = rows[i];
        r.m_used = 0;
        r.m_b1 = 0;
        r.m_b2 = 0;
        r.m_b3 = 0;
        r.m_04 = 0;
        r.m_08 = 0.0f;
        r.m_0C = 0.0f;
        r.m_10 = 0;
        r.m_1C = 0;
        r.m_18 = 0;
        r.m_20 = 0;
        r.m_24 = 0;
        r.m_28 = 0;
        r.m_29 = 0;
        r.m_score = 0;
        r.m_30 = 0;
        r.m_name = 0;
    }
    g_widgetMgr.m_heading.SetText(14, g_textBank->strings[0x904 / 4]);
    g_widgetMgr.m_promptBar.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    // Two separate reads, in this order.
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.Update();
    }
    LayoutRaceBoard(screen);
    return true;
}

// FUNCTION: 0x00088cc0
// Slot 0 of the online list screens (shared by CB3RaceResultsPage and CB3RoadRageResultsPage).
void CB3RaceResultsPage::Update()
{
    if (g_feFade.m_phase == 5)
        UpdateOnlineScreen(reinterpret_cast<CB3OnlineCrashResultsPage *>(this), &g_onlinePlayers[g_onlineActivePlayer]);
}

// FUNCTION: 0x00088cf0 ?AddRow@CB3RaceResultsPage@@UAEXH@Z
// Takes in a change of the board (ApplyDecrease), re-sorts the eight records and
// lays the four columns of the board out: names, two times (or --) and the scores.
void CB3RaceResultsPage::AddRow(int arg)
{
    ((CB3OnlineCrashResultsPage *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), (int (__cdecl *)(const void *, const void *))CompareSortRecords);
    bool skip;
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        LayoutRaceBoard(this);
        skip = false;
    } else {
        skip = true;
    }
    // Each cell: the template takes the cell's colour and text (the first time column also the centred pivot), then
    // a copy of it becomes the row's record.
    int j;
    int row;
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        UTF16 *text = g_fe_467A28[row][0];
        if (r.m_used) {
            char buf[0x23];
            _snprintf(buf, 0x23, "%s", (const char *)r.m_name);
            Utf8ToUnicode(buf, text, 0x23);
            // ONLY-MATCHING: both arms set the same colour.
            if (r.m_name)
                g_fe_56D850.m_colour = g_feFade.m_selected;
            else
                g_fe_56D850.m_colour = g_feFade.m_selected;
        } else {
            CopyCellText(text, g_textBank->strings[0x256]);
            g_fe_56D850.m_colour = g_feFade.m_selected;
        }
        g_fe_56D850.m_text = (const char *)text;
        CopyBoardCell(g_fe_56C850[j][1], g_fe_56D850);
        *(CVec2 *)&g_fe_56C850[j][1].m_pivotX = CVec2(0.0f, 0.5f);
        g_fe_467760[j][1].a = (int)DrawFeCellFitA;
        g_fe_467760[j][1].c = (int)&g_fe_56C850[j][1];
    }
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        if (r.m_used) {
            UTF16 *text = g_fe_467A28[row][1];
            if (FLT_MAX == r.m_0C)
                CopyCellText(text, g_textBank->strings[0x257]);
            else
                BoardFormatTime(text, r.m_0C);
            g_fe_56D850.m_colour = g_feFade.m_caption;
            *(CVec2 *)&g_fe_56D850.m_pivotX = CVec2(0.5f, 0.5f);
            g_fe_56D850.m_text = (const char *)text;
            CFeTextRecord &rec = g_fe_56C850[j][2];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][2].a = (int)DrawFeCellFitA;
            g_fe_467760[j][2].c = (int)&rec;
        }
    }
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        if (r.m_used) {
            UTF16 *text = g_fe_467A28[row][2];
            if (FLT_MAX == r.m_08)
                CopyCellText(text, g_textBank->strings[0x257]);
            else
                BoardFormatTime(text, r.m_08);
            g_fe_56D850.m_text = (const char *)text;
            g_fe_56D850.m_colour = g_feFade.m_caption;
            CFeTextRecord &rec = g_fe_56C850[j][3];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][3].a = (int)DrawFeCellFitA;
            g_fe_467760[j][3].c = (int)&rec;
        }
    }
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        if (r.m_used) {
            int value = r.m_10;
            UTF16 *text = g_fe_467A28[row][3];
            UTF16 *dst = text;
            if (r.m_10 < 0) {           // must read the member again, not `value`
                value = -value;         // must stand before the store
                *text = g_minusSign;
                dst = text + 1;
            }
            BoardSignedDigits(dst, value);
            g_fe_56D850.m_colour = g_feFade.m_caption;
            g_fe_56D850.m_text = (const char *)text;
            CFeTextRecord &rec = g_fe_56C850[j][4];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][4].a = (int)DrawFeCellFitA;
            g_fe_467760[j][4].c = (int)&rec;
        }
    }
    if (!skip)
        g_widgetMgr.m_table.FitToText();
}

// FUNCTION: 0x000892f0
// qsort order: valid entries first, then by rising key.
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
    g_fe_467980[0].a = 0.0f;
    g_fe_467980[1].a = g_boardCellSizes[0];
    g_fe_467980[2].a = 13.0f;
    g_fe_467980[3].a = 13.0f;
    g_fe_467980[4].a = 13.0f;
    g_fe_467980[5].a = 13.0f;
    g_fe_467980[6].a = 13.0f;
    g_fe_467980[9].a = 0.0f;
    g_fe_467980[9].b = 40.0f;
    g_fe_467980[10].b = g_boardCellSizes[1];
    g_fe_467980[10].a = g_boardCellSizes[5];
    g_fe_467980[11].b = g_boardCellSizes[2];
    g_fe_467980[11].a = g_boardCellSizes[6];
    g_fe_467980[12].b = g_boardCellSizes[3];
    g_fe_467980[12].a = g_boardCellSizes[7];
    g_fe_467980[13].b = g_boardCellSizes[4];
    g_fe_467980[13].a = g_boardCellSizes[8];
    *(int *)(g_fe_56D810 + 8) = g_raceState.numRacers + 1;

    {
        CFeTextRecord &rec = g_fe_56C850[0][1];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.0f, 0.0f);
        *(int *)&rec.m_pivotX = *(const int *)&centre.x;
        *(int *)&rec.m_pivotY = *(const int *)&centre.y;
        rec.m_text = 0;
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][2];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x247];
        *(int *)&rec.m_pivotX = *(const int *)&centre.x;
        *(int *)&rec.m_pivotY = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][2].a = (int)DrawFeCellFitB;
            g_fe_467760[0][2].c = (int)&rec;
            g_fe_467760[0][2].b = (int)FeDrawCellText;
        }
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][3];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x248];
        *(int *)&rec.m_pivotX = *(const int *)&centre.x;
        *(int *)&rec.m_pivotY = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][3].a = (int)DrawFeCellFitB;
            g_fe_467760[0][3].c = (int)&rec;
            g_fe_467760[0][3].b = (int)FeDrawCellText;
        }
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][4];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x249];
        *(int *)&rec.m_pivotX = *(const int *)&centre.x;
        *(int *)&rec.m_pivotY = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][4].a = (int)DrawFeCellFitB;
            g_fe_467760[0][4].c = (int)&rec;
            g_fe_467760[0][4].b = (int)FeDrawCellText;
        }
    }
    // The rows must be indexed with full member paths, no row pointer.
    for (int i = 1; i < *(int *)(g_fe_56D810 + 8); i++) {
        CopyCellRecordNA(g_fe_56C850[i][0], g_fe_56D850);
        g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[kBoardRankIds[i - 1]];
        *(CVec2 *)&g_fe_56C850[i][0].m_pivotX = CVec2(0.0f, 0.0f);
        *(float *)&g_fe_56C850[i][0].m_height = 35.0f;
        g_fe_56C850[i][0].m_colour = g_feFade.m_caption;
        g_fe_467760[i][0].a = (int)DrawFeCellFitA;
        g_fe_467760[i][0].c = (int)&g_fe_56C850[i][0];
        g_fe_467760[i][0].b = (int)FeDrawCellTextA;
    }

    {
        float v1 = krBoardAnchorX, v2 = krBoardTop, v3 = krPanelSpan, v4 = krTableHeight;
        *(CVec2 *)((char *)screen + 0x08) = CVec2(v1, v2);
        *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
        *(CVec2 *)((char *)screen + 0x18) = CVec2(v3, v4);
        CVec2 size(v3, v4);
        CVec2 zero2(0.0f, 0.0f);
        CVec2 anchor(v1, v2);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &zero2, false, g_fe_56D810, g_fe_467738);
    }
    g_widgetMgr.m_table.FitToText();
}
