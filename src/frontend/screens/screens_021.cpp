// Front-end screens TU (config/tu_split.csv tu 223, 0x817D0-0x828F0): the goal list screen
// C_vt_003ABEB4 and its text helpers, and the goal group screen C_vt_003AC004.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "gamemodes/racestats.h"
extern int g_language;               // 0x0045B9BC (audio/musicplayerdata.h pulls in <xtl.h>)
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CExtrasSlide
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "core/conv.h"
extern int g_feArrowsEnabled;           // 0x004A1D70 (widgets_009)

// FUNCTION: 0x000817d0
void FormatCountText(UTF16 *dst, int value)
{
    FormatInt(&value, dst, g_textBank->strings[0x3B4]);
}

// FUNCTION: 0x00081800
// Writes a distance in metres as "<number> <unit>": feet for languages 0 and 1, metres otherwise.
void FormatDistanceText(UTF16 *dst, float metres)
{
    int lang = g_language;
    float dist;
    int textId;
    if (lang == 0 || lang == 1) {
        dist = metres * 3.28084f;
        textId = 0x7D7;
    } else {
        dist = metres;
        textId = 0x7D6;
    }
    const UTF16 *unit = g_textBank->strings[textId];
    UTF16 *p = dst;
    if (dist < 0.0f) {
        dist = 0.0f - dist;
        *p++ = g_minusSign;
    }
    int n = (int)dist;
    if (n < 0) {
        n = -n;
        *p++ = g_minusSign;
    }
    IntToWStr(p, n, 0, g_thousandSep);
    if (lang >= 3 && lang <= 5) {
        UTF16 space[2] = { 0x20, 0 };
        WStrCat(dst, space);
    }
    WStrCpy(dst + WStrLen(dst), unit);
}

// FUNCTION: 0x000818f0
// Shows the goal list screen: becomes the current screen and builds the widgets.
bool C_vt_003ABEB4::Show()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x103, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0x1B5]);
    *(int *)&m_data[0x71C] = 0;
    Func_82010();
    return true;
}

// esc73: the goal list's three realigning functions (Slot0, Func_82010, RefreshGoalTexts) each held an aligned
// object in their own body, which took WStrFormat 0x1B2FF0's EBX param (arg4) away in the whole program through
// RefreshGoalTexts -> FormatGoalText -> FormatCountText -> FormatInt 0x589E0. The game realigns all three and keeps
// EBX: its aligned objects sit in inlined helpers (SetArrows' end cases), so the objects moved there.
// SetArrows(1) / SetArrows(2) of CB3TableComponent (widgets_009.cpp), inlined in Slot0 in the game.
static __forceinline void GoalArrowsLast()
{
    CVec4 on;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f; dim.y = 1.0f; dim.z = 1.0f; dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        g_widgetMgr.m_w49D0.m_arrow0->colour = on;
        g_widgetMgr.m_w49D0.m_arrow1->colour = dim;
    }
}

static __forceinline void GoalArrowsFirst()
{
    CVec4 on;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f; dim.y = 1.0f; dim.z = 1.0f; dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        g_widgetMgr.m_w49D0.m_arrow0->colour = dim;
        g_widgetMgr.m_w49D0.m_arrow1->colour = on;
    }
}

// esc44 wrapper for the draft Func_82010 (its CVec2 layout locals are in its own body).
static __forceinline void RefreshGoalTextsW(C_vt_003ABEB4 *screen)
{
    RefreshGoalTexts(screen);
}

// FUNCTION: 0x000819a0 ?Slot0@C_vt_003ABEB4@@
// Per-frame input of the goal list screen: back leaves the screen, up/down scroll the list (first visible row
// 0..25) and the two scroll arrows dim at either end. SetArrows' two end cases are inlined here.
void C_vt_003ABEB4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (g_game.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        PlayFeStartSound();
        return;
    }
    int *firstRow = (int *)&m_data[0x71C];
    if (g_game.input.MenuUp(0)) {
        if (*firstRow > 0) {
            --*firstRow;
            RefreshGoalTexts(this);
            g_sfx.Func_141400();
        }
    } else if (g_game.input.MenuDown(0)) {
        if (*firstRow < 25) {
            ++*firstRow;
            RefreshGoalTexts(this);
            g_sfx.Func_141400();
        }
    }
    int row = *firstRow;
    if (row > 0) {
        if (row < 25) {
            g_widgetMgr.m_w49D0.SetArrows(0);
        } else {
            GoalArrowsLast();
        }
    } else if (row < 25) {
        GoalArrowsFirst();
    }
}

#include "game/savegame.h"
// Goal list value sources (profile block 0x44CB20 and its derived counters; placeholder names).
extern int    g_44D14C;                 // 0x0044D14C (profile_001.cpp)
extern int    g_profileScore, g_44D15C, g_44D160, g_44D168, g_profileCompletion, g_44D1BC, g_44D1C0;
extern float  g_44D134, g_44D13C;       // best distances (metres)
extern int    g_numCarsUnlocked;        // 0x0044D154
extern int    g_numGoalsDone;           // 0x0044D158
extern int    g_numGoalsDoneB;          // 0x0044D148
extern int    g_goalExtraCount;         // 0x0044D23C
extern const int g_carTextIds[];        // 0x0039FFB8
struct CSettingCell { int a, b, c, d, e; };
extern CSettingCell g_settingsCol0[3];  // 0x0044D170 (C_vt_003AB5C8.cpp)
CgsID ProfileCar();                     // 0x0001BD10
CgsID SelectedTrackA();                 // 0x0001BA90
CgsID SelectedTrackB();                 // 0x0001BB80
CgsID CarAOf(const SProfileRecord *r);  // 0x0001BAB0 (record=EAX)
CgsID CarBOf(const SProfileRecord *r);  // 0x0001BBA0 (record=EAX)
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "frontend/C_vt_003ABEE4.h"
#include "core/assign.h"

// A macro (historical: an inline_depth(0) region around WStrCpy would have kept a helper out of line; esc41 dropped that region).
#define FormatSigned(out_, value_)                                                      do {                                                                                    UTF16 *o_ = (out_);                                                                 int    v_ = (value_);                                                               if (v_ < 0) {                                                                           v_ = -v_;                                                                           *o_++ = g_minusSign;                                                                    }                                                                                   IntToWStr(o_, v_, 1, g_thousandSep);                                            } while (0)

// The game calls the plain WStrCopy (0x1B2DF0, R6e) out of line here (esc41: was inline_depth(0) around WStrCpy).
// f12d (106, no change kept): the game calls FindCarIndex TWICE: 0x81DCE in case 19 (case 22 jumps back to it, 0x81E3E)
// and 0x81EEB in case 25, which is a full copy of its own (its own 0x4EA arm at 0x81F07 and WStrCopy(out, text) at
// 0x81F20). The game's block order is 19 [id, FindCarIndex, table arm, jmp], 20, 21, 22 [check, jmp back], then the
// 0x4EA arm / text load / the one L"---" copy (0x81E55, every case's fallback), 23, 24 [the WStrCopy(out, text) that
// mode 0, 19, 21, 22 share], 25. Tried: a CopyCarName forceinline helper in all three cases, and the same written
// out with function-scope id/car/text (136 each: three full copies, nothing merged); case 25 as its own copy with
// 19/22 sharing through a label in 19, a label in 22, or a `haveCar` label after each case's own FindCarIndex call
// (121 each, same code: 315 instructions as the game, but VC lays the shared block out in case 22 and keeps the
// L"---" copy in case 25). Open: which source makes VC keep the shared head in the EARLIER case.
// FUNCTION: 0x00081bb0 FormatGoalText (NONMATCHING f43b 106 unchanged: the game keeps the carText head (pushes,
// FindCarIndex, the table load) in case 19 and lays the text tail (the 0x4EA arm, the strings load, the copy and the
// "---" fallback) out behind case 22's `jmp`; ours moves the whole carText block behind case 22. A forceinline
// GoalCarText(out, id) at all three sites 130, at cases 22 + 25 128, at 22 only 112, at 25 only 121; the ?: as an
// if / else 106. esc540 136 -> 106: cases 22 and 25 jump into case 19's
// FindCarIndex/text tail (game 0x81E3E `jmp 0x81DCC`; one `mov eax,0x4ea` arm at 0x81E40): one function-scope
// `CgsID id` + `goto carText`; left: ours lays the shared carText block out last (game: inside case 19) and
// case 20's L"---" copy is not merged; esc281 and older notes follow. Prologue, switch table, cases 0-10, 12-29 match; the game keeps case 11's sign handling as its own full copy (dx temp) while ours merges its minus-sign arm into the shared case 1..10 tail (ax temp); tried: per-case returns, break to a tail after the switch, goto into case 10 (tail laid out there), reordered case-11 statements, case 13 own copy; esc281: FormatSigned negates before the minus-sign store (the game's `neg` fills the load-use gap; NegB form, build/agent_esc281/e1.cpp), 197 -> 136, the remaining diff is the extra `mov eax,0x4ea` arm near +0x234)
// Writes goal `goal`'s name (mode 0) or its current value text (mode 1) into `out`.
bool FormatGoalText(int goal, int mode, UTF16 *out)
{
    CONV_STACK(out);                    // goal=ECX, mode=EDX, out on the stack as in the game (esc73)
    const char *rec = (const char *)g_profile;
    if (mode == 0) {
        const UTF16 *text = g_textBank->strings[g_goalNameIds[goal]];
        if (text) {
            WStrCopy(out, text);
            return true;
        }
        out[0] = '?';
        out[1] = 0;
        return true;
    }
    int value;
    CgsID id;
    switch (goal) {
    case 1: value = *(const int *)(rec + 0x40); goto fmt;
    case 2: value = *(const int *)(rec + 0x44); goto fmt;
    case 3: value = g_44D14C; goto fmt;
    case 4: value = *(const int *)(rec + 0x200); goto fmt;
    case 5: value = *(const int *)(rec + 0x204); goto fmt;
    case 6: value = *(const int *)(rec + 0x208); goto fmt;
    case 7: value = *(const int *)(rec + 0x33C); goto fmt;
    case 8: value = *(const int *)(rec + 0x334); goto fmt;
    case 9: value = *(const int *)(rec + 0x340); goto fmt;
    case 10: value = *(const int *)(rec + 0x338);
    fmt:
        FormatSigned(out, value);
        return true;
    case 11: {
        int v = g_44D15C + g_44D160;
        UTF16 *o = out;
        if (v < 0) {
            UTF16 minus = g_minusSign;
            v = -v;
            *o++ = minus;
        }
        IntToWStr(o, v, 1, g_thousandSep);
        return true;
    }
    case 12: FormatBankText(out, g_44D1C0, 0xAD); return true;
    case 13:
        FormatSigned(out, g_44D1BC);
        FormatBankText(out, g_44D1BC, g_settingsCol0[2].d + g_settingsCol0[1].d + g_settingsCol0[0].d);
        return true;
    case 14: FormatBankText(out, g_44D168, 10); return true;
    case 15: FormatBankText(out, g_profileCompletion, 0xAD); return true;
    case 16:
        FormatBankText(out, g_settingsCol0[0].a + g_settingsCol0[0].b + g_settingsCol0[0].c, g_settingsCol0[0].d);
        return true;
    case 17:
        FormatBankText(out, g_settingsCol0[1].a + g_settingsCol0[1].b + g_settingsCol0[1].c, g_settingsCol0[1].d);
        return true;
    case 18:
        FormatBankText(out, g_settingsCol0[2].a + g_settingsCol0[2].b + g_settingsCol0[2].c, g_settingsCol0[2].d);
        return true;
    case 19: {
        id = ProfileCar();
        if (id == 0)
            id = 0x5B55839B95EB4000ui64;
    carText:
        int car = FindCarIndex(id);
        if (car != -1) {
            int textId = car > -1 ? g_carTextIds[car] : 0x4EA;
            const UTF16 *text = g_textBank->strings[textId];
            if (text) {
                WStrCopy(out, text);
                return true;
            }
        }
        WStrCopy(out, L"---");  // esc391 BEHAVIOUR FIX: every fallback is L"---" (0x3913F8, 0x81E55), was L"--"
        return true;
    }
    case 20:
        if (g_44D134 > 0.0f) {
            FormatDistanceText(out, g_44D134);
            return true;
        }
        WStrCopy(out, L"---");
        return true;
    case 21:
        if (g_44D134 > 0.0f) {
            const UTF16 *text = g_textBank->strings[GetTrackNameId(FindTrackIndex(SelectedTrackA()))];
            WStrCopy(out, text);
            return true;
        }
        WStrCopy(out, L"---");
        return true;
    case 22:
        if (g_44D134 > 0.0f) {
            id = CarAOf(g_profile);
            if (id != 0)
                goto carText;
        }
        WStrCopy(out, L"---");
        return true;
    case 23:
        if (g_44D13C > 0.0f) {
            FormatDistanceText(out, g_44D13C);
            return true;
        }
        WStrCopy(out, L"---");
        return true;
    case 24:
        if (g_44D13C > 0.0f) {
            const UTF16 *text = g_textBank->strings[GetTrackNameId(FindTrackIndex(SelectedTrackB()))];
            WStrCopy(out, text);
            return true;
        }
        WStrCopy(out, L"---");
        return true;
    case 25:
        if (g_44D13C > 0.0f) {
            id = CarBOf(g_profile);
            if (id != 0)
                goto carText;
        }
        WStrCopy(out, L"---");
        return true;
    case 26: FormatBankText(out, g_numCarsUnlocked, 0x43); return true;
    case 27: FormatBankText(out, g_numGoalsDoneB, 0x14); return true;
    case 28: FormatBankText(out, g_goalExtraCount, 10); return true;
    case 29: FormatBankText(out, g_numGoalsDone, 0x14); return true;
    case 0:  FormatCountText(out, g_profileScore); return true;
    default: return true;
    }
    return true;
}

// The empty row of RefreshGoalTexts. The deleted CVec4 (conv.h) keeps the game's `and esp,-16` frame without being
// an aligned object of RefreshGoalTexts' own body (esc73; an empty helper holding only the CVec4 lost the frame).
static __forceinline void GoalRowClear(UTF16 *desc, UTF16 *name)
{
    CONV_ALIGN16_OBJ();
    *desc = 0;
    *name = 0;
}

// FUNCTION: 0x00082290
// Fills the five visible rows: the goal's name (m_data+0x2BC + 0x58 * row) and its description.
void __stdcall RefreshGoalTexts(C_vt_003ABEB4 *screen)
{
    char   *base  = (char *)screen;
    int     row   = 0;
    UTF16  *name  = (UTF16 *)(base + 4);
    UTF16  *desc  = (UTF16 *)(base + 0x2C0);
    for (; row < 5; row++, name += 30, desc += 44) {
        int goal = *(int *)(base + 0x720) + row;
        if (goal < 0 || goal >= 30) {
            GoalRowClear(desc, name);
        } else {
            const UTF16 *text = g_textBank->strings[g_goalNameIds[goal]];
            if (text) {
                WStrCpy(desc, text);
            } else {
                desc[0] = '?';
                desc[1] = 0;
            }
            FormatGoalText(goal, 1, name);
        }
    }
}

// The goal list screen's data as Func_82010 lays it out (C_vt_003ABEB4 keeps it as padding):
// five name cells and five description cells (0x50-byte rows whose sprite starts 0x20 in), the
// column table and the list layout the 0xECB60 widget takes.
extern CVec4 g_feColourSelected;        // 0x00557890
extern float g_fe_56BD78;               // 0x0056BD78 (text scale)
extern CFont *g_fontSmall;              // 0x004D6188
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750

struct SGoalCell                        // 0x30 bytes
{
    float          colour[4];           // +0x00 (a CVec4 stored through a cast: the screen is only 4-aligned here)
    float          pivot[2];            // +0x10
    char           m_18[8];
    float          scale;               // +0x20
    CFont         *font;                // +0x24
    const UTF16   *text;                // +0x28
    int            m_2C;                // +0x2C
};
struct SGoalRow                         // 0x50 bytes
{
    char           m_00[0x20];
    SGoalCell      cell;                // +0x20
};
struct SGoalColumn { float x; float y; bool flag; };       // 0xC bytes
struct SGoalHook   { void (*draw)(); void (*drawText)(); void *row; };    // 0xC bytes
struct SGoalScreenView
{
    void          *m_vptr;              // +0x000
    UTF16          names[5][30];        // +0x004
    SGoalRow       nameRows[5];         // +0x130
    UTF16          descs[5][44];        // +0x2C0
    char           m_pad478[0x480 - 0x478];
    SGoalRow       descRows[5];         // +0x480
    int            m_610;               // +0x610
    int            m_614;
    float          m_618[2];            // +0x618 (a CVec2)
    int            m_620;               // +0x620 rows shown
    int            m_624;               // +0x624
    SGoalColumn   *m_628;               // +0x628
    float         *m_62C;               // +0x62C
    SGoalHook     *m_630;               // +0x630
    int            m_634;               // +0x634
    SGoalColumn    columns[5];          // +0x638
    float          m_674;               // +0x674
    float          m_678;               // +0x678
    bool           m_67C;               // +0x67C
    float          m_680;               // +0x680
    float          m_684;               // +0x684
    bool           m_688;               // +0x688
    SGoalHook      hooks[10];           // +0x68C
    char           m_pad704[0x72C - 0x704];
};
typedef char CheckSize_SGoalScreenView[sizeof(SGoalScreenView) == 0x72C ? 1 : -1];

// Layout constants of the goal list (.rdata).
extern const float g_k3A35C4;  // 0x003A35C4
extern const float g_k398CC0;  // 0x00398CC0
extern const float g_k395BE0;  // 0x00395BE0

// FUNCTION: 0x00082010 ?Func_82010@C_vt_003ABEB4@@QAE_NXZ (NONMATCHING w52i: returns bool true as the game (`mov al,1` at 0x82285 before the epilogue; the caller 0x8198D ignores it), return type in the decorated name; esc638 72 -> 64: AssignRef on the m_630 and m_634
// head stores (66 single/pair variants over the 11 head stores, 64-115; m_678 alone 68); left: the zero and `gap`
// take XMM2/XMM3 the other way round (game zero XMM3), the m_610 load takes ECX (game reuses EDX after the m_630
// store) and the (-1,-1) CVec2 temp's slots. Older: instruction sequence/callees/stores in the same order, but the loop's base register differs (ours bases the cell rows on the text field, +0x28, game on the cell start) and the hoisted constants load in another order; tried: one build, struct view from the disassembly; permuter candidate)
// Builds the goal list: the column table, the name and description cells and the list widget.
bool C_vt_003ABEB4::Func_82010()
{
    SGoalScreenView *v = (SGoalScreenView *) this;
    CVec4 colour;
    colour.v = g_feColourSelected.v;
    // matching: AssignRef is a plain store; its dead reference result moves the head block's schedule (esc631/esc636)
    AssignRef(v->m_630, v->hooks);
    AssignRef(v->m_634, v->m_610);
    *(CVec2 *) v->m_618 = CVec2((-1.0f), (-1.0f));
    v->m_674 = 48.0f;
    v->m_678 = 304.0f;
    v->m_62C = &v->m_674;
    v->m_620 = 5;
    v->m_624 = 2;
    v->m_628 = v->columns;
    v->m_67C = false;
    v->m_680 = 0.0f;
    v->m_688 = false;
    v->m_684 = 136.0f;
    float c0 = g_fe_56BD78;
    float gap = g_k3A35C4;
    for (int i = 0; 5 > i; i++) {
        if (i == 0) {
            v->columns[i].x = 0.0f;
        } else {
            v->columns[i].x = gap;
        }
        v->columns[i].y = c0;
        v->columns[i].flag = false;
    }
    CVec2 left(0.0f, 0.5f);
    CVec2 right(1.0f, 0.5f);
    for (int i = 0; i < 5; i++) {
        SGoalRow *drow = &v->descRows[i];
        SGoalRow *nrow = &v->nameRows[i];
        *(CVec2 *) drow->cell.pivot = left;
        *(CVec4 *) drow->cell.colour = colour;
        drow->cell.text = v->descs[i];
        drow->cell.scale = c0;
        drow->cell.font = g_fontSmall;
        *(CVec2 *) nrow->cell.pivot = right;
        drow->cell.m_2C = 0;
        *(CVec4 *) nrow->cell.colour = colour;
        nrow->cell.text = v->names[i];
        nrow->cell.scale = c0;
        nrow->cell.font = g_fontSmall;
        v->hooks[2 * i].draw = (void (*)())DrawFeCellFitB;
        v->hooks[2 * i].drawText = (void (*)())FeDrawCellText;
        v->hooks[2 * i].row = drow;
        v->hooks[2 * i + 1].row = nrow;
        nrow->cell.m_2C = 0;
        v->hooks[2 * i + 1].draw = (void (*)())DrawFeCellFitB;
        v->hooks[2 * i + 1].drawText = (void (*)())FeDrawCellText;
    }
    CVec2 zero(0.0f, 0.0f);
    CVec2 size(5.2e+02f, g_k398CC0);
    CVec2 origin(4e+01f, g_k395BE0);
    g_widgetMgr.m_w49D0.Func_ECB60(&origin, &size, 1, &zero, true, v->m_618, &v->m_pad704[0]);
    RefreshGoalTextsW(this);
    return true;
}

// The group select screen's fields (the class declares only m_data[0xc] after the vtable).
struct SGroupScreen : CScreen
{
    int  m_group;                       // +0x04 selected goal group 0..3
    int  m_phase;                       // +0x08 0 = choosing, 1 = viewing
    bool m_allMet;                      // +0x0C every goal of the selected group is done
};

extern char g_fe_559F8C[];              // 0x00559F8C
extern CFeHelpText g_fe_46889C;         // 0x0046889C

// esc504: forwarding inline for Show's SetHelp call (esc500 case 2): written in Show, whose CVec4 colours make it
// an aligned holder, the call re-homes SetHelp 0xCA090's help (game EBX) to the stack.
static __forceinline void ExtrasSetHelp(CFeHelpText *help, const unsigned short *text, float width)
{
    help->list.pos = 0;
    help->list.count = 1;
    help->text = text;
    g_widgetMgr.m_w0D08.SetHelp(help, width, &help->list, 0);
}

// Whether every goal of goal group `group` (five per group) has been met.
static __forceinline bool GroupGoalsMet(int group)
{
    for (int i = 0; i < 5; i++) {
        if (!g_savedGoalMet[group * 5 + i])
            return false;
    }
    return true;
}

// FUNCTION: 0x00082350 ?Show@CExtrasSlide@@QAE_NXZ
// f38e 6 -> MATCH: the goal scan is the inlined AllGoalsMet 0x828C0 body reading the group from the member the loop
// has just stored (`m_movie = i; if (!GroupGoalsMet(m_movie))`): the index is then zeroed before the walker is
// copied from the outer induction (`xor eax,eax; mov ecx,edx`), which no local-pointer or `i * 5 + j` form gave.
// History (MVP draft: the call sequence, convention and loop match; the game's 60 constant stores to the local tables are scheduled differently (its xmm0..xmm2 hold 48/0.5/160 from the entry and the stores interleave with the loads) and its frame is 0xF4 (ours 0xF8, the four ints at F+4); tried: loop init (rolled), unrolled in table order, unrolled in the game's store order, CVec2 arrays with ctor temporaries (worse), reversed local declaration order, ids-first store order, CVec4 colour loop (all 202), goal pointer local (202), counting inner loop (232, worse); suspect: the game keeps this in EBX across the calls (push ebx after the constant loads) while ours pushes ESI/EDI at entry, so the loop/local homes differ; best score 202.
// esc472: 202 -> 143: behaviour fix (the game clears this+8, m_08, before the group loop) and the goal scan written as the
// game's pointer loop with `break` (edx = &met[i*5], ecx walks it, no `j < 5` re-test). Left: the conv verdict says
// DIFF(regs): the game passes this in EAX and copies it to EBX after the constant stores (push ebx/esi/edi scheduled
// late), ours takes this in EBX directly and pushes ESI/EDI at entry; SetHelp 0xCA090 also gets help on the stack (game
// EBX). Tried: CVec4 colours -> plain float struct (112, but `and esp,-8`: the game's colours ARE 16-aligned at
// A-0x40), CONV_ALIGN16_OBJ in the body (143) or in a call-free helper (112, -8 again), calling Show from a noinline
// driver helper with an escaping CVec4 (this goes to the stack, ret 4: 125). Next: find why LTCG gives this EBX-direct here)
// esc504: answered by esc500: SetHelp written in the aligned body; through ExtrasSetHelp both conventions are SAME (this
// EAX copied to EBX after the constant stores, help=EBX), frame 0xF4 as the game, 143 -> 111. Left: the XMM choice of
// the constant stores (game: 48 in XMM0, 0.5 in XMM1 from the entry, XMM2 the rotating temp; ours rotates XMM0).
// f12d 111 -> 15: the table stores in natural index order (the scheduler itself sinks the 48s and emits the game's
// y0 y1 y2 x0..x3 y3 order: 69), the pivots block between positions[0] and positions[1] (0.5 then owns XMM1 from the
// entry and the temporaries rotate in XMM2 as in the game; pivots after the positions: 56, after the colours: 69), and
// the loop's colour stores through `CVec4 *c = &colours[i]` (the induction pointer is then anchored on .z as the game's
// `lea edi,[esp+0xc8]`; direct colours[i].x stores anchor it on .y). Left: the game zeroes j before `met` is copied
// (`xor eax,eax; mov ecx,edx`): j declared first, or both in the for header, flip the convention (this arrives in
// EBX, frame 0xF8: 126); the help text goes through EAX and is stored before the list push (a named text local and
// the three stores inside ExtrasSetHelp: no change).
// f15a 15 -> 6: ExtrasSetHelp stores the text LAST (list.pos, list.count, text): the text then stays in EAX and its
// store is emitted before the list push, as the game's. Left (2 moved rows): `xor eax,eax` (j) before `mov ecx,edx`
// (the met walker). Every form that initialises j before met (declaration order, for header, while / do-while, an
// explicit group pointer, unsigned j, `!= 5`, met++ in the body) lets c2 merge the two inductions into
// `cmp [ecx+eax],bl` with a zero register from the entry (127-139, the convention flips with it); index forms
// (met[j], g_savedGoalMet[i * 5 + j], a bool[][5] view) do the same; met first with while / do-while: 6, `met++, j++`
// 8, unsigned j 9, a down counter 18.
// f18a (6, nothing moved): the scan as a forceinline helper keeps the walker first too (HasOpenGoal(const bool *) with
// a for header 6, with met++ in the body 8; taking the group index 127; DimIfOpen(met, colour) 15); `met` named
// before the m_movie store 8.
// Opens the extras slide: resets the fade when the front end is on its previous screen, makes this
// slide current, shows the background fader, the header, the goal group icons (dimmed for a group
// with an open goal) and a blank help bar.
bool CExtrasSlide::Show()
{
    int   ids[4];
    float sizes[8];
    float pivots[8];
    float zeros[8];
    float positions[8];
    float uvs[8];
    CVec4 colours[4];
    positions[0] = 48.0f;
    pivots[0] = 0.5f; pivots[1] = 0.5f; pivots[2] = 0.5f; pivots[3] = 0.5f;
    pivots[4] = 0.5f; pivots[5] = 0.5f; pivots[6] = 0.5f; pivots[7] = 0.5f;
    positions[1] = 160.0f;
    positions[2] = 48.0f; positions[3] = 208.0f;
    positions[4] = 48.0f; positions[5] = 256.0f;
    positions[6] = 48.0f; positions[7] = 304.0f;
    sizes[0] = 32.0f; sizes[1] = 48.0f;
    sizes[2] = 32.0f; sizes[3] = 48.0f;
    sizes[4] = 32.0f; sizes[5] = 48.0f;
    sizes[6] = 32.0f; sizes[7] = 48.0f;
    ids[0] = 0x87; ids[1] = 0x87; ids[2] = 0x87; ids[3] = 0x87;
    colours[0].x = 1.0f; colours[0].y = 1.0f; colours[0].z = 1.0f; colours[0].w = 1.0f;
    colours[1].x = 1.0f; colours[1].y = 1.0f; colours[1].z = 1.0f; colours[1].w = 1.0f;
    colours[2].x = 1.0f; colours[2].y = 1.0f; colours[2].z = 1.0f; colours[2].w = 1.0f;
    colours[3].x = 1.0f; colours[3].y = 1.0f; colours[3].z = 1.0f; colours[3].w = 1.0f;
    zeros[0] = 0.0f; zeros[1] = 0.0f; zeros[2] = 0.0f; zeros[3] = 0.0f;
    zeros[4] = 0.0f; zeros[5] = 0.0f; zeros[6] = 0.0f; zeros[7] = 0.0f;
    uvs[0] = 0.25f; uvs[1] = 0.5f; uvs[2] = 0.25f; uvs[3] = 0.5f;
    uvs[4] = 0.25f; uvs[5] = 0.5f; uvs[6] = 0.25f; uvs[7] = 0.5f;
    if (g_feCurrentScreen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(0);
    m_movie = 0;
    g_widgetMgr.m_w0D80.Func_D4700(0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B2]);
    g_widgetMgr.m_w5B58.Setup(3, 0, 0, -1, 1, 1);
    m_08 = 0;
    for (int i = 0; i < 4; i++) {
        m_movie = i;
        if (!GroupGoalsMet(m_movie)) {
            CVec4 *c = &colours[i];
            c->x = 1.0f;
            c->y = 1.0f;
            c->z = 1.0f;
            c->w = 0.0f;
        }
    }
    m_movie = 0;
    g_widgetMgr.m_w6ED0.Setup(&colours[0].x, 4, ids, positions, pivots, sizes, zeros, uvs);
    ExtrasSetHelp(&g_fe_46889C, g_textBank->strings[0xC29], 80.0f);
    return true;
}

// FUNCTION: 0x000826f0 ?Slot0@C_vt_003AC004@@UAEXXZ
// (esc242: matches with decompdecomp's body.)
// Goal group chooser's per-frame input (only while the front end is in phase 5): up/down
// changes the group, accept/back leaves the screen, back in phase 1 returns to phase 0.
void C_vt_003AC004::Slot0()
{
    CONV_ALIGN_NEED();
    SGroupScreen *screen = static_cast<SGroupScreen *>(static_cast<CScreen *>(this));
    if (g_feScreenPhase != 5)
        return;
    int zero = 0;
    switch (screen->m_phase) {
    case 1:
        if (g_game.input.MenuBack(0)) {
            if (screen->m_allMet) {
                screen->m_phase = zero;
                g_widgetMgr.m_w5D20.Release();
            } else {
                screen->m_phase = zero;
            }
        }
        break;
    case 0:
        if (g_game.input.MenuAccept(0)) {
            if (!screen->m_allMet)
                return;
            int acceptedValue = g_game.input.m_b38;
            g_fe_557A68 = 2;
            g_feScreenPhase = 3;
            g_fe_557A6C = acceptedValue;
        } else if (g_game.input.MenuBack(0)) {
            g_fe_557A68 = 3;
            g_feScreenPhase = 3;
        } else {
            if (g_game.input.MenuUp(0)) {
                g_widgetMgr.m_w5B58.SelectPrev();
                if (--screen->m_group < 0)
                    screen->m_group = zero;
                else
                    g_sfx.Func_141400();
            } else if (g_game.input.MenuDown(0)) {
                g_widgetMgr.m_w5B58.SelectNext();
                if (++screen->m_group > 3)
                    screen->m_group = 3;
                else
                    g_sfx.Func_141400();
            }
            screen->m_allMet = AllGoalsMet();
            int promptIcon = 0x101;
            if (AllGoalsMet())
                promptIcon = 0x111;
            g_widgetMgr.m_w0D80.Func_D5DA0(PromptMask(promptIcon, 0), 3);
            return;
        }
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x000828c0
bool C_vt_003AC004::AllGoalsMet()
{
    return GroupGoalsMet(*(int *)&m_data[0]);
}
