// The score board of an online event (class CB3CrashResultsPage): one row per player, name and score, best score first.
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
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "game/raceobj.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "gamemodes/modetext.h"
#include "app/racetask.h"
#include <stdlib.h>
#include <stdio.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krCellGap           = 7.0f;
const float krNameColumnWidth   = 200.0f;
const float krPlaceColumnWidth  = 50.0f;
const float krScoreColumnWidth  = 200.0f;
const float krColumnGap         = 5.0f;
const float krFirstColumnIndent = 40.0f;
const float krTableEndMargin    = 20.0f;
const float krShortColumnWidth  = 140.0f;

// The game has an object here that leaves nothing in the image; a zero vector fits. Its name is a guess.
const CVec2 kResultsPivot(0.0f, 0.0f);
const float krTableTotalWidth = krFirstColumnIndent + krNameColumnWidth + krColumnGap + krPlaceColumnWidth + krColumnGap + krScoreColumnWidth + krTableEndMargin; // 0x0056AA74 520
const float krTableHeight = (krListBottom - krListTop) - 20.0f;         // 0x0056AA6C 305
const float krPanelX = (krMenuTotalWidth - krTableTotalWidth) * 0.5f;   // 0x0056AA20 60
const float krBoardAnchorY = krListTop + 10.0f;                         // 0x0056AA44 95

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants197(float r) { return r * krShortColumnWidth + r * krPopupWidth; }

// One entry of the results table at 0x4686C0 (8 of 0x38 bytes).
struct CResultEntry
{
    bool        valid;                  // +0x00
    char        pad01[0x30 - 0x01];
    int         score;                  // +0x30
    const char *name;                   // +0x34
};
extern CFeTextRecord g_fe_56C850[9][5]; // 0x0056C850
extern CFeTextRecord g_fe_56D850;       // 0x0056D850 the text record template
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x1C4750
// g_fe_467760 0x00467760 (SFeStep[9][5], the board's cell callbacks): frontend/online/boardinput.h
// The board's cell texts, 9 rows x 5 cells x 35 characters; row 0 is the header row (0x467AB4 is its score cell).
extern UTF16 g_fe_467A28[9][5][35];     // 0x00467A28

// The results board's per-row cell tables: five cells of {draw, text size, record} per row in g_fe_467760
// (boardinput.h), their text buffers (35 characters) in g_fe_467A28 and the records at 0x56C850.
// Row 0 is the header row in all three, so board row r uses row r + 1.
extern CFeTextRecord g_fe_56C850[9][5]; // 0x0056C850
extern CFeTextRecord g_fe_56D850;       // 0x0056D850 the text record template
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x1C4750
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3A80
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                 // 0x1C4850
void __stdcall LayoutResultCells(CB3CrashResultsPage *screen);    // 0x759F0 (screen on the stack, ret 4)

// The copy of a CFeTextRecord, inlined. The pairs at +0x10/+0x18/+0x30 must be copied as CVec2, +0x40 as a float.
static __forceinline void CopyTextRecord(CFeTextRecord *d, const CFeTextRecord *o)
{
    d->m_00 = o->m_00;
    *(CVec2 *)&d->m_10 = *(const CVec2 *)&o->m_10;
    *(CVec2 *)&d->m_18 = *(const CVec2 *)&o->m_18;
    d->m_colour = o->m_colour;
    *(CVec2 *)&d->m_pivotX = *(const CVec2 *)&o->m_pivotX;
    d->m_scaleX = o->m_scaleX;
    d->m_scaleY = o->m_scaleY;
    *(float *)&d->m_height = *(const float *)&o->m_height;
    d->m_font = o->m_font;
    d->m_text = o->m_text;
    d->m_style = o->m_style;
}

// AddRow must call IntToWStr through this helper: called directly, IntToWStr takes its parameters in other registers.
static __forceinline void BoardScoreDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, g_thousandSep);
}
int CompareResultEntries(const void *pa, const void *pb);
void __stdcall LayoutResultCells(CB3CrashResultsPage *screen);

// FUNCTION: 0x000755e0 ?AddRow@CB3CrashResultsPage@@UAEXH@Z
// Takes in a change of the board (ApplyDecrease), re-sorts it and rebuilds the first and third cell of every
// row (name or "Pending", and the score or the "no score" text) with the board's text styles.
// All three tables must be indexed with the same `[n]`.
void CB3CrashResultsPage::AddRow(int arg)
{
    ((CB3OnlineCrashResultsPage *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, 0x38, CompareResultEntries);
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        LayoutResultCells(this);
    }
    const CResultEntry *entries = (const CResultEntry *)g_onlineBoard;
    for (int n = 1; n < RawAt<int>(g_fe_56D810, 8); n++) {
        char name[36];
        if (entries[n - 1].valid) {
            _snprintf(name, 0x23, "%s", entries[n - 1].name);
            Utf8ToUnicode(name, g_fe_467A28[n][0], 0x23);
        } else {
            _snprintf(name, 0x23, "%s", "Pending");
            Utf8ToUnicode(name, g_fe_467A28[n][0], 0x23);
        }
        g_fe_56D850.m_text = (const char *)g_fe_467A28[n][0];
        CopyTextRecord(&g_fe_56C850[n][0], &g_fe_56D850);
        g_fe_56C850[n][0].m_colour = g_feFade.m_selected;
        CVec2 size(0.0f, 0.5f);
        *(CVec2 *)&g_fe_56C850[n][0].m_pivotX = size;
        g_fe_467760[n][0].a = (int)DrawFeCellFitB;
        g_fe_467760[n][0].b = (int)FeDrawCellText;
        g_fe_467760[n][0].c = (int)&g_fe_56C850[n][0];
    }
    int count = RawAt<int>(g_fe_56D810, 8);
    for (int n = 1; n < count; n++) {
        if (entries[n - 1].valid) {
            if (entries[n - 1].score >= 0) {
                BoardScoreDigits(g_fe_467A28[n][2], entries[n - 1].score);
            } else {
                UTF16 *dst = g_fe_467A28[n][2];
                const UTF16 *src = g_textBank->strings[0x2ec];
                UTF16 *last = dst + 0x22;
                UTF16 *d = dst;
                *d = *src;
                while (d < last) {
                    if (*src == 0)
                        goto copied;
                    *++d = *++src;
                }
                *last = 0;
            copied:;
            }
            g_fe_56D850.m_text = (const char *)g_fe_467A28[n][2];
            CopyTextRecord(&g_fe_56C850[n][2], &g_fe_56D850);
            g_fe_56C850[n][2].m_colour = g_feFade.m_caption;
            CVec2 size(1.0f, 0.5f);
            *(CVec2 *)&g_fe_56C850[n][2].m_pivotX = size;
            g_fe_467760[n][2].a = (int)DrawFeCellFitA;
            g_fe_467760[n][2].b = (int)FeDrawCellTextA;
            g_fe_467760[n][2].c = (int)&g_fe_56C850[n][2];
        } else {
            g_fe_467760[n][2].a = 0;
            g_fe_467760[n][2].b = 0;
            g_fe_467760[n][2].c = 0;
        }
    }
    g_widgetMgr.m_table.FitToText();
}

// FUNCTION: 0x00075950 ??4CFeTextRecord@@
// The three callers (0x759F0 here, 0x96FE0, 0xCF5F9) all call it.
// ONLY-MATCHING: extern inline together with noinline (the game's callers treat it as an inline that was not expanded).
extern inline __declspec(noinline) CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_00 = o.m_00;
    m_10 = o.m_10;
    m_14 = o.m_14;
    m_18 = o.m_18;
    m_1c = o.m_1c;
    m_colour = o.m_colour;
    m_pivotX = o.m_pivotX;
    m_pivotY = o.m_pivotY;
    m_scaleX = o.m_scaleX;
    m_scaleY = o.m_scaleY;
    m_height = o.m_height;
    m_font = o.m_font;
    m_text = o.m_text;
    m_style = o.m_style;
    return *this;
}

// FUNCTION: 0x000759b0
// qsort order: valid entries first, then by descending score.
int CompareResultEntries(const void *pa, const void *pb)
{
    const CResultEntry *a = (const CResultEntry *)pa;
    const CResultEntry *b = (const CResultEntry *)pb;
    if (!b->valid)
        return -1;
    if (!a->valid)
        return 1;
    if (a->score < b->score)
        return 1;
    if (a->score > b->score)
        return -1;
    return 0;
}

// The results board's layout (0x759F0): the cell columns of the first row, the text style of the
// score cell and the board's text box. The session's mode object (g_session+0x1B8) is reached through
// its vtable (slots 6, 38, 40 and 62 are not named yet).
struct SCellCb { void *draw; void *size; CFeTextRecord *rec; };
struct SResultStyle                     // 0x56D660 (read) / 0x56D730 (written): the ABF04 SFeStyle
{
    CVec4 colour;                       // +0x00
    CVec2 pivot;                         // +0x10 pivot (set to (1, 0.5) for the name cell)
    CVec2 scale;                         // +0x18
    float height;                         // +0x20
    int font;                           // +0x24 (copied as a dword)
    const UTF16 *text;                  // +0x28
    int style, m_30;                     // +0x2C, +0x30 (a CVec2 is 8-aligned and would start at +0x30)
};
extern struct SBoardStyle g_fe_56D6B0[];  // 0x0056D6B0
#define g_fe_56D730 IN_OBJECT(g_fe_56D6B0, 0x80, SResultStyle *)  // 0x0056D730
#define g_resultStyle (*(const SResultStyle *)&g_fe_56D660)     // 0x0056D660, the template (frontend/online/boardinput.h)
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf, const SPromptOwner *owner,
                    const SPromptText *text);   // 0x8A340
typedef bool (__fastcall *PFN_SessionBool)(void *);        // this=ECX
typedef int (__fastcall *PFN_SessionInt)(void *);
static __forceinline bool SessionBool(void *obj, int offset)
{
    return (*(PFN_SessionBool *)(*(char **)obj + offset))(obj);
}
static __forceinline int SessionInt(void *obj, int offset)
{
    return (*(PFN_SessionInt *)(*(char **)obj + offset))(obj);
}

// LayoutResultCells must call FormatInt 0x589E0 and FormatWithText 0x2C080 through these helpers: called directly,
// functions further down take their parameters in other registers.
static __forceinline void ResultScoreText(const int &score, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(&score, dst, fmt);
}

static __forceinline void ResultNameText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// FUNCTION: 0x000759f0
// Lays the board out: the number of rows, the column widths and gaps, the panel, and the header's last cell. That cell
// shows the score to beat, or the leader's name once the first row has reached it.
// The arm order (the name arm last, behind `if (0)`) and the store order of the columns must stay.
void __stdcall LayoutResultCells(CB3CrashResultsPage *screen)
{
    InitBoardLayout();
    void *mode = *(void **)((char *)g_session + 0x1B8);
    if (SessionBool(mode, 0x98) && !SessionBool(mode, 0xA0) && !g_onlineStage) {
        *(int *)&g_fe_56D810[8] = *((unsigned char *)&g_game + 0x2E183) + 1;
    } else {
        int n = 0;
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (g_netSession.m_players[i])
                n++;
        *(int *)&g_fe_56D810[8] = g_numLocalRacers + n + 1;
    }
    g_fe_467980[0].a = 0.0f;
    g_fe_467980[1].a = krCellGap; g_fe_467980[2].a = krCellGap; g_fe_467980[3].a = krCellGap; g_fe_467980[4].a = krCellGap;
    g_fe_467980[5].a = krCellGap; g_fe_467980[6].a = krCellGap; g_fe_467980[7].a = krCellGap; g_fe_467980[8].a = krCellGap;
    g_fe_467980[9].b = krNameColumnWidth;
    g_fe_467980[9].a = krFirstColumnIndent;
    g_fe_467980[10].b = krPlaceColumnWidth;
    g_fe_467980[10].a = krColumnGap;
    g_fe_467980[11].b = krScoreColumnWidth;
    g_fe_467980[11].a = krColumnGap;
    *(float *)&g_fe_56D850.m_height = 22.0f;        // 0x56D890, the text height
    // The score is asked for a second time only when it is below the limit.
    void *session = g_session;
    {
        int score;
        int got = SessionInt(mode, 0xF8);
        // ONLY-MATCHING: the function table is read before the score is stored, and the score is read back (volatile) in
        // two equal arms; the condition means nothing.
        char *table = *(char **)session;
        score = got;
        int limit = (*(PFN_SessionInt *)(table + 0x18))(session);
        int first;
        if ((int)mode > 0)
            first = *(MATCH_VOLATILE int *)&score;
        else
            first = *(MATCH_VOLATILE int *)&score;
        if (first < limit)
            score = SessionInt(mode, 0xF8);
        else if (g_onlineBoard[0].m_used)
            goto withName;
        ResultScoreText(score, g_fe_467A28[0][2], g_textBank->strings[0x255]);
    }
    {
        g_fe_56D850.m_text = (const char *)g_fe_467A28[0][2];
        g_fe_56C850[0][2] = g_fe_56D850;
        g_fe_56C850[0][2].m_colour = g_feFade.m_selected;
        *(CVec2 *)&g_fe_56C850[0][2].m_pivotX = CVec2(1.0f, 0.5f);
        g_fe_467760[0][2].a = (int)DrawFeCellFitB;
        g_fe_467760[0][2].b = (int)FeDrawCellText;
        g_fe_467760[0][2].c = (int)&g_fe_56C850[0][2];
    }
    if (0) {
    withName:
        CUtf8Text name;
        name.text = (const char *)g_onlineBoard[0].m_player;
        ResultNameText(name, g_fe_467A28[0][2], g_textBank->strings[0x2F0]);
        g_fe_56D730.colour = g_resultStyle.colour;
        g_fe_56D730.scale = g_resultStyle.scale;
        g_fe_56D730.height = g_resultStyle.height;
        g_fe_56D730.font = g_resultStyle.font;
        g_fe_56D730.style = g_resultStyle.style;
        g_fe_56D730.m_30 = g_resultStyle.m_30;
        g_fe_56D730.text = g_fe_467A28[0][2];
        g_fe_56D730.pivot = CVec2(1.0f, 0.5f);
        g_fe_467760[0][2].a = (int)DrawPromptText;
        g_fe_467760[0][2].c = (int)&g_fe_56D730;
        g_fe_467760[0][2].b = (int)FeTextBoxSize;
    }
    *(CVec2 *)((char *)screen + 0x08) = CVec2(krPanelX, krBoardAnchorY);
    *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
    *(CVec2 *)((char *)screen + 0x18) = CVec2(krTableTotalWidth, krTableHeight);
    {
        CVec2 size(krTableTotalWidth, krTableHeight);
        CVec2 zero(0.0f, 0.0f);
        CVec2 box(krPanelX, krBoardAnchorY);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&box, &size, 0, &zero, false, g_fe_56D810, g_fe_467738);
    }
    g_widgetMgr.m_table.FitToText();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
