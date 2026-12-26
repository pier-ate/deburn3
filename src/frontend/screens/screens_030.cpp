// Front-end screens, TU 0x8BD20-0x8C920 (config/tu_split.csv tu 240, .CRT$XCU segment 229:
// headers H1 H2 H3 H5 H4 H6). The online results board: BoardShow (0x8BD20); the BoardApply
// (0x8BFF0) and the sprite layout (0x8C670) follow.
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
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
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

// The file's own constants, in the game's order (row 242 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBoardTopMargin   = 8.0f;
const float krBoardRowPitch    = 13.0f;
const float krRankColumnWidth  = 40.0f;
const float krNameColumnWidth  = 120.0f;
const float krTimeColumnWidth  = 140.0f;
const float krScoreColumnWidth = 80.0f;
const float krColumnGap        = 5.0f;
extern const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };   // 0x003926E4 text ids of the ranks (screens_026.cpp has its own copy)

// One object of two compiler numbers stands here in the game (ownconsts.py: hidden objects); a zero vector leaves nothing in .data. Its name is a guess.
const CVec2 kBoardPivot(0.0f, 0.0f);
const float krBoardAnchorX = krRankColumnWidth + krTimeColumnWidth;     // 0x0056E008 180
const float krBoardTop = krListTop + 10.0f;                             // 0x0056DFA0 95
const float krPanelSpan = krMenuPageRightEdge - krBoardAnchorX;         // 0x0056DDE4 430
const float krTableHeight = (krListBottom - krListTop) - 20.0f;         // 0x0056E000 305
const float krGroupHeadingHeightInPixels = krColumnGap * 6.5f;          // 0x0056DF94 32.5

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants242(float r) { return r * krBoardRowPitch + r * krPopupWidth; }

// ---- from C_vt_003ABF04.cpp (tools/filemerge.py --move) ----
// The two text-layout tables of the board (0x56D810 and 0x56D660 / 0x56D870), laid out by 0x8A0E0.
struct SFeCell { float a; float b; bool c; };           // 12 bytes
extern SFeCell g_fe_467980[14];                         // 0x00467980 (9 cells, then the extra row of 5)
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the board's text record template
extern CFeTextRecord g_fe_56D850;               // 0x0056D850 the record template
extern char g_fe_56D810[0x20];

// FUNCTION: 0x0008b210
// Opens the board screen with the widget mask `mask`: empties the first six rows, sets the caption
// and starts the fade-in.
bool __stdcall Func_8B210(int mask, C_vt_003ABF04 *screen)
{
    CVec4 aligned16;                    // dead: the game's frame is 16-aligned (and esp,-16)
    ((COnlineScreen3ABF84 *)screen)->Open(mask);
    for (int i = 0; i < 6; i++) {
        g_onlineBoard[i].m_used = 0;
        *(int *)&g_onlineBoard[i].m_pad30[4] = 0;
    }
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0x241]);
    g_widgetMgr.m_w0A7C.Refresh();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    // esc112: the two layer numbers are separate member reads, +1 first (the game's `lea eax,[ecx+1]; add ecx,2`).
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    BoardShow(screen);
    return true;
}
int __cdecl CompareBoardRows(const void *pa, const void *pb);

// FUNCTION: 0x0008b300
// Slot 2: adds the row, sorts the board and refreshes the screen.
void C_vt_003ABF04::Slot2(int arg)
{
    CONV_ALIGN_OBJ();
    ((COnlineScreen3ABF84 *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareBoardRows);
    bool flag;
    if (g_widgetMgr.m_w49D0.m_active) {
        g_widgetMgr.m_w49D0.Func_ED140();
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

// Copies the record template (0x50 bytes): the CVec2 pairs as dwords, only +0x40 through an XMM register.
static __forceinline void CopyRowRecord(CFeTextRecord &rec, const CFeTextRecord &t)
{
    rec.m_00 = t.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&t.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&t.m_18;
    rec.m_20 = t.m_20;
    *(CVec2 *)&rec.m_30 = *(const CVec2 *)&t.m_30;
    *(CVec2 *)&rec.m_38 = *(const CVec2 *)&t.m_38;
    *(float *)&rec.m_40 = *(const float *)&t.m_40;
    rec.m_44 = t.m_44;
    rec.m_text = t.m_text;
    rec.m_4c = t.m_4c;
}

// One board cell: the template record with its text, left aligned half-height size and the caption colour,
// registered with the row's cell callbacks.
static __forceinline void FillBoardCell(int row, int col, int textId, const CVec4 &caption)
{
    CopyRowRecord(g_fe_56C850[row][col], g_fe_56D850);
    g_fe_56C850[row][col].m_text = (const char *)g_textBank->strings[textId];
    *(CVec2 *)&g_fe_56C850[row][col].m_30 = CVec2(0.0f, 0.5f);
    g_fe_56C850[row][col].m_20.v = caption.v;
    g_fe_467760[row][col].a = (int)DrawFeCellFitA;
    g_fe_467760[row][col].c = (int)&g_fe_56C850[row][col];
    g_fe_467760[row][col].b = (int)FeDrawCellTextA;
}

// FUNCTION: 0x0008b440 ?BoardRowText@@YAXXZ (h16d MATCH 194 -> 0: the id table starts at its first id, 0x3926E4, indexed [i - 1] and [i - (nA + 1)]; nA + 1 written out at every use; nA declared before nB. SUPERSEDED history: h14d 200 -> 194: nA + 1 as one local, both row loops on one `i` from 1 (the game's loop tests and unroll count). Left: the remainder of the first row loop counts down and walks &g_fe_3926E0[i] in the game (66 forms: `i - nA` 199, own counters 402+, a pointer 305, text id by reference no change), nA in EDI and nA + 1 in EBX (ours ECX / EDI), the vector slot. h11d 453 -> 200:CopyRowRecord in CVec2 pairs, every later field through the full global path (no rec / step pointers), the first row loop counts from 0. Left: the game keeps nA + 1 in EBX across the function. Older: w61a 453 kept: the m10..m1c copy as `int m10[4]` in a for / do-while loop 1154 (VC keeps the loop); the jmp + lea esp,[esp]; nop before the unrolled loop is loop-head padding; w52j 477 -> 453: FillBoardCell writes the step a, b, c (the step pointer's base moves to &step->c: the game's `[ecx-8]/[ecx-4]/[ecx]`; the old a, c, b order based it at +4); tried w52j: step store orders (6: 453 / 463 / 465 / 475 / 477 / 479), the m10/m14/m18/m1c copy order x the three best step orders (72; best stays m10, m18, m14, m1c), CVec2 pairs for the dword copies (530+), an inlined CFeTextRecord operator= copy (float members copy through XMM: 817), 50 random orders of the copy block (best 532), the racer counting loop as bool / char / int local, ptr local, while / do-while, `nB += f; nA += !f` (429 but setcc, not the game's branches: not kept), declaration orders of nA/nB/n (no change); the game's BL flag load and the m14-before-m18 store order remain; w51c 477 unchanged: the racer flag read straight in the `if` (no `char finished` local) is the same code; the game's BL load + `test bl,bl` takes EBX, which is why its counts are EDI/ECX; the base of the REMAINDER copies (m10 at [eax+0x188] = game) is rec+0x18 in the game but rec+0x14 in ours even with m18 copied second, and the scheduler loads m1c before m18 there; copy order m10, m14, m1c, m18: 575; structure, frame (0x24), loop shape, callbacks and table indices agree; differs in register allocation: the game keeps the racer counts in EDI/ECX (ours EBX/EDX) and loads the racer flag into BL before the test, the template/caption hoists are in a different order (game: caption XMM0, m3c ESI, m40 XMM1; ours m40 first) and the unrolled loop's pointer base is rec+0x14 (game rec+0x18), which shifts every store offset; tried: CFeTextRecord fields (float copies), SBoardRec with CVec2 pairs, all-int fields, m3c/m40 last in the copy, caption local const / assigned, m18-first copy order (base follows the first copied dword: next try m14 first); esc478 586 -> 477: the base is the offset of the SECOND dword
// copied (m10,m14 -> rec+0x14; m14,m10 -> +0x10; m18,m10 -> +0x10; m10,m18 -> +0x18 = game), so m18 is copied second;
// m10..m1c before v00 moves the movaps (607). Left: the m14/m18 store order, the remainder loop (game: a count-down `dec edi`
// walking &g_fe_3926E0[i]), BL racer flag, nA+1 kept in EBX)
// Lays out the board's text rows: the grid column widths from the finished / unfinished racer counts, a
// record per row copied from the template (one text id per row), and the two group header rows.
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
// ---- end of it ----
void BoardRowText();                                 // 0x8B440 (no arguments)

// The record copy as BoardShow has it: the vectors by operator=, the 8-byte pairs as CVec2, +0x40 as a float. The pair
// at +0x38 decides what the game keeps in registers across the row loop (m_38 / m_3c, not m_30 / m_34).
static __forceinline void CopyBoardRecord(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    rec.m_00 = tmpl.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&tmpl.m_18;
    rec.m_20 = tmpl.m_20;
    *(CVec2 *)&rec.m_30 = *(const CVec2 *)&tmpl.m_30;
    *(CVec2 *)&rec.m_38 = *(const CVec2 *)&tmpl.m_38;
    *(float *)&rec.m_40 = *(const float *)&tmpl.m_40;
    rec.m_44 = tmpl.m_44;
    rec.m_text = tmpl.m_text;
    rec.m_4c = tmpl.m_4c;
}

// FUNCTION: 0x0008bd20 ?BoardShow@@YGXPAVC_vt_003ABF04@@@Z (h2l MATCH 17 -> 0: Func_ECB60's parameter order (6) and BoardApply taking a bool, so the
// call is `push 1` (11). h1l 82 -> 17: full member paths instead of the rec / dst / src locals, the record copy as CVec2
// pairs, b before a in every cell constant pair, the corner block with its own locals. SUPERSEDED history: f43b: eight orders of the last six member copies (m_44 m_48 m_38 m_3c m_40 m_4c) give 82-89, none makes the loop hoist m_38 / m_3c and reload m_4c as the game does; f10d: the game hoists only m_38/m_3c (EDI/ESI) and m_40 (XMM1) and reloads m_4c per row through EBX, ours hoists m_4c too (ESI) and takes EBX for m_38; the cell constants: the game loads 110/120/140 up front and 5.0/80 when XMM1/XMM2 are free again, ours loads 110, 5.0, 80 first (same store order). Tried f10d: the record as sub-structs (quad +0x10, pair +0x30, triple +0x44) with `*dst = *src` (134) or per-member struct copies (139: block copies through lea, m_38/m_3c no longer hoisted), 110/120/140 as float locals (86), the 9.b/11.b/12.b stores first (86, the other loads still lead). Older draft note:frame (and esp,-16; sub esp,0x24) matches; the game hoists the template loads (esi/edi/xmm1-3) and copies the record in a different order, the cell constants are stored in a different order, and the three CVec2 temporaries behind Func_ECB60's pointers are guessed; tried: split names for the row fields (g_fe_56C880/84/98) to stop store forwarding, flat SFeStep stride.
// esc472: 241 -> 86: the record copy through SBoardRecordBits (dword fields, float +0x40, CVec4 operator= for the vectors,
// game emission order), the row's +0x30 pair as a CVec2 local declared inside the loop (hoisted after the guard),
// g_fe_467760[0][row] direct stores, the corner values as float locals feeding CVec2 temporaries, cell 13 b before a.
// Left: every temp/zero-pair slot is 8 lower than the game's (an 8-byte object below them in the game's frame), the loop
// hoists m_38/m_3c/m_4c into EBX/EDI/ESI (game: m_3c ESI, m_38 EDI, EBX temp) and 5.0 loads before 120/140)
// Lays the results board out: the grid constants, one record per row copied from the template (rows
// 3 and 4 get their title text, the others none) with the row's cell callbacks, then the screen's
// two corner points and the board widget's set-up.
void __stdcall BoardShow(C_vt_003ABF04 *screen)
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
        *(CVec2 *)&g_fe_56C850[0][row].m_30 = CVec2(0.0f, 0.0f);
        if (g_fe_56C850[0][row].m_text) {
            g_fe_467760[0][row].a = (int)DrawFeCellFitA;
            g_fe_467760[0][row].c = (int)&g_fe_56C850[0][row];
            g_fe_467760[0][row].b = (int)FeDrawCellTextA;
        }
    }
    // The game builds each screen point as a CVec2 temporary (int copy-out) and the three Func_ECB60 points again
    // from the same four values (XMM1-4 loaded once).
    {
        float x0 = krBoardAnchorX, y0 = krBoardTop, x2 = krPanelSpan, y2 = krTableHeight;
        RawAt<CVec2>(screen, 8) = CVec2(x0, y0);
        RawAt<CVec2>(screen, 0x10) = CVec2(0.0f, 0.0f);
        RawAt<CVec2>(screen, 0x18) = CVec2(x2, y2);
        CVec2 size(x2, y2);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(x0, y0);
        // (0x8BFC3: c = anchor, b = size in ECX, d = pivot)
        g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, 0, &pivot, false, g_fe_56D810, g_fe_467738);
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
    BoardApply(true);
}

// The icon strip's sprite layout (callback of the results board, 0x8C670).
struct SBoardIconCtx : SOnlineIconCtx           // 0x44 bytes: an icon plus the repeat count
{
    int  count;                                 // +0x40 (SOnlineIconCtx is padded to 0x40)
};
typedef char CheckSize_SBoardIconCtx[offsetof(SBoardIconCtx, count) == 0x40 ? 1 : -1];
// The 0x20-byte head (pos, size, colour) of the sprite record the draw callback reads: the game's second local
// is no bigger than this; a whole CFeSprite makes the frame 0x20 too large (0x114 vs the game's 0x104: w49ag).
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
#define g_fe_4608F4 ((struct CTexture *)g_strikePipLayers[1])   // 0x004608F4 the icon texture (b6x)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3750
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const struct SBoardTint *tint,
                            const SBoardIconCtx *ctx);

// The board's rows and its text cells (5 per row), indexed at every use: a pointer local moves the base registers.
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

// The game calls the header inline Min (0x114E0, core/maths.h) out of line here; the harness stand-in is
// this extern "C" name and the final link resolves it to the out-of-line copy.
extern "C" int __cdecl Min_114E0(int a, int b);
#pragma comment(linker, "/alternatename:_Min_114E0=?Min@@YAHHH@Z")

// esc600: IntToWStr written in an inline candidate. The aligned BoardApply called it directly, which took its dst
// out of EAX for the whole program (sublink string_001 + this TU; the game keeps EAX). Same rule as worldtime's
// RaceMsgDigits (esc598); harness scores unchanged.
static __forceinline void BoardApplyDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}
// esc665: the same for FormatTime 0x63FD0: BoardApply's direct call took FormatArgs 0x641C0's `b` out of ECX in the
// whole-program link (game a/b/c = EAX/ECX/EDX). One of two edges; the other is CFeFrontEnd::AddTime 0xE3AF0
// (C_vt_003AB500.cpp, FeAddFormatTime). Either alone leaves FormatArgs wrong (esc663 had only this one).
static __forceinline void BoardApplyTime(UTF16 *out, float seconds)
{
    FormatTime(out, seconds);
}

// FUNCTION: 0x0008bff0 ?BoardApply@@YGX_N@Z (m59x 30 -> 0, MATCH, plain C++. The time / status cell's text and context are stored once BEHIND the
// two arms: the compiler copies such a short common tail into both, and only then keeps `text` in EAX from its reload behind FormatTime to the
// join; written out in each arm it is loaded twice (30-48). The icon strip's stores go callback, pivot, context. What brought it here (h11d
// 611 -> 33): rows as g_onlineBoard[pos].member with an int position, cells through the full global path at every store, one function-scope
// idx / pos for all loops, the text copy as an inlined function; the name loop's copy written twice (w33a).)
// Fills the results board's cells: how many rows are still racing (racers not finished, board entries
// not yet done), then for each board row the name cell (column 2), the time / status cell (column 3)
// and the score cell (column 4), each a copy of the record template plus its draw callback.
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
        BOARD_CELLS[idx][2].m_20 = g_feFade.m_selected;
        *(CVec2 *)&BOARD_CELLS[idx][2].m_30 = CVec2(0.0f, 0.5f);
        g_fe_467760[idx][2].a = (int)DrawFeCellFitA;
        g_fe_467760[idx][2].c = (int)&BOARD_CELLS[idx][2];
    }
    pos = 0;
    for (idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && BOARD_ROWS[pos].used) {
            UTF16 *text = g_fe_467A28[idx - 1][2];
            if (!BOARD_ROWS[pos].f1) {
                CopyBoardRecord(BOARD_CELLS[idx][3], g_fe_56D850);
                *(CVec2 *)&BOARD_CELLS[idx][3].m_30 = CVec2(0.5f, 0.0f);
                if (BOARD_ROWS[pos].f3) {
                    BoardApplyTime(text, BOARD_ROWS[pos].time);
                    BOARD_CELLS[idx][3].m_20 = g_feFade.m_selected;
                    g_fe_467760[idx][3].a = (int)DrawFeCellFitB;
                } else {
                    if (BOARD_ROWS[pos].f2) {
                        CopyCellText(text, g_textBank->strings[0x2c60 / 4], 0x23);
                        BOARD_CELLS[idx][3].m_20 = g_feFade.m_caption2;
                    } else {
                        CopyCellText(text, g_textBank->strings[0xba8 / 4], 0x23);
                        BOARD_CELLS[idx][3].m_20 = g_feFade.m_caption;
                    }
                    g_fe_467760[idx][3].a = (int)DrawFeCellFitA;
                }
                // m59x: written once behind the two arms; the compiler copies these two statements into both.
                BOARD_CELLS[idx][3].m_text = (const char *)g_fe_467A28[idx - 1][2];
                g_fe_467760[idx][3].c = (int)&BOARD_CELLS[idx][3];
            } else {
                g_fe_56DB60[idx - 1].count = Min_114E0(5, BOARD_ROWS[pos].count);
                g_fe_56DB60[idx - 1].texture = g_fe_4608F4;
                g_fe_56DB60[idx - 1].size = CVec2(28.0f, 28.0f);
                g_fe_56DB60[idx - 1].colour = g_feFade.m_selected;
                g_fe_56DB60[idx - 1].uv0 = CVec2(0.0f, 0.0f);
                g_fe_56DB60[idx - 1].uv1 = CVec2(1.0f, 1.0f);
                g_fe_467760[idx][3].a = (int)BoardIconStrip;    // m59x: callback, record field, context, as in the other arm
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
            BOARD_CELLS[idx][4].m_20 = g_feFade.m_caption;
            g_fe_467760[idx][4].a = (int)DrawFeCellFitB;
            g_fe_467760[idx][4].c = (int)&BOARD_CELLS[idx][4];
            pos++;
        }
    }
    if (flag)
        g_widgetMgr.m_w49D0.Func_ED6C0();
}

// FUNCTION: 0x0008c670
// h1l (73 -> MATCH): `at` as one sum ending in `+ CVec2(index * size.x, 0.0f)`: the shift is evaluated between the step
// products and y is copied without an add (9); (float)i in a local (6), in redundant parentheses (0, permuter). Older notes:
// w49ak (73, unchanged): `pivot * *scale` and `*scale * pivot` compile to the same code (VC loads the second operand first here; the
// game's xmm1 / edx order comes from its xmm0 being busy with (float)i * size.x, hoisted between the two step multiplies); the shift as a
// named local before step / after base (88, the scheduler leaves cvtsi2ss after the base temps in both), `size.x * (float)i` and
// `(float)i * size.x + base.x` (73): no change.
// w49ag 193 -> 73 (frame 0x104 and every slot but the step/base temporaries match): (1) the second sprite record is
// a 0x20-byte {pos, size, colour} (SBoardQuad, cast for the callback), not a whole CFeSprite (frame 0x124); (2) `at`
// lives in an inner block around the SetImage call, with spr declared before the block (the game's `at` slot sits
// above `one`, ours was the lowest slot: block scope moves an address-taken local, f34a); left: the game computes
// `(float)i * size.x` between the two step multiplies and keeps it live (ours after the base temps; `float shift`
// before/after step = 88), step.x = scale.x * pivot.x loads scale first (ours pivot first; operand order, scalar
// CVec2(a*b, c*d) builder 167).
// w27b (193, unchanged): the game computes `(float)i * size.x` (xmm0) right after the first step multiply and keeps
// it live while step/base go through xmm1; ours sinks it below the base temps and works in xmm0 throughout. Tried:
// `float shift` as the first statement and after `step`, step/base through Vec2(..) builders (196 each, reverted).
// esc555 275 -> 193: `out` first takes spr's pos/size/colour and the placement then works on out's own fields
// (the game copies [spr] -> [out] with int moves and re-reads out.pos for the multiply), at = CVec2(..) assigned
// from a constructed temporary, step = *scale * pivot; left: frame 0x114 vs 0x104 (slots only below the call) and
// the i * size.x conversion the game schedules between the step multiplies. Older note:
// Differs: frame (game sub esp,0x104, ours 0xf4) and the order of the CVec2 temporaries: the game builds step, base and
// the sprite position as named locals through return slots ([0x48]->[0x60], [0x58]->[0x70], ...), copies the sprite
// position/size into a second record and passes `one` and the product by pointer to Vec4Min.
// Tried: scalar vs CVec2-operator forms (pivot*scale vs scale*pivot), Vec4Min with named product, CVec4 field-wise `one`.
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
            float index = ((float)i);       // the parentheses decide the load order of the tint sum below (h1l)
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
