// Front-end screens, TU 0x8BD20-0x8C920 (config/tu_split.csv tu 240, .CRT$XCU segment 229:
// headers H1 H2 H3 H5 H4 H6). The online results board: BoardShow (0x8BD20); the BoardApply
// (0x8BFF0) and the sprite layout (0x8C670) follow.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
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

// The board's tables (defined in C_vt_003ABF04.cpp / the data of 0x8A0E0).
struct SFeCell { float a; float b; bool c; };           // 12 bytes
extern SFeCell g_fe_467980[14];                         // 0x00467980 (9 cells, then the extra row of 5)
// SFeStep / g_fe_467760 0x00467760: frontend/online/screens_C_vt_003ABF04.h
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the record template
extern CFeTextRecord g_fe_56C850[9];                    // 0x0056C850 the results board records
extern float g_fe_56E008, g_fe_56DFA0, g_fe_56DDE4, g_fe_56E000;    // 0x0056E008, 0x0056DFA0, 0x0056DDE4, 0x0056E000
extern char g_fe_56C880[], g_fe_56C884[], g_fe_56C898[];    // 0x0056C880, 0x0056C884, 0x0056C898 (fields of g_fe_56C850's rows, 0x50 apart)
extern const char *g_fe_56C988, *g_fe_56C9D8;               // 0x0056C988, 0x0056C9D8 (row 3 / row 4 text)
void BoardRowText();                                 // 0x8B440 (no arguments)
// 0x1C3A80 / 0x1C4850: the row cell callbacks.
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);

// The record as BoardShow copies it (esc472): the game moves +0x10..+0x1C, +0x30/+0x34 and +0x44..+0x4C as
// dwords reloaded per row and keeps only +0x38/+0x3C (ESI/EDI), +0x40 (XMM1, a float here) and the two vectors in
// registers across the loop; with CFeTextRecord's float fields our build hoisted every float into XMM4-7.
struct SBoardRecordBits
{
    CVec4 m_00;
    int   m_10, m_14, m_18, m_1c;
    CVec4 m_20;
    int   m_30, m_34, m_38, m_3c;
    float m_40;
    int   m_44, m_48, m_4c;
};

// FUNCTION: 0x0008bd20 BoardShow (NONMATCHING 82; f43b: eight orders of the last six member copies (m_44 m_48 m_38 m_3c m_40 m_4c) give 82-89, none makes the loop hoist m_38 / m_3c and reload m_4c as the game does; f10d: the game hoists only m_38/m_3c (EDI/ESI) and m_40 (XMM1) and reloads m_4c per row through EBX, ours hoists m_4c too (ESI) and takes EBX for m_38; the cell constants: the game loads 110/120/140 up front and 5.0/80 when XMM1/XMM2 are free again, ours loads 110, 5.0, 80 first (same store order). Tried f10d: the record as sub-structs (quad +0x10, pair +0x30, triple +0x44) with `*dst = *src` (134) or per-member struct copies (139: block copies through lea, m_38/m_3c no longer hoisted), 110/120/140 as float locals (86), the 9.b/11.b/12.b stores first (86, the other loads still lead). Older draft note:frame (and esp,-16; sub esp,0x24) matches; the game hoists the template loads (esi/edi/xmm1-3) and copies the record in a different order, the cell constants are stored in a different order, and the three CVec2 temporaries behind Func_ECB60's pointers are guessed; tried: split names for the row fields (g_fe_56C880/84/98) to stop store forwarding, flat SFeStep stride.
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
    g_fe_467980[10].b = 40.0f;
    g_fe_467980[11].b = 120.0f;
    g_fe_467980[12].b = 140.0f;
    g_fe_467980[10].a = 0.0f;
    g_fe_467980[11].a = 5.0f;
    g_fe_467980[12].a = 5.0f;
    g_fe_467980[13].b = 80.0f;
    g_fe_467980[13].a = 5.0f;
    for (int row = 2; row < RawAt<int>(g_fe_56D810, 12); row++) {
        CVec2 zeroPair(0.0f, 0.0f);     // copied into the row's +0x30 through two dword moves (hoisted into the preheader)
        CFeTextRecord *rec = &g_fe_56C850[row];
        SBoardRecordBits *dst = (SBoardRecordBits *)rec;
        const SBoardRecordBits *src = (const SBoardRecordBits *)&g_fe_56D850;
        dst->m_10 = src->m_10;
        dst->m_14 = src->m_14;
        dst->m_18 = src->m_18;
        dst->m_1c = src->m_1c;
        dst->m_00 = src->m_00;
        dst->m_20 = src->m_20;
        dst->m_30 = src->m_30;
        dst->m_34 = src->m_34;
        dst->m_44 = src->m_44;
        dst->m_48 = src->m_48;
        dst->m_38 = src->m_38;
        dst->m_3c = src->m_3c;
        dst->m_40 = src->m_40;
        dst->m_4c = src->m_4c;
        // The game reaches these fields through other names (no store forwarding with the copy above).
        if (row == 3)
            g_fe_56C988 = (const char *)g_textBank->strings[0xB9C / 4];
        else if (row == 4)
            g_fe_56C9D8 = (const char *)g_textBank->strings[0xBAC / 4];
        else
            *(const char **)(g_fe_56C898 + row * 0x50) = 0;
        *(CVec2 *)(g_fe_56C880 + row * 0x50) = zeroPair;
        if (*(const char **)(g_fe_56C898 + row * 0x50)) {
            g_fe_467760[0][row].a = (int)DrawFeCellFitA;
            g_fe_467760[0][row].c = (int)rec;
            g_fe_467760[0][row].b = (int)FeDrawCellTextA;
        }
    }
    // The game builds each screen point as a CVec2 temporary (int copy-out) and the three Func_ECB60 points again
    // from the same four values (XMM1-4 loaded once).
    float x0 = g_fe_56E008;
    float y0 = g_fe_56DFA0;
    float x2 = g_fe_56DDE4;
    float y2 = g_fe_56E000;
    CVec2 corner2(x2, y2);
    CVec2 corner1(0.0f, 0.0f);
    CVec2 corner0(x0, y0);
    RawAt<CVec2>(screen, 8) = CVec2(x0, y0);
    RawAt<CVec2>(screen, 0x10) = CVec2(0.0f, 0.0f);
    RawAt<CVec2>(screen, 0x18) = CVec2(x2, y2);
    // BEHAVIOUR FIX (0x8BFC3): anchor c = (x0, y0) ([esp+0x38] -> s+8), pivot d = (0, 0) (s+12), size b = (x2, y2)
    // (ECX), as RawAt 8 / 0x10 / 0x18 above; the draft passed the zero pivot as the anchor and (x0, y0) as the pivot
    g_widgetMgr.m_w49D0.Func_ECB60(0, &corner0, &corner2, &corner1, false, g_fe_56D810, g_fe_467738);
    g_widgetMgr.m_w49D0.Func_ED6C0();
    SBoardFlag on;
    on.on = 1;
    BoardApply(on);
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
extern CVec4 g_feCaptionColour[2];              // 0x00557A00 (+0x10: the second caption colour)
extern struct CTexture *g_fe_4608F4;            // 0x004608F4 the icon texture
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3750
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const struct SBoardTint *tint,
                            const SBoardIconCtx *ctx);

// The record copy as BoardShow does it (esc472): dword fields, float +0x40, vectors through CVec4 operator=.
#define BOARD_COPY_TEMPLATE(rec) CopyBoardTemplate(rec)
static __forceinline void CopyBoardTemplate(CFeTextRecord *d)
{
    const CFeTextRecord *o = &g_fe_56D850;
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

// Bounded copy of a UTF-16 string into a 0x23-character cell (Criterion's inline wcsncpy).
#define BOARD_COPY_TEXT(dst, src)                                                                      \
    do {                                                                                               \
        UTF16 *d_ = (dst);                                                                             \
        const UTF16 *s_ = (src);                                                                       \
        *d_ = *s_;                                                                                     \
        for (;;) {                                                                                     \
            if (d_ >= (dst) + 0x22) {                                                                  \
                *d_ = 0;                                                                               \
                break;                                                                                 \
            }                                                                                          \
            if (*s_ == 0)                                                                              \
                break;                                                                                 \
            s_++;                                                                                      \
            d_++;                                                                                      \
            *d_ = *s_;                                                                                 \
        }                                                                                              \
    } while (0)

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

// FUNCTION: 0x0008bff0 BoardApply (NONMATCHING w53a re-measured 611, nothing kept: 12 spellings of loop 1's `used && !f1` (f1 first, char locals, nested ifs, `||`/continue, `!= 0 && == 0`, `n -= ..`, pointer walk) give the same code; in ours the field VC takes as the pointer IV base is compared with `cmp byte [ecx],0` and the others are loaded into a register, in the game the base is f1 (+1) in loops 1 and 2, name (+0x34) in the name loop, score (+0x2c) in loop 3 (ours +0 / +3 / +0): the max-offset field for loops 1, 3 and the name loop, loop 2's base is not the highest access (rule not found). Older: w49q 645 -> 615: `const __m128 sel = g_feColourSelected.v` before the name loop (the game keeps the colour in XMM0 across loop 1; a per-row global read is never hoisted) + the harness Utf8ToUnicode as a plain real leaf (the old opaque/COMDAT stand-in made XMM0 dead across the call: sel spilled, 654). Tried, no gain: bool flag types, pointer-walk/nested-if forms of the n-- loop (the game bases its row pointer on the 2nd flag byte and loads `used` into BL, ours bases on `used`), exact xmmclobber write sets for IntToWStr/FormatTime/Min (622: loops 2/3 then hoist their CVec2 constants into XMM2-5, the game's do not), CVec2 pair copies through locals (757), operator= out of line (790). Left: slot order (game idx 0x10 < n 0x14 < cur 0x18, ours reversed), loop pointer bases (+0x34 / +1 / +0x2c), the template copy schedule (game pairs `ld,ld,st,st` through ECX/EDX). Older: w33a 741 -> 645 (skeleton diff 280 -> 110, insns 394 -> 410 of 426): (1) the template copy through SBoardRecordBits in BoardShow's order (dword fields, float +0x40, CVec4 vectors; the game's copy is operator='s dword form, not CFeTextRecord's float fields): 741 -> 712; (2) the name loop's text copy written twice, `if (idx <= n) {copy} else if (used) {Utf8ToUnicode; cur++} else {copy}` (the game has two copies; the `||` form shares one): 712 -> 645. Left: the loop pointers' bias (game cur base = the name field in loop 1, f1 (+1) in loop 2, score (+0x2c) in loop 3; ours +3 in loop 2), the three CVec2 constant pairs hoisted before loop 1, regalloc. Older note: frame and first loop agree; block layout, spill slots, row-pointer base and template-copy order differ; esc174: Min_114E0 driver stand-in clobbers like the COMDAT original, 756 -> 741)
// Differs: the game's board-row cursor is based on the second flag byte (ecx -> row+1, `[eax-1]` for the used
// flag) and its n/idx spill slots are [esp+0x14]/[esp+0x10] (ours 0x18/0x1c); the name-cell loop falls into the
// text copy where ours lays the Utf8ToUnicode arm first (tried `idx <= n || !used` if/else flip: no change);
// the game loads the record template in a different order and hoists its stack CVec2 pairs before the loop.
// tried: inline_depth(0) (kills RawAt/CVec ctors), extern "C" Min_114E0 forwarder (kept), CVec2 temporaries for
// m_30/m_34 (kept, frame 0x44 now equal), field-wise vs macro template copy.
// Fills the results board's cells: how many rows are still racing (racers not finished, board entries
// not yet done), then for each board row the name cell (column 2), the time / status cell (column 3)
// and the score cell (column 4), each a copy of the record template plus its draw callback.
void __stdcall BoardApply(SBoardFlag flag)
{
    int count = g_raceState.numRacers;
    int n = count;
    for (int i = 0; i < count; i++) {
        if (*((char *)g_raceState.racers[i] + 0x1170))
            n--;
    }
    SBoardEntry *board = (SBoardEntry *)g_onlineBoard;
    for (int r = 0; r < *(int *)(g_fe_56D810 + 8); r++) {
        if (board[r].used && !board[r].f1)
            n--;
    }
    CFeTextRecord (*recs)[5] = (CFeTextRecord (*)[5])g_fe_56C850;
    SBoardEntry *cur = board;
    // w49q: the game keeps the selected colour in XMM0 across the name loop (a local; a global read per row is
    // not hoisted), which needs Utf8ToUnicode to be a plain leaf in the harness (it keeps XMM0).
    const __m128 sel = g_feColourSelected.v;
    for (int idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        UTF16 *name = g_fe_467A28[idx - 1][1];
        if (idx <= n) {
            BOARD_COPY_TEXT(name, g_textBank->strings[0x958 / 4]);
        } else if (cur->used) {
            Utf8ToUnicode(cur->name, name, 0x23);
            cur++;
        } else {
            BOARD_COPY_TEXT(name, g_textBank->strings[0x958 / 4]);
        }
        CFeTextRecord *rec = &recs[idx][2];
        BOARD_COPY_TEMPLATE(rec);
        rec->m_text = (const char *)name;
        SFeStep *step = &g_fe_467760[idx][2];
        step->c = (int)rec;
        rec->m_20.v = sel;
        *(CVec2 *)&rec->m_30 = CVec2(0.0f, 0.5f);
        step->a = (int)DrawFeCellFitA;
    }
    cur = board;
    // (loop 2 and 3 below)
    for (int idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && cur->used) {
            UTF16 *text = g_fe_467A28[idx - 1][2];
            SFeStep *step = &g_fe_467760[idx][3];
            if (!cur->f1) {
                CFeTextRecord *rec = &recs[idx][3];
                BOARD_COPY_TEMPLATE(rec);
                *(CVec2 *)&rec->m_30 = CVec2(0.5f, 0.0f);
                if (cur->f3) {
                    BoardApplyTime(text, cur->time);
                    rec->m_20.v = g_feColourSelected.v;
                    step->a = (int)DrawFeCellFitB;
                    rec->m_text = (const char *)text;
                    step->c = (int)rec;
                } else {
                    if (cur->f2) {
                        BOARD_COPY_TEXT(text, g_textBank->strings[0x2c60 / 4]);
                        rec->m_20.v = g_feCaptionColour[1].v;
                    } else {
                        BOARD_COPY_TEXT(text, g_textBank->strings[0xba8 / 4]);
                        rec->m_20.v = g_feCaptionColour[0].v;
                    }
                    step->a = (int)DrawFeCellFitA;
                    rec->m_text = (const char *)text;
                    step->c = (int)rec;
                }
            } else {
                SBoardIconSlot *icon = &g_fe_56DB60[idx - 1];
                icon->count = Min_114E0(5, cur->count);
                icon->texture = g_fe_4608F4;
                icon->size = CVec2(28.0f, 28.0f);
                icon->colour = g_feColourSelected;
                icon->uv0 = CVec2(0.0f, 0.0f);
                icon->uv1 = CVec2(1.0f, 1.0f);
                icon->pivot = CVec2(0.0f, 0.5f);
                step->c = (int)icon;
                step->a = (int)BoardIconStrip;
            }
            cur++;
        }
    }
    cur = board;
    for (int idx = 1; idx < *(int *)(g_fe_56D810 + 8); idx++) {
        if (idx > n && cur->used) {
            UTF16 *text = g_fe_467A28[idx - 1][3];
            UTF16 *digits = text;
            int score = cur->score;
            if (score < 0) {
                *text = g_minusSign;
                score = -score;
                digits = text + 1;
            }
            BoardApplyDigits(digits, score);
            CFeTextRecord *rec = &recs[idx][4];
            BOARD_COPY_TEMPLATE(rec);
            SFeStep *step = &g_fe_467760[idx][4];
            rec->m_20.v = g_feCaptionColour[0].v;
            rec->m_text = (const char *)text;
            step->a = (int)DrawFeCellFitB;
            step->c = (int)rec;
            cur++;
        }
    }
    if (flag.on)
        g_widgetMgr.m_w49D0.Func_ED6C0();
}

// FUNCTION: 0x0008c670 (NONMATCHING)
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
        CVec2 step = *scale * ctx->pivot;
        CVec2 base = *origin + step;
        CFeSprite spr;
        {
            CVec2 at;
            at = CVec2(base.x + (float)i * ctx->size.x, base.y);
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
