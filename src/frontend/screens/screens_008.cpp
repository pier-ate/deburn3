// Front-end screens, results list helpers (config/tu_split.csv tu 191, 0x755E0-0x75E9A,
// .CRT$XCU segment 184: headers H1 H2 H3 H5 H4 H6). 0x755E0 builds the results table (not yet
// decompiled); 0x75950 is the operator= of a 0x50-byte text record
// (frontend/fetextrecord.h; callers in three TUs), 0x759F0 the table's layout (not yet decompiled).
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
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

// The file's own constants, in the game's order (row 197 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krCellGap           = 7.0f;
const float krNameColumnWidth   = 200.0f;
const float krPlaceColumnWidth  = 50.0f;
const float krScoreColumnWidth  = 200.0f;
const float krColumnGap         = 5.0f;
const float krFirstColumnIndent = 40.0f;
const float krTableEndMargin    = 20.0f;
const float krShortColumnWidth  = 140.0f;

// One object of two compiler numbers stands here in the game (ownconsts.py: hidden objects); a zero vector leaves nothing in .data. Its name is a guess.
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
// g_fe_467760 0x00467760 (SFeStep[9][5], the board's cell callbacks): frontend/online/screens_C_vt_003ABF04.h
// (esc491: was `SCellCb g_fe_467760[]` here, a third mangling in the full link).
// The board's cell texts, 9 rows x 5 cells x 35 characters; row 0 is the header row. f40b: the score cell's
// text 0x467AB4 is g_fe_467A28[0][2] (it had its own extern name: two objects for one in the full link).
extern UTF16 g_fe_467A28[9][5][35];     // 0x00467A28

// The results board's per-row cell tables: five cells of {draw, text size, record} per row in g_fe_467760
// (screens_C_vt_003ABF04.h), their text buffers (35 characters) in g_fe_467A28 and the records at 0x56C850.
// Row 0 is the header row in all three, so board row r uses row r + 1. f40b: Slot2 0x755E0 used to index
// row-1 views at 0x46779C / 0x467B86 with `n - 1`; with the real 9-row tables indexed `[n]` the three
// loop walkers are created in the game's order (4 -> MATCH), and the two extra names for the grids are gone.
extern CFeTextRecord g_fe_56C850[9][5]; // 0x0056C850
extern CFeTextRecord g_fe_56D850;       // 0x0056D850 the text record template
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x1C4750
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3A80
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                 // 0x1C4850
void __stdcall LayoutResultCells(C_vt_003ABFC4 *screen);    // 0x759F0 (screen on the stack, ret 4)

// operator= of CFeTextRecord, inlined here (the game calls it out of line elsewhere).
// Slot2 copies +0x10/+0x18/+0x30 as CVec2 pairs (dword moves) and +0x40 as a float (movss), so the
// pairs are copied through CVec2 views here (esc251, decompdecomp's form).
static __forceinline void CopyTextRecord(CFeTextRecord *d, const CFeTextRecord *o)
{
    d->m_00 = o->m_00;
    *(CVec2 *)&d->m_10 = *(const CVec2 *)&o->m_10;
    *(CVec2 *)&d->m_18 = *(const CVec2 *)&o->m_18;
    d->m_20 = o->m_20;
    *(CVec2 *)&d->m_30 = *(const CVec2 *)&o->m_30;
    d->m_38 = o->m_38;
    d->m_3c = o->m_3c;
    *(float *)&d->m_40 = *(const float *)&o->m_40;
    d->m_44 = o->m_44;
    d->m_text = o->m_text;
    d->m_4c = o->m_4c;
}

// esc600: IntToWStr written in an inline candidate. The aligned Slot2 0x755E0 called it directly, which took its dst
// out of EAX for the whole program (sublink string_001 + this TU; the game keeps EAX). Same rule as worldtime's
// RaceMsgDigits (esc598); harness scores unchanged.
static __forceinline void BoardScoreDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, g_thousandSep);
}
int CompareResultEntries(const void *pa, const void *pb);
void __stdcall LayoutResultCells(C_vt_003ABFC4 *screen);

// FUNCTION: 0x000755e0 ?Slot2@C_vt_003ABFC4@@UAEXH@Z
// f40b 31 -> MATCH in two steps. (1) 31 -> 4, harness: the driver's opaque IntToWStr stand-in replaced by the real
// body as an `extern inline` COMDAT (as string_001.cpp defines it, esc514): the score is loaded into EAX and copied
// to ECX after the separator push, as in the whole-program link. The same body as a plain (non-inline) function
// scored 136. (2) 4 -> MATCH, source: the cell and text tables are the 9-row grids g_fe_467760 / g_fe_467A28
// indexed `[n]` like the records, not row-1 views indexed `[n - 1]`; that is what orders the three loop walkers'
// pre-header loads (cells, texts, records). esc251: CResultEntry view, the template's m_text set before the copy,
// CVec2 size stored as a pair; Slot2 pinned (vtable slot), _snprintf in a .nogl.cpp.
// Adds a row to the results board, re-sorts it and rebuilds the first and third cell of every
// row (name or "Pending", and the score or the "no score" text) with the board's text styles.
void C_vt_003ABFC4::Slot2(int arg)
{
    ((COnlineScreen3ABF84 *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, 0x38, CompareResultEntries);
    if (g_widgetMgr.m_w49D0.m_active) {
        g_widgetMgr.m_w49D0.Func_ED140();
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
        g_fe_56C850[n][0].m_20 = g_feFade.m_selected;
        CVec2 size(0.0f, 0.5f);
        *(CVec2 *)&g_fe_56C850[n][0].m_30 = size;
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
            g_fe_56C850[n][2].m_20 = g_feFade.m_caption;
            CVec2 size(1.0f, 0.5f);
            *(CVec2 *)&g_fe_56C850[n][2].m_30 = size;
            g_fe_467760[n][2].a = (int)DrawFeCellFitA;
            g_fe_467760[n][2].b = (int)FeDrawCellTextA;
            g_fe_467760[n][2].c = (int)&g_fe_56C850[n][2];
        } else {
            g_fe_467760[n][2].a = 0;
            g_fe_467760[n][2].b = 0;
            g_fe_467760[n][2].c = 0;
        }
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// FUNCTION: 0x00075950 ??4CFeTextRecord@@
// The three callers (0x759F0 here, 0x96FE0, 0xCF5F9) all call it. A COMDAT in the game (i6o: 0x96FE0 keeps no register
// over the call although this leaf leaves EAX alone), so it is inline there with every expansion refused.
extern inline __declspec(noinline) CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_00 = o.m_00;
    m_10 = o.m_10;
    m_14 = o.m_14;
    m_18 = o.m_18;
    m_1c = o.m_1c;
    m_20 = o.m_20;
    m_30 = o.m_30;
    m_34 = o.m_34;
    m_38 = o.m_38;
    m_3c = o.m_3c;
    m_40 = o.m_40;
    m_44 = o.m_44;
    m_text = o.m_text;
    m_4c = o.m_4c;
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
struct SFeCellRaw { float x, y, z; };
extern SFeCellRaw g_fe_467980[14];      // 0x00467980 (ABF04: 9 cells, then the extra row of 5)
struct SCellCb { void *draw; void *size; CFeTextRecord *rec; };
struct SResultStyle                     // 0x56D660 (read) / 0x56D730 (written): the ABF04 SFeStyle
{
    CVec4 colour;                       // +0x00
    CVec2 m_10;                         // +0x10 pivot (set to (1, 0.5) for the name cell)
    CVec2 m_18;                         // +0x18
    float m_20;                         // +0x20
    int m_24;                           // +0x24 (copied as a dword)
    const UTF16 *text;                  // +0x28
    int m_2c, m_30;                     // +0x2C, +0x30 (a CVec2 is 8-aligned and would start at +0x30)
};
extern struct SBoardStyle g_fe_56D6B0[];  // 0x0056D6B0
#define g_fe_56D730 IN_OBJECT(g_fe_56D6B0, 0x80, SResultStyle *)  // 0x0056D730
extern SResultStyle g_fe_56D660;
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

// esc682 (esc568 wrappers; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): LayoutResultCells
// called FormatInt 0x589E0 and FormatWithText 0x2C080 directly.
static __forceinline void ResultScoreText(const int &score, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(&score, dst, fmt);
}

static __forceinline void ResultNameText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// FUNCTION: 0x000759f0 (m13w 27 -> MATCH, 35 forms: the count stored in each arm, the session's table read before the score is stored, the score
// read back volatile in equal arms on `(int)mode > 0`; m15w: the link's 21 came from 0x56D890 as a global of its own; it is
// g_fe_56D850.m_40, an object whose address is taken). Older: m3c 27 unchanged, 35 forms: the first score taken in equal arms on `screen` gives all 194 instructions with ESI / EDI
// swapped (35). The link's 41 is the same rows, plus the place of one cell store / constant load pair and the scratch rotation going on for
// one more call: not a separate source problem. m1c 43 -> 27, ~105 forms: the score's first store volatile in place of CONV_EXPOSE(score), the name's
// format read in the call. Left: the count in EAX (game ECX, one step of the scratch rotation from there to the first score call)
// and `cmp [slot],eax` for the game's load + `cmp ecx,eax`. That compare matches with `int limit = SessionInt(..)` first and `first`
// read volatile from the score in both arms of an if (194 of 194 instructions, no missing one), but mode / session then swap ESI / EDI: 35. i3s 43 unchanged, ~450 climbed forms. Best 36 in the harness (no CONV_EXPOSE(score),
// no session local, the name's format read in the call), not kept: it scores 50 in the whole-program link where this one
// scores 41, and the game's score is memory-resident as here. i2d 43 unchanged, 19 forms (count stored late 46). h10d 55 -> 43: the name's format string is read before the name is set. h7d 55 unchanged (41 in the whole-program link: the score's slot is shared there): ~375 forms of
// the count, the compares, the cell store order and the session read; the real FormatInt / Func_ECB60 bodies (95). h4l 55 unchanged, 24 forms: the count as an inlined function with a return per arm
// (55, with the + 1 outside 73), stored in each arm 111, as a ?: 55; the compare through a by-value helper, by reference
// or with best / current locals 68; zero before size 70. h2l 79 -> 55: Func_ECB60's parameter order (79 -> 73); the score reaches FormatInt by
// reference (71); the count stored first, then each cell's y before its x (63: the constant loads interleave as in the
// game); the last three vectors in a block of their own, in the order size, zero, box (55: the frame's slots are shared as
// in the game). Left: the count is built in EAX (game ECX), `cmp [slot],eax` for the game's load + `cmp ecx,eax`, and
// zero / box in each other's slot (zero shares the score's slot in the game). Tried: a helper for the count (no change)
// or for the score cell (96), `n` or the count as the loop's own counter (137), a `best` local (70), the compare turned
// round (59), other orders (57) and other names (no change) for the three vectors, no CONV_EXPOSE (110).
// f43k 134 -> 79: CONV_EXPOSE(score), the score lives in [esp+0x18] (the memory-resident form the notes below describe); w27a 178 -> 134: SResultStyle's +0x10/+0x18/+0x2C pairs are CVec2 and +0x24
// an int (the game copies them as dwords, +0x20 as a float, and builds +0x10 through a CVec2 temporary; the
// frame is the game's 0x24 now), the name arm stores text before the pivot and the callbacks a, c, b; g_session
// read into a local before the score (game: EDI, loaded at 0x75A75); BEHAVIOUR FIX: Func_ECB60 gets
// (&box, &size, &zero), not (&zero, &size, &box) (game c = &[0x20] = the box metrics, d = &[0x18] = zero); the
// score goes to FormatInt through a by-value wrapper parameter (its copy shares the CVec2 temporaries' slot).
// Left: ours keeps the score in EBX and loads `screen` late; the game homes `screen` in EBX at entry and keeps
// the score only in its slot (`mov [esp+0x18],eax; call; mov ecx,[esp+0x18]; cmp ecx,eax`), the slot shared
// with the name, the CVec2 temporaries and `zero`. Diagnostic (not kept, unfaithful: the game's FormatInt only
// reads *value): with a FormatInt stand-in that keeps its pointer and `ResultScoreText(&score)` the score is
// memory-resident, EBX/ESI/EDI are the game's and the score is 77 (left: score slot +0xC for +0x18,
// `cmp [slot],eax`). Tried: a one-member struct for the score (no change), the format call written in both
// arms (385), no __stdcall (plain cdecl, caller-pop: Slot2 31 -> 43), a `best` local (no change).
// esc473 361 -> 178: the score is re-read only on the `score < session`
// path and an unused board slot jumps straight to the format with the first read (game 0x75CC1 `je 0x75B58`),
// written as `if (<) re-read; else if (used) goto withName;` with the name arm last behind `if (0)`, which
// also gives the game's arm order; the m_30/m_34 pair as a CVec2 temporary (esc451). Tried: a showScore bool
// and a `?:` condition (both keep a sete bool, 355/359). Left: the first score read kept in EDI and copied to
// its slot (the game stores the call result straight to [esp+0x18]), the frame 8 smaller than the game's, the
// g_session reload hoisted above the 0x467980 stores. Before: 148 of ~290 diff lines; the calls, prologue, vcalls and callee conventions agree; differs: the game lays the main (FormatInt) arm right after the score test and puts the FormatWithText arm last, ours has them swapped; the player count is built in ECX and the g_session reload hoisted above the 0x467980 stores; the cell stores are scheduled differently (game: 40.0/200.0/50.0/5.0/22.0 loads interleaved); tried: one attempt only (|| form with the main arm first))
void __stdcall LayoutResultCells(C_vt_003ABFC4 *screen)
{
    InitBoardLayout();
    void *mode = *(void **)((char *)g_session + 0x1B8);
    if (SessionBool(mode, 0x98) && !SessionBool(mode, 0xA0) && !g_fe_5A3759) {
        *(int *)&g_fe_56D810[8] = *((unsigned char *)&g_game + 0x2E183) + 1;
    } else {
        int n = 0;
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (g_netSession.m_players[i])
                n++;
        *(int *)&g_fe_56D810[8] = g_numLocalRacers + n + 1;
    }
    g_fe_467980[0].x = 0.0f;
    g_fe_467980[1].x = krCellGap; g_fe_467980[2].x = krCellGap; g_fe_467980[3].x = krCellGap; g_fe_467980[4].x = krCellGap;
    g_fe_467980[5].x = krCellGap; g_fe_467980[6].x = krCellGap; g_fe_467980[7].x = krCellGap; g_fe_467980[8].x = krCellGap;
    g_fe_467980[9].y = krNameColumnWidth;
    g_fe_467980[9].x = krFirstColumnIndent;
    g_fe_467980[10].y = krPlaceColumnWidth;
    g_fe_467980[10].x = krColumnGap;
    g_fe_467980[11].y = krScoreColumnWidth;
    g_fe_467980[11].x = krColumnGap;
    *(float *)&g_fe_56D850.m_40 = 22.0f;        // m15w: 0x56D890 is the text record template's +0x40 (its height)
    // esc473: the score is read again only when it is below the session's (game 0x75B4A); with the board
    // slot unused the game goes straight to the format (0x75CC1 `je 0x75B58`) with the first read.
    void *session = g_session;
    {
        int score;
        int got = SessionInt(mode, 0xF8);
        // matching (m13w): the session's function table is read before the score is stored (0x75B33 / 0x75B37), and the
        // score is read back from its slot once (volatile, 0x75B3E). Both arms are the same read: the condition only counts
        // as one more use of `mode`, which puts mode in ESI and session in EDI.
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
        g_fe_56C850[0][2].m_20 = g_feFade.m_selected;
        // (game 0x75B9F: the pair goes through a CVec2 temporary, `movss [t]; mov r,[t]` copy-outs: esc451)
        *(CVec2 *)&g_fe_56C850[0][2].m_30 = CVec2(1.0f, 0.5f);
        g_fe_467760[0][2].a = (int)DrawFeCellFitB;
        g_fe_467760[0][2].b = (int)FeDrawCellText;
        g_fe_467760[0][2].c = (int)&g_fe_56C850[0][2];
    }
    if (0) {
    withName:
        CUtf8Text name;
        name.text = (const char *)g_onlineBoard[0].m_player;
        ResultNameText(name, g_fe_467A28[0][2], g_textBank->strings[0x2F0]);
        g_fe_56D730.colour = g_fe_56D660.colour;
        g_fe_56D730.m_18 = g_fe_56D660.m_18;
        g_fe_56D730.m_20 = g_fe_56D660.m_20;
        g_fe_56D730.m_24 = g_fe_56D660.m_24;
        g_fe_56D730.m_2c = g_fe_56D660.m_2c;
        g_fe_56D730.m_30 = g_fe_56D660.m_30;
        g_fe_56D730.text = g_fe_467A28[0][2];
        g_fe_56D730.m_10 = CVec2(1.0f, 0.5f);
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
        g_widgetMgr.m_w49D0.Func_ECB60(&box, &size, 0, &zero, false, g_fe_56D810, g_fe_467738);
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
