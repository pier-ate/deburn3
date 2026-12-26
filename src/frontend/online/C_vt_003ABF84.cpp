// Online screen C_vt_003ABF84 (config/tu_split.csv tu 251, 0x96B00-0x977D0, .CRT$XCU segment 239:
// headers H1 H2 H3 H5 H4 H6).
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
#include "core/inobject.h"
#include <stdlib.h>
#include <float.h>
#include <stdio.h>
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next
#include "gamemodes/modec.h"                            // g_localPlayerKey
#include "gamemodes/modetext.h"                         // FormatWithText
#include "cg1/wstring.h"                                // IntToWStr, g_minusSign, g_thousandSep
#include "core/textbank.h"
#include "hud/hudwidget.h"                              // SetPromptText
#include "frontend/textpanel.h"                         // C_vt_003AB550::BuildText
#include "frontend/online/onlinescreens.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"

// The file's own constants, in the game's order (row 252 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants252(float r) { return r * krRankTextHeight + r * krPopupHeight + r * krPopupWidth; }

// ---- C_vt_003AC084.cpp before the merge (tools/filemerge.py) ----
// The online screens' shared per-frame update (0x8A730: this=EAX, the active player's input record
// in EDI) and the title text box.
struct COnlinePlayerInput;
#define g_onlinePlayers IN_OBJECT(g_game, 0x7584, COnlinePlayerInput (*)[])  // 0x004AE724, stride 0x188
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);   // 0x8A730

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
    g_widgetMgr.m_w0D08.SetText(title, 1, 0, 140.0f);   // the title's width (0x395D54, C_vt_003AB578.cpp's constant)
}

// esc682 (esc568 wrapper; tools/hubscan.py depth-4 culprit of WStrFormat 0x1B2FF0's EBX, path Slot0 ->
// UpdateOnlineScreen -> PollCountdown -> FormatTextNumber -> FormatInt). Wrappers at the three lower levels
// (in C_vt_003ABF04) did not give EBX back; only this one at the aligned holder did.
static __forceinline void BoardUpdate(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player)
{
    UpdateOnlineScreen(screen, player);
}

// FUNCTION: 0x00096a90
// The `and esp,-8` provider frame needs 4 W: its own deleted CVec2, aligned-mode 0x8A730 and 0xCAD00,
// and the inlined title helper's deleted CVec2.
// Slot 0 of the leaderboard screen: updates the screen, then re-sets the title text when the
// game mode's title (mode slot 17) changes.
void COnlineScreen3ABF84::Slot0()
{
    CONV_ALIGN_OBJ();
    if (g_feFade.m_phase == 5) {
        COnlinePlayerInput *player = (COnlinePlayerInput *)((char *)g_onlinePlayers + g_onlineActivePlayer * 0x188);
        BoardUpdate(this, player);
        if (g_game.current && g_game.current->mode) {
            CB3GameMode *mode = g_game.current->mode;
            int title = ((CModeTitle *)mode)->GetTitle();
            int *shown = (int *)((char *)this + 0x40);
            if (*shown != title) {
                *shown = title;
                SetTitleText((const unsigned short *)title);
            }
        }
    }
}
// ---- end of it ----

// FUNCTION: 0x00096b00 ?Slot2@COnlineScreen3ABF84@@
void COnlineScreen3ABF84::Slot2(int arg)
{
    ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b30 ?Slot3@COnlineScreen3ABF84@@
void COnlineScreen3ABF84::Slot3(int arg)
{
    ((C_vt_003ABF04 *)this)->C_vt_003ABF04::Slot3(arg);     // 0x8A2F0: a sibling's slot 3 (`this` unused; b4x: was ApplyIncrease, defined nowhere)
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareOnlineRows);
    Refresh();
}

// FUNCTION: 0x00096b60 ?CompareOnlineRows@@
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

// The screen's two helpers (same TU, not decompiled): 0x96BA0 takes the screen on the stack (ret 4);
// 0x96FE0 lays one board row out (row in EAX, mode on the stack, ret 4).
void __stdcall Func_96BA0(COnlineScreen3ABF84 *screen);        // 0x96BA0

extern CFeTextRecord g_fe_56D850;               // 0x0056D850 (template)
extern UTF16 g_fe_467A28[9][5][35];             // 0x00467A28
extern CFeTextRecord g_fe_56C850[9][5];         // 0x0056C850
// The caption uses a cell of the board (q33x: until now two objects of their own, inside the two tables).
#define g_fe_56D250 (g_fe_56C850[6][2])         // 0x0056D250 (the caption's record)
#define g_fe_4682E8 (g_fe_467A28[6][2])         // 0x004682E8 (the caption's text buffer)
struct SFeCellDraw { void *draw; void *xform; CFeTextRecord *record; };
extern struct SFeStep g_fe_467760[][5];  // 0x00467760
#define g_fe_4678E0 IN_OBJECT(g_fe_467760, 0x180, SFeCellDraw *)  // 0x004678E0
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell);                    // 0x1C3DB0 (callback; only its address is stored)
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                         // 0x1C4850 (callback; only its address is stored)

// The board's cell and step tables (same layouts as src/frontend/screens/C_vt_003ABF04.cpp).
// g_fe_467760 0x00467760 (SFeStep[9][5]), g_fe_467980 0x00467980: frontend/online/screens_C_vt_003ABF04.h
extern CFeTextRecord g_fe_56C850[9][5];                         // 0x0056C850
extern char g_fe_467738[16];                                    // 0x00467738
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3A80 (callback; only its address is stored)

// FUNCTION: 0x00096ba0 ?Func_96BA0@@YGXPAVCOnlineScreen3ABF84@@@Z (k2o 19 -> MATCH: the two layouts written out in both arms. History: i9o 42 -> 19:the totals flag read into a local before the four stores. Left: 0.0 in XMM0 before the stores, the flag in CL (ours AL), the colour's register over the row loop. i4o 253 -> 42, 215 = 215 instructions: a `draw` flag set by the cases and tested after the switch gives the shared clear block and the block layout; the template copy is BoardRowText's CopyRowRecord; `size` before `zero` in both panel arms; the colour read before the loop. Left: in the head the game's 0.0 register is live from before the 150.0 store (150/40/140/5 in XMM1), ours loads 5.0 first; zero / five locals, a cell setter and written-out loops tried. Older: w55c (313, unchanged; layout read): the game lays out dispatch, case 0's clear block, the loop latch, the post-loop panel arm A, THEN cases 1-6 (all jumping back into case 1's m_text store) and arm B; ours puts the latch after the cases. Case 0 and case 6's else-arm SHARE one clear block in the game (case 6 jumps to +0x1AE after its own m_text=0 store) and `i` is not constant-folded into it (`imul eax,edx,0x3C`); ours folds i=0 / i=6 into absolute addresses in each copy. tried: `int n = i` copies (copy-propagated, same), a static function for the clear (a call: 337; as __forceinline: 313 again); the template-record copy, hoisted constants, jump table and both panel arms follow the disassembly; differs in: the game keeps the loop increment/test right after case 0's clear block (others jump back to it) where ours puts it last, ebx is also hoisted with template+0x4C (game: only +0x38/+0x3C/+0x40/colour), the early m_49 test uses the zero register of the loop counter (cmp cl,dl), and the mid-function scheduling of the constants/m_49 loads; tried: copy orders (the listed one hoists the closest set), rec reference vs direct array expressions after the copy (direct is right), per-case text locals not tried)
// Lays the board's seven text rows out (a copy of the template record per row, its text id by row, the
// cell and step tables), then places the board's panel (two layouts, by the totals flag) and refreshes it.
void __stdcall Func_96BA0(COnlineScreen3ABF84 *screen)
{
    InitBoardLayout();
    for (int i = 0; i < 7; i++)
        g_fe_467980[i].a = krCellGap;
    *(int *)(g_fe_56D810 + 8) = 7;
    // Both layouts are written out in full: the compiler moves the equal stores above the test, behind the
    // shared 0.0 it has already loaded there (k2o: 19 -> 0).
    CVec4 colour;
    bool flag;
    if (screen->m_49) {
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
        // The template copy of BoardRowText's CopyRowRecord (0x8B440, C_vt_003ABF04.cpp): the CVec2 pairs as dwords.
        CFeTextRecord &rec = g_fe_56C850[i][0];
        const CFeTextRecord &tmpl = g_fe_56D850;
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
            if (screen->m_48) {
                g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[0x2ef];
            } else {
                g_fe_56C850[i][0].m_text = 0;
                draw = false;
            }
            break;
        }
        if (draw) {
            CVec2 centre(0.0f, 0.5f);
            *(int *)&g_fe_56C850[i][0].m_30 = *(const int *)&centre.x;
            *(int *)&g_fe_56C850[i][0].m_34 = *(const int *)&centre.y;
            g_fe_56C850[i][0].m_20 = colour;
            *(float *)&g_fe_56C850[i][0].m_40 = 20.0f;
            g_fe_467760[i][0].a = (int)DrawFeCellFitA;
            g_fe_467760[i][0].b = (int)FeDrawCellTextA;
            g_fe_467760[i][0].c = (int)&rec;
        } else {
            g_fe_467760[i][0].a = 0;
            g_fe_467760[i][0].b = 0;
            g_fe_467760[i][0].c = 0;
        }
    }
    if (screen->m_49) {
        float v1 = krBoardX, v2 = krBoardStartY, v3 = krRankPanelSizeXInPixels, v4 = krPlayerTableRise;
        *(CVec2 *)((char *)screen + 0x08) = CVec2(v1, v2);
        *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
        *(CVec2 *)((char *)screen + 0x18) = CVec2(v3, v4);
        CVec2 size(v3, v4);
        CVec2 zero(0.0f, 0.0f);
        CVec2 anchor(v1, v2);
        g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, 0, &zero, flag, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_w49D0.Func_ED6C0();
    } else {
        float v1 = krRankStatsX, v2 = krStatsTopY, v3 = krTotalsPanelWidthInPixels, v4 = krStatsHeight;
        *(CVec2 *)((char *)screen + 0x08) = CVec2(v1, v2);
        *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
        *(CVec2 *)((char *)screen + 0x18) = CVec2(v3, v4);
        CVec2 size(v3, v4);
        CVec2 zero(0.0f, 0.0f);
        CVec2 anchor(v1, v2);
        g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, 0, &zero, flag, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_w49D0.Func_ED6C0();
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
    *(int *)&s.m_10 = *(const int *)&t.m_10;        // the game copies these as dwords (mov edx,[..]), m_20 as a float
    *(int *)&s.m_14 = *(const int *)&t.m_14;
    *(int *)&s.m_18 = *(const int *)&t.m_18;
    *(int *)&s.m_1c = *(const int *)&t.m_1c;
    s.m_20 = t.m_20;
    *(int *)&s.m_24 = *(const int *)&t.m_24;
    s.text = t.text;
    *(int *)&s.m_2c = *(const int *)&t.m_2c;
    *(int *)&s.m_30 = *(const int *)&t.m_30;
}

// i6o: the copy goes through its own references, the fields set afterwards through the full table path. One
// reference for both let VC drop the template's m_10 / m_20 / text stores, which the game keeps.
static __forceinline void FillBoardStyle(int column, const UTF16 *text, float size)
{
    CopyBoardStyle(g_fe_56D6B0[column], *(const SBoardStyle *)&g_fe_56D660);
    CVec2 centre(1.0f, 0.5f);
    *(int *)&g_fe_56D6B0[column].m_10 = *(const int *)&centre.x;
    *(int *)&g_fe_56D6B0[column].m_14 = *(const int *)&centre.y;
    g_fe_56D6B0[column].m_20 = size;
    g_fe_56D6B0[column].text = text;
}

static __forceinline void CopyBoardRecord(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    rec.m_00 = tmpl.m_00;
    *(int *)&rec.m_10 = *(const int *)&tmpl.m_10;
    *(int *)&rec.m_14 = *(const int *)&tmpl.m_14;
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

// esc600: IntToWStr written in an inline candidate. Func_96FE0 and Refresh 0x97520 realign (CVec2 locals) and
// each called IntToWStr directly, which took its dst out of EAX for the whole program (sublink string_001 + this
// TU: both calls must go through the helper; the game keeps EAX). Same rule as worldtime's RaceMsgDigits (esc598).
static __forceinline void BoardDigits(UTF16 *p, unsigned n, UTF16 sep)
{
    IntToWStr(p, n, 0, sep);
}

// One signed number cell (cases 1, 2, 4 of Func_96FE0 each expand it; VC merges the tails afterwards).
static __forceinline void BoardNumber(UTF16 *dst, int value)
{
    if (value < 0) {
        value = -value;         // before the store: the game's `neg` fills the load-use gap (esc281)
        *dst = g_minusSign;
        dst++;
    }
    BoardDigits(dst, value, g_thousandSep);
}

// FUNCTION: 0x00096fe0 ?Func_96FE0@@YGXHH@Z (i6o MATCH 389 -> 0: template copies in helpers with their own references, everything after them through the full table paths, the text copy as an inline, no pin on `column`; needs CFeTextRecord::operator= 0x75950 to be a COMDAT (the game keeps &rec in a stack slot over that call although it is in EAX all the time))
// w55c: BoardNumber expanded per case 1/2/4, so VC cross-jumps the tail after jump-threading.
// Lays out column `column` of the board for seven rows: the player's name (a prompt-styled cell), then
// the numbers (kills, ..., score) as fit-to-cell text records. An unused entry gets the placeholder text
// (row 0) or an empty record.
void __stdcall Func_96FE0(int row, int column)
{
    // w55c: every field is read as g_onlineBoard[row].f (the game's `[edi+disp]` off one row offset); a hoisted
    // row reference / pointer local made the base a pointer register (492 -> 397 with the BoardNumber copies).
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
                g_fe_56C850[j][column].m_20 = g_feFade.m_caption;
                CVec2 centre(1.0f, 0.5f);
                *(int *)&g_fe_56C850[j][column].m_30 = *(const int *)&centre.x;
                *(int *)&g_fe_56C850[j][column].m_34 = *(const int *)&centre.y;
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

// esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): the aligned Refresh
// called FormatWithText 0x2C080 directly.
static __forceinline void BoardNameText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// m1l 9 -> 0: the source was right (it matched in the whole-program link); the driver's SetPromptText 0x5AA60 stand-in was not
// (now harness/common/setprompttext_real.h). The forms listed below were tried against the wrong stand-in.
// FUNCTION: 0x00097520 ?Refresh@COnlineScreen3ABF84@@QAEXXZ (MATCH, m1l. History: esc275: the prompt block is
// C_vt_003AB550::BuildText's a10 arm (textpanel.h, same code, still 9; the link-only dead-arm callees are in
// harness/.../C_vt_003ABF84.textpanel.cpp); tried esc275 (9 or worse): pos as two field stores, flags before
// pivot (16), layer local (15), sprite through the member (9), pos before pivot (22), pivot/pos at the arm top
// (62), nested pos scope (9), height local passed as a8 (9); esc252 15 -> 9 (ddc's form): the name and the pivot/pos/sprite statements each in their own block (only the two blocks together; the name block alone stays 15); left: the game pushes Alloc's root between the pos.x load and its store, ours after the store; `int root` before pos no change; esc122 tried (all 15 or worse): CONV_ALIGN_OBJ at the top / in either arm / at the end, COnlineName temporary for the name, name in a block, `rec.m_20.v = ..v`, CONV_ALIGN16_OBJ before centre, a CVec4 colour local (113-118); esc116 94 -> 15: the text record's m_40 is copied as a float (game movss) and the copy is written in the game's store order; left: the game leaves the frame's lowest 8 bytes (q+8) unused and puts centre/name at q+0x10 sharing pivot's slot (ours q+8), and pushes Alloc's root before the pos stores; tried esc116: name in its own scope, pivot/pos declared first (69), centre at arm/function top (78), root before/between pivot and pos (15), pos after the widget flags (22), a dead CVec2 local (15); earlier: pointer loops with int-cast compares, int-typed copies of +0x10..+0x1C, if/else for the m_49 search; esc325: pos.x read from the .rdata pool object g_k396EB0 (the game's 320 is 0x396EB0): 9, same)
// w54a: pos/pivot as expression temporaries (a forceinline wrapper taking `const CVec2 &`, called with
// CVec2(320, 340) / CVec2(0.5, 0.5)): 9, same rows (the push of Alloc's root stays one slot late).
// f38u: a TU-local copy of BuildText's prompt arm gives the same 9, also with the flags through a nested inline,
// root read first, pos / pivot through a SetVec2(CVec2 &, x, y) inline, a `layer` local after root, root read
// in the caller above the vectors; worse: flags in the caller 16, layer local first 15, root inline in the
// Alloc call or passed from the caller 28, the vectors inside the helper 16 / after the Alloc 56.
// Lays the sorted table out: the local player's row is shown first, and with the totals flag the
// caption gets the sum of the first two scores, otherwise the first two players' names.
void COnlineScreen3ABF84::Refresh()
{
    if (g_widgetMgr.m_w49D0.m_active) {
        g_widgetMgr.m_w49D0.Func_ED140();
        Func_96BA0(this);
    }
    int me;
    if (m_49) {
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
    Func_96FE0(me, 1);
    if (!m_49)
        goto done;
    Func_96FE0(1, 3);
    if (m_48) {
        int total = 0;
        for (const SOnlineBoardRow *r = g_onlineBoard; (int)&r->m_score < (int)&g_onlineBoard[2].m_score; r++) {
            if (r->m_used)
                total += r->m_score;
        }
        UTF16 *dst = g_fe_4682E8;
        if (total < 0) {
            g_fe_4682E8[0] = g_minusSign;
            total = -total;
            dst = g_fe_4682E8 + 1;
        }
        BoardDigits(dst, total, g_thousandSep);
        CFeTextRecord &rec = g_fe_56D250;
        const CFeTextRecord &tmpl = g_fe_56D850;
        // m_40 is copied as a float (movss) in the game; the store order is the game's.
        rec.m_00 = tmpl.m_00;
        *(int *)&rec.m_10 = *(const int *)&tmpl.m_10;
        *(float *)&rec.m_40 = *(const float *)&tmpl.m_40;
        *(int *)&rec.m_14 = *(const int *)&tmpl.m_14;
        *(int *)&rec.m_18 = *(const int *)&tmpl.m_18;
        *(int *)&rec.m_1c = *(const int *)&tmpl.m_1c;
        CVec2 centre(0.0f, 0.5f);
        rec.m_38 = tmpl.m_38;
        rec.m_3c = tmpl.m_3c;
        rec.m_44 = tmpl.m_44;
        rec.m_4c = tmpl.m_4c;
        rec.m_text = (const char *)g_fe_4682E8;
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        rec.m_20 = g_feFade.m_caption;
        g_fe_4678E0.draw = (void *)DrawFeCellTextXformA;
        g_fe_4678E0.record = &rec;
        g_fe_4678E0.xform = (void *)FeDrawCellTextA;
    } else if (g_onlineBoard[0].m_used && g_onlineBoard[1].m_used) {
        unsigned short *text = g_feFade.m_strings.m_next;
        const CPlayerKey *key = g_onlineBoard[0].m_player;
        g_feFade.m_strings.m_next += 0x40;
        {
            CUtf8Text name = { (const char *)key };
            BoardNameText(name, text, g_textBank->strings[0x2F0]);
        }
        {
            // esc275: the game's code is BuildText's prompt-text arm (mode false, a10 set), as the other
            // online screens expand it; a8/a9 are unused on that arm.
            CVec2 pivot(0.5f, 0.5f);
            CVec2 pos(320.0f, krFooterTextTop);
            g_widgetMgr.m_w4A30.BuildText(false, &pos, &pivot, text, krStatsTextHeight, 0.0f, 0, 1);
        }
    }
done:
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// (q33x: the leaderboard's cells and rows, from core/zerodata.cpp, screens_026.cpp, C_vt_003ABF04.cpp and C_vt_003ABEA4.cpp. g_fe_4682E8 was a
// second name for the inside of g_fe_467A28.)
SFeCell g_fe_467980[14];                                 // 0x00467980
UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
extern char g_fe_468678[];
char g_fe_468678[72];                                    // 0x00468678
SOnlineBoardRow g_onlineBoard[8];                        // 0x004686C0
// ==== end of data ====
