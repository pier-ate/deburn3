// C_vt_003ABEA4: the game's source file of row 237 of config/xcu/header_profiles.csv. Part of screens_026.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"            // g_k3A7950 g_k3A1234
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screens_026.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/C_vt_003AB500.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "frontend/loadscreen.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/felist.h"
#include "frontend/online/onlinefe.h"
#include <stdlib.h>
#include <stdio.h>
#include <float.h>
#include "frontend/fetextrecord.h"
#include "frontend/fetext.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"

// The file's own constants, in the game's order (row 237 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krRankTextHeight   = 35.0f;
const float krHeadingGap       = 13.0f;
const float krFirstColumnWidth = 40.0f;
extern const int kBoardHeadingTexts[4] = { 0x246, 0x247, 0x248, 0x249 };   // 0x00392114
extern const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };   // 0x00392124
extern const char g_cpuNames[5][10] = { { "CPU 1" }, { "CPU 2" }, { "CPU 3" }, { "CPU 4" }, { "CPU 5" } };   // 0x0039213C read by C_vt_003AC150.cpp

// One object of two compiler numbers stands here in the game (ownconsts.py: hidden objects); a zero vector leaves nothing in .data. Its name is a guess.
const CVec2 kBoardPivot(0.0f, 0.0f);
extern const float krBoardAnchorX = krMenuRightMargin;                  // 0x0056C5C4 30
extern const float krBoardTop = krListTop + 10.0f;                      // 0x0056C59C 95
extern const float krPanelSpan = krMenuPageRightEdge - krMenuRightMargin; // 0x0056C570 580
extern const float krTableHeight = (krListBottom - krListTop) - 20.0f;  // 0x0056C5BC 305

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants237(float r) { return r * krWorstLapTime + r * krRankTextHeight + r * krHeadingGap + r * krFirstColumnWidth + r * krPopupWidth; }

// 0x8A730 (this=EAX, player=EDI): the online screens' shared per-frame update (C_vt_003AC084.cpp).
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);
#include "frontend/C_vt_003ABEE4.h"     // FormatTextArgs
#include "frontend/feheap.h"            // g_feHeapLayers
#include "game/racers.h"                // g_raceState

// 0x89330 (screen on the stack, ret 4, `and esp,-16` frame; same TU, not decompiled yet): sets up the
// leaderboard screen's widgets.
void __stdcall Func_89330(C_vt_003ABEA4 *screen);

// One row of g_onlineBoard as the reset below writes it (SOnlineBoardRow keeps the rest as padding).
struct SBoardRowReset
{
    char  m_used, m_b1, m_b2, m_b3;     // +0x00
    int   m_04;
    float m_08, m_0C;
    int   m_10, m_14;
    int   m_18, m_1C, m_20, m_24;
    char  m_28, m_29, m_2A, m_2B;
    int   m_score, m_30, m_34;
};

// The game's `and esp,-16` frame of 0x88890 without a dead CVec4 written in the body itself: in the body it
// made Func_88890 an __m128 holder in the whole program (esc591/esc593); a call-free forceinline helper keeps
// the realigned frame.
static __forceinline void BoardAlign16()
{
    CVec4 conv16;
    (void)conv16;
}

// The board's cell tables (same layouts as src/frontend/online/C_vt_003ABF84.cpp).
// SFeStep / g_fe_467760 0x00467760: frontend/online/screens_C_vt_003ABF04.h (esc491: was a local SFeStep026)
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
    rec.m_20 = tmpl.m_20;
    *(CVec2 *)&rec.m_30 = *(const CVec2 *)&tmpl.m_30;
    *(float *)&rec.m_40 = *(const float *)&tmpl.m_40;
    *(CVec2 *)&rec.m_38 = *(const CVec2 *)&tmpl.m_38;
    rec.m_44 = tmpl.m_44;
    rec.m_text = tmpl.m_text;
    rec.m_4c = tmpl.m_4c;
}

// esc44 wrapper (esc73): Slot2's own CVec2 locals limited FormatTime 0x63FD0 -> FormatArgs 0x641C0 to two
// EAX/ECX/EDX params in the whole program (R11; the game's FormatArgs takes a, b, c in EAX, ECX, EDX).
static __forceinline void BoardFormatTime(UTF16 *out, float seconds)
{
    FormatTime(out, seconds);
}

// esc600: the same for IntToWStr: Slot2's direct call took its dst out of EAX for the whole program (sublink
// string_001 + this TU; the game keeps EAX). Harness scores unchanged.
static __forceinline void BoardSignedDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}

// Layout constants of the leaderboard (the cell widths/heights are game data at 0x3EAFF4, the four
// screen-rect floats are file-statics of this TU's data).
extern float g_boardCellSizes[9];  // 0x003EAFF4 (b6x: a table of its own, not g_fe_3EAFEC's [2]-[10])
struct SFeCell026 { float a; float b; bool c; };                // 12 bytes
extern SFeCell026 g_fe_467980[14];                              // 0x00467980
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3750 (callback; only its address is stored)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                          // 0x1C4750 (callback; only its address is stored)
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                                         // 0x1C4850 (callback; only its address is stored)

// The record copy without the dead 16-byte object of CopyCellRecord (this function's `and esp,-16`
// comes from its callees, and the extra object costs a 0x10 frame).
static __forceinline void CopyCellRecordNA(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    CONV_ALIGN16_OBJ();
    rec.m_00 = tmpl.m_00;                   // operator=, not .v (h1l: decides the order of the held template stores)
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
    *(int *)&rec.m_18 = *(const int *)&tmpl.m_18;
    *(int *)&rec.m_1c = *(const int *)&tmpl.m_1c;
    rec.m_20 = tmpl.m_20;
    *(int *)&rec.m_30 = *(const int *)&tmpl.m_30;
    *(int *)&rec.m_34 = *(const int *)&tmpl.m_34;
    rec.m_38 = tmpl.m_38;
    rec.m_3c = tmpl.m_3c;
    *(float *)&rec.m_40 = *(const float *)&tmpl.m_40;
    rec.m_44 = tmpl.m_44;
    rec.m_text = tmpl.m_text;
    rec.m_4c = tmpl.m_4c;
}
#include "core/startvalue.h"
extern float g_boardCellSizes[9];
extern UTF16 g_fe_467A28[9][5][35];
SOnlineBoardRow g_onlineBoard[8];                        // 0x004686C0

// FUNCTION: 0x00088890
// Opens a leaderboard screen with the widget mask `mask`: clears the eight board rows, shows the
// title text and starts the fade (Open 0x89FE0, then Func_89330 lays the screen out).
bool __stdcall Func_88890(int mask, C_vt_003ABEA4 *screen)
{
    BoardAlign16();
    reinterpret_cast<COnlineScreen3ABF84 *>(screen)->Open(mask);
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
        r.m_34 = 0;
    }
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0x904 / 4]);
    g_widgetMgr.m_w0A7C.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    // esc112: the layer numbers are separate member reads, +1 first; the stores in Open's order (m_64 after m_style).
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    Func_89330(screen);
    return true;
}

// FUNCTION: 0x00088cc0
// Slot 0 of the online list screens (shared by C_vt_003ABEA4 and C_vt_003ABF04).
void C_vt_003ABEA4::Slot0()
{
    if (g_feFade.m_phase == 5)
        UpdateOnlineScreen(reinterpret_cast<COnlineScreen3ABF84 *>(this), &g_onlinePlayers[g_onlineActivePlayer]);
}

// FUNCTION: 0x00088cf0 ?Slot2@C_vt_003ABEA4@@UAEXH@Z
// (i2d 26 -> MATCH: the name cell's colour set in every arm, chosen by the name (r.m_34), so loop 1's row pointer is based at +0x34. h13d 43 -> 26:the score's sign test reads the member again, which bases loop 4's row pointer at +0x10 as in the game. Left: loop 1 walks row+0, the game row+0x34 (the name, read once: a helper by value / reference, a pointer to it, a second named read 26; the row through g_onlineBoard[row] 77). h11d 490 -> 43 (behaviour fix: the TEMPLATE takes colour and text before the copy, and the (0.5, 0.5) pivot only in the first time column; the draft copied first and set the pivot in all three number columns); CopyBoardCell in CVec2 pairs; cells through the global path. Left: loops 1 and 4 walk row+0, the game row+0x34 / +0x10. Older: w52d 496, no gain: tried and reverted (score identical, IV base still row+0 in loop 1 where the game's is row+0x34 = m_player; loops 2-4 already match theirs row+0xC/+8/+0x10 = the member read twice): a `player` local / pointer-to-member / raw-cast read of r.m_player before or inside the used test; BoardNumberCell taking centre as two floats (the Start/7C210 scalar lever) -> identical. w49q 513 -> 496: BoardNumberCell stores the template's centre/colour/text before the record's own fields (the game interleaves tmpl.m_30, rec.m_20, rec.m_30, tmpl.m_34, ...). Tried, no gain: CVec2 pair copies in CopyCellRecord (568: paired `ld,ld` loads like the game but a worse schedule overall), one function-scope `int j` for the four column loops (517: moved cur to 0x1c, idx still highest), the game's exact interleave order (499). Same findings as BoardApply 0x8BFF0: the game bases the board-row pointer on the 2nd member (+0x34 / +0xC / +8) and slot order is idx < cur. Older: frame size 0x44 now equal, call sequence/set-up equal; ~330 of ~830 diff lines: the game walks the board rows through &row.m_player (cl,[eax-0x34]) with the loop counter/pointer in [esp+0x10]/[esp+0x14] and stores 0.0/0.5 centre once before loop A, hoists g_feFade.m_selected into XMM0 and schedules the template-record copy loads differently; ours indexes rows from the row base and spills the counters elsewhere; tried: shared BoardNumberCell helper with centre local per loop vs by reference, CVec4 operator= vs .v copies (the =-temporary cost the 0x10 frame), CONV_ALIGN16_OBJ in the call-free copy helper (needed for and esp,-16 once .v copies are used), template stores before vs after the record copy (after: frame matched), centre hoisted above loop A; esc281: `value = -value` before the minus-sign store, 536 -> 530)
// w59d (496 unchanged): the loop's IV base is the member with the MOST references counted before dead-code removal / CSE, ties
// to the first: a probe reading r.m_player twice (second read stored to a global, 508, +4 insns) gives base row+0x34 = the game's
// `mov cl,[eax-0x34]`; a dead second read (`(void)`) or the SBoardRowReset overlay (m_34) changes nothing. Fixing the base alone
// gains ~0 (the probe's 12 extra points are its own store), so the 168 `moved` rows (template-copy schedule) are not that.
// The rec array's own IV base is row+0x18 in the game (esi = 0x56CA48 = [1][1] + 0x18), ours +0x14; reordering the
// CopyCellRecord int stores (m_18 first) does not move it. Slot 2 of the online list screens (C_vt_003ABEA4): applies the change, re-sorts the eight records and
// lays the four columns of the board out: names, two times (or --) and the scores.
void C_vt_003ABEA4::Slot2(int arg)
{
    ((COnlineScreen3ABF84 *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), (int (__cdecl *)(const void *, const void *))CompareSortRecords);
    bool skip;
    if (g_widgetMgr.m_w49D0.m_active) {
        g_widgetMgr.m_w49D0.Func_ED140();
        Func_89330(this);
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
            _snprintf(buf, 0x23, "%s", (const char *)r.m_34);
            Utf8ToUnicode(buf, text, 0x23);
            // i2d: named and unnamed rows get the same colour, one store per arm (merged by the compiler). The
            // game walks this loop from &row.m_34, so its source reads the member a second time in this arm.
            if (r.m_34)
                g_fe_56D850.m_20 = g_feFade.m_selected;
            else
                g_fe_56D850.m_20 = g_feFade.m_selected;
        } else {
            CopyCellText(text, g_textBank->strings[0x256]);
            g_fe_56D850.m_20 = g_feFade.m_selected;
        }
        g_fe_56D850.m_text = (const char *)text;
        CopyBoardCell(g_fe_56C850[j][1], g_fe_56D850);
        *(CVec2 *)&g_fe_56C850[j][1].m_30 = CVec2(0.0f, 0.5f);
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
            g_fe_56D850.m_20 = g_feFade.m_caption;
            *(CVec2 *)&g_fe_56D850.m_30 = CVec2(0.5f, 0.5f);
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
            g_fe_56D850.m_20 = g_feFade.m_caption;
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
            if (r.m_10 < 0) {           // the member again: the row pointer's base is then the score, as in the game
                value = -value;         // before the store: the game's `neg` fills the load-use gap (esc281)
                *text = g_minusSign;
                dst = text + 1;
            }
            BoardSignedDigits(dst, value);
            g_fe_56D850.m_20 = g_feFade.m_caption;
            g_fe_56D850.m_text = (const char *)text;
            CFeTextRecord &rec = g_fe_56C850[j][4];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][4].a = (int)DrawFeCellFitA;
            g_fe_467760[j][4].c = (int)&rec;
        }
    }
    if (!skip)
        g_widgetMgr.m_w49D0.Func_ED6C0();
}

// FUNCTION: 0x000892f0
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

// FUNCTION: 0x00089330 ?Func_89330@@YGXPAVC_vt_003ABEA4@@@Z (h2l MATCH 6 -> 0: Func_ECB60 declared (c, b, a, d, flag, e, f), so `a` is evaluated before the size's address. h1l 119 -> 6: a plain for loop over the rows with full member paths, CVec4 operator= in the record copy, m_18 / m_1c as ints. SUPERSEDED history: f43d 130 -> 119: the rank loop's bases are the game's now: CopyCellRecordNA copies m_10 / m_18 as CVec2 pairs (record base row + 0x18, f42h's rule), `step->c = (int)row` is the LAST step store in the source (base step->c; the store is still emitted before a / b), and the ids are walked by a pointer stepped as the body's last statement (the game's `mov edx,[esp+0x18]; add edx,4; mov [esp+0x18],edx`; `*id++` in the index 123, `id++` after the m_30 store 127); tried and worse: `(int)g_fe_56C850[i]` for c (125), the template's m_40 copied last (208), f43b's sweep best `step->b` above the colour store (127 on the old body); left: the register-held template stores m_00 / m_18 / m_10 / m_20 sit right after the m_1c store in the game, ours behind the whole EDI chain with m_00 through the `lea edx` row pointer; the count in EDX (ours EAX). w49q 353 -> 130: (1) the header blocks store `rec.m_text = strings[..]` BEFORE the centre ints m_30/m_34 and test `rec.m_text` afterwards: the game reloads the text from memory after the two intervening stores (353 -> 142); (2) the rank rows indexed (`g_fe_56C850[i][0]`, `kBoardRankIds[i - 1]`, do-while on the separate counter n) instead of walked row/step/id pointers: stores to indexed globals keep the template loads in registers (142 -> 136); (3) the three Func_ECB60 CVec2 locals declared size, zero2, anchor (emit order is the reverse of declaration; 136 -> 130). Left: the loop's pointer bases (game row+0x18 / step->c, ours row+0x14 / step->b) and the register/schedule of the loop's template loads (game reloads edi/ebx at the back edge), a=EAX/b=ECX swapped at the ECB60 call. Older: esc474 401 -> 353: the tail's screen-rect/ECB60 locals in their own block (frame 0x24 now equal: function-scope locals never share slots with the loop's), the template's m_40 copied as a float (the game's `movss xmm3,[0x56d890]`, kept in XMM3 across all four copies; the header's int m_40 is right for operator= 0x75950); fieldcheck's [eax+8] vs [eax+0xc] at +0x4b1 is NOT a wrong field: the game's loop pointer is row+0x18, ours row+0x14, every offset is shifted by 4 (m_20 both); ALIGN_NEED in the three callee stand-ins changed nothing (the function is entered aligned, so the provider rule does not apply; the dead CONV_ALIGN16_OBJ stays); left: which template fields are held in registers (game esi/edi/ebx = +0x10/+0x14/+0x18 and ecx = +0x38, ours +0x10/+0x14/+0x1c/+0x38) and the copy schedule; earlier notes: ops and call sequence follow the disassembly, `and esp,-16` realign and rolled loop equal; was frame 0x34 vs the game's 0x24, and the template-record copy is scheduled differently (the game hoists the template loads into esi/edi/ebx/ecx/xmm2/xmm3/edx once and interleaves the cell-constant stores with them); tried: CopyCellRecord with and without CONV_ALIGN16_OBJ (without it the `and esp` is lost), counted for-loop (unrolled x4) vs do-while over row/step pointers)
// Lays the leaderboard screen's widgets out: the cell sizes, the header row (four prompts, the
// rank labels in column 0 of the rows below) and the panel (Func_ECB60 + Func_ED6C0).
void __stdcall Func_89330(C_vt_003ABEA4 *screen)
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
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        rec.m_text = 0;
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][2];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x247];
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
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
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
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
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][4].a = (int)DrawFeCellFitB;
            g_fe_467760[0][4].c = (int)&rec;
            g_fe_467760[0][4].b = (int)FeDrawCellText;
        }
    }
    // Rows indexed with full member paths: a row or step local moves the loop's pointer bases (h1l).
    for (int i = 1; i < *(int *)(g_fe_56D810 + 8); i++) {
        CopyCellRecordNA(g_fe_56C850[i][0], g_fe_56D850);
        g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[kBoardRankIds[i - 1]];
        *(CVec2 *)&g_fe_56C850[i][0].m_30 = CVec2(0.0f, 0.0f);
        *(float *)&g_fe_56C850[i][0].m_40 = 35.0f;
        g_fe_56C850[i][0].m_20 = g_feFade.m_caption;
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
        g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, 0, &zero2, false, g_fe_56D810, g_fe_467738);
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
}
