// Front-end screen C_vt_003ABEE4 (g_screenMgr+0x2F0) and its text helpers (config/tu_split.csv tu 212,
// 0x7BDD0-0x7CD40). Only the formatting wrapper is decompiled so far.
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
#include "frontend/C_vt_003ABEE4.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/p23_fe.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/conv.h"
#include "game/savegame.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/online/screens_C_vt_003AC094.h"
#include "frontend/fedraw.h"
#include "frontend/fetext.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 214 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStatTextHeight       = 20.0f;
const float krPortraitWidthPixels  = 256.0f;
const float krPortraitHeightPixels = 128.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants214(float r) { return r * krStatTextHeight + r * krPortraitWidthPixels + r * krPortraitHeightPixels + r * krPopupWidth; }

// FUNCTION: 0x0007bdd0
void FormatBankText(unsigned short *out, ...)
{
    const int *args = reinterpret_cast<const int *>(&out + 1);
    FormatTextArgs(args, out, g_textBank->strings[0x3B5], args + 1);
}

static inline CFeListPos *EntryList(C_vt_003ABEE4 *s) { return (CFeListPos *)((char *)s + 0x80C); }

// CFeListPos::Prev (0xCBDA0) is inlined here; Next (0xCBDC0) is called.
static inline bool ListPrev(CFeListPos *l)
{
    if (l->pos != 0) {
        l->pos--;
        return true;
    }
    return false;
}

#include "profile/calculateddata.h"
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x0007be00 (f7d 52 -> MATCH: all seven entries through their own CMenuItem pointers (items, second .. seventh; 1 pointer 51, 3: 42, 5: 35, 6: 27, 7: 9) and the help string read into a local stored between list.pos and list.count (0x80290's form; 9 -> MATCH). History: esc404 149 -> 52: the game's frame is `and esp,-8` (a provider, alignscan realign8+pad): the driver now reaches Activate through ALIGN_UNTRUSTED_CALL so it is not AE in the harness either; that gave the game's prologue, this=EBX from [ebp+8], immediate zero stores (no xor ebx,ebx zero register) and the tail. Left: scheduling only: the game computes lea ecx,&m_list / lea eax,m_items between item[1]/item[2] stores and pushes &m_list after the item[5] stores, ours swaps the two lea registers and pushes earlier. Before: body and stores follow the game but the game loads `this` (EBX) only after the Reset block and interleaves the Setup argument pushes and the lea of the list/items among the item stores, while ours loads it first and keeps the pushes after the items; the final SetHelp/Func_7CB90 tail also reuses EBX differently; tried: SS_ stand-ins with R7B, escaped globals, named class members instead of a view pointer (fixed the zero-in-EBX), CONV_STACK_THIS before/after SetCurrentScreen)
// Makes the screen current, snapshots the profile, fills in its seven entries and lays the menu out.
bool C_vt_003ABEE4::Activate()
{
    SetCurrentScreen(this);
    CONV_STACK_THIS();
    ApplyProfile(g_profile);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    m_list.pos = m_selection;
    m_list.count = 7;
    // Every entry through its own CMenuItem pointer (f7d; 0x7B970's lever): each pointer local moves the
    // Setup call's &m_list / items leas and pushes one entry later, and all seven give the game's order.
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[0x1AF];
    items->enabled = false;
    items->highlight = false;
    CMenuItem *second = &m_items[1];
    second->text = g_textBank->strings[0x36E];
    second->enabled = false;
    second->highlight = false;
    CMenuItem *third = &m_items[2];
    third->text = g_textBank->strings[0x283];
    third->enabled = false;
    third->highlight = false;
    CMenuItem *fourth = &m_items[3];
    fourth->text = g_textBank->strings[0x1B0];
    fourth->enabled = false;
    fourth->highlight = false;
    CMenuItem *fifth = &m_items[4];
    fifth->text = g_textBank->strings[0x1B1];
    fifth->enabled = false;
    fifth->highlight = false;
    CMenuItem *sixth = &m_items[5];
    sixth->text = g_textBank->strings[0xDC];
    sixth->enabled = false;
    sixth->highlight = false;
    CMenuItem *seventh = &m_items[6];
    seventh->text = g_textBank->strings[0xBE3];
    seventh->enabled = false;
    seventh->highlight = false;
    m_808 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, items, false, 192.0f, false);
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0xC9]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *help = g_textBank->strings[0xD8];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
    Func_7CB90(m_selection);
    return true;
}

// FUNCTION: 0x0007c060 (MATCH since m22w, 15 -> 0: up and down share one body behind an `||`, plain C++; history: m18w 15 unchanged, 20 builds: equal arms on `(int)l > 0` give the per-arm lea, but in EAX / ECX and without the shared zero 87-134; separate ifs with the down arm right 23. m9w 15 unchanged, 23 forms: a list pointer per arm with borders inside the arms, equal arms on five values, volatile reads and stores of the position 20-34. m8w 15 unchanged, 12 forms: the list pointer set inside each test with equal arms 20-111, a BLOCK_BORDER before the tests 20 / 21. h17d 15 unchanged, 18 forms: direction and select helpers, ListPrev through a pointer / reference / int, separate ifs. esc257: ddc's `CFeListPos *l = EntryList(this)` before both tests (ListPrev(l), l->Next(), the up arm re-reads EntryList(this)->pos) 20 -> 15 (= ddc): ESI now holds the list, but formed once before the test where the game forms it inside each arm. Before: only the up arm: the game keeps the list pointer in ESI (lea esi,[edi+80Ch] after the push esi, then [esi] load/store, selection=esi) where ours addresses [edi+80Ch] directly; with a pointer local we get lea eax,[ecx-1] instead of dec ecx; everything else matches; tried: ListPrev inline, comma-local, pre-decrement, arm-local pointers, harness inline CFeListPos::Prev, ushort temp, sv57_09: shared else-block pointer local 21, arm-local `if (l->pos) m_selection = --l->pos; return;` 23, `ListPrev(list = ...)` 23, real member m_list 20, ListPrev if/else form 20; esc125: ListPrev with a pos value local 20, a derived-struct inline member Prev 20, `(l = EntryList(this))->pos != 0` in the && test 23; suspect: allocator materialises the pointer only with some IL shape not yet found, maybe an inlined header Prev with a different body; best score 20; esc286 on the 15 form: no shared local (EntryList(this) in each test) 20, nested `if (up) { l = ...; if (ListPrev(l)) {...; return;} }` 23, `ListPrev(l = EntryList(this))` / `(l = EntryList(this))->Next()` 23: an arm-local pointer is always folded into [edi+80Ch] addressing, so the game's per-arm lea esi looks like a shared local sunk into both arms)
// f7d (15, unchanged): the game's up arm returns on its own and the down test follows it (`if (up && prev) {..;
// return;} if (down && next) {..}` is the same code as the else-if). Two separate ifs with an arm-local `l` each and
// `m_selection = l->pos` (pos-- in place, ListPrev(l), an `unsigned short *pos`): 23; an int `pos` local written
// back: 30; the shared `l` with `m_selection = l->pos` in both arms: 21.
// f38l (15, unchanged): six more arm-local forms (up arm nested with its own `l`, the down arm with its own `l` or
// EntryList(this) twice, an int / unsigned short `pos` value, one function-scope `l` assigned in both tests) 23-30;
// both arms setting m_selection with one Func_7CB90 call after them 55 (build/agent_f38l/s7c060_a.py). The game's
// lea version is the smaller code (lea 6 + 3 + 3 bytes against 7 + 7), ours never forms it for two accesses.
// While idle: accept leaves through the fade-out (phase 3), back leaves (phase 4), up/down move the
// selection and rebuild the icon.
void C_vt_003ABEE4::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (P23Raw<short>(player, 0x40)) {
        m_selection = EntryList(this)->pos;
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    } else if (P23Raw<short>(player, 0x58)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else {
        // m22w: one body behind an `||`, the list pointer set in each operand and used in the body (15 -> 0): VC copies the
        // body into both paths and forms the pointer in each (0x7C1C1, 0x7C1EA).
        CFeListPos *l;
        if ((P23Raw<short>(player, 0x28) && ListPrev(l = EntryList(this))) ||
            (P23Raw<short>(player, 0x34) && (l = EntryList(this))->Next())) {
            m_selection = l->pos;
            Func_7CB90(m_selection);
        }
    }
}

// ---- 0x7C210: the screen's stats list (five rows of three cells) ----
struct CTexture;
struct SStatsItem { float x, y; bool flag; };                        // 0xC
struct SStatsCall { void *draw; void *text; void *cell; };           // 0xC: draw, text and cell callbacks
struct SStatsIcon                                                    // 0x40: the car icon cell of a row
{
    CIconCell cell;                     // +0x00
    CTexture *tex;                      // +0x30
    char      pad[0xC];
};
struct SStatsList                                                    // 0x134, the list state Func_ECB60 reads
{
    float       posX, posY;             // +0x00
    int         rows, cols;             // +0x08
    SStatsItem *items;                  // +0x10
    SStatsItem *colItems;               // +0x14
    SStatsCall *callArr;                // +0x18
    int         m_1c;                   // +0x1C
    SStatsItem  itemArr[5];             // +0x20
    SStatsItem  colArr[3];              // +0x5C
    SStatsCall  calls[15];              // +0x80 (row * 3 + column, as SStatsView::cells)
};
typedef char CheckSize_SStatsList[sizeof(SStatsList) == 0x134 ? 1 : -1];
struct SStatsView                                                    // the screen as 0x7C210 sees it
{
    int          vptr, m_selection;
    const UTF16 *label[5];              // +0x08
    UTF16        text[5][16];           // +0x1C
    char         pad[4];
    CListCell    cells[15];             // +0xC0 (row * 3 + column)
    int          m_570;                 // +0x570
    char         pad574[0x580 - 0x574];
    SStatsIcon   icons[5];              // +0x580
    SStatsList   list;                  // +0x6C0
};
typedef char CheckOffset_SStatsList[offsetof(SStatsView, list) == 0x6C0 ? 1 : -1];

extern CVec4F g_fe_4A2C70;              // 0x004A2C70 shadow colour
// p174_fe: the icon row the widget at 0x556E00 (C_vt_003AB5B0::Setup) gets from 0x7CB90 (q33x: vectors, from the header)
extern CVec4F g_fe_403680;
extern CVec2 g_fe_403660, g_fe_403668, g_fe_403670, g_fe_4A2C60, g_fe_403690;
#include "core/vec2init.h"
extern SVec2Init g_fe_403698Data;  // 0x00403698 list size
#define g_fe_403698 ((CVec2 &)g_fe_403698Data)
extern SVec2Init g_fe_4036A0Data;  // 0x004036A0 icon size
#define g_fe_4036A0 ((CVec2 &)g_fe_4036A0Data)
extern SVec2Init g_fe_4036D0Data[];  // 0x004036D0
#define g_fe_4036D0 ((CVec2 *)g_fe_4036D0Data)
extern SVec2Init g_fe_4036A8Data[];  // 0x004036A8
#define g_fe_4036A8 ((CVec2 *)g_fe_4036A8Data)
#define g_feTexture464634 IN_OBJECT(g_carSlots, 0x61c, CTexture **)  // 0x00464634
struct CFeStyledCell;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
bool AllGoalsDoneFor(int key);          // 0x1D010 (key=ECX)

// FormatBankText (0x7BDD0) expanded: the game calls FormatTextArgs directly with a local pair.
static __forceinline void FormatPairAt(int *args, UTF16 *out, int a, int b)
{
    FormatTextArgs(&a, out, g_textBank->strings[0x3B5], &b);
}

static __forceinline void InitStatsList(SStatsView *v)
{
    // every field through v->list (an `SStatsList *l` local made the list a base register; esc197)
    v->list.items = v->list.itemArr;
    v->list.colItems = v->list.colArr;
    v->list.rows = 5;
    v->list.cols = 3;
    v->list.callArr = v->list.calls;
    v->list.m_1c = v->m_570;
    *(CVec2 *)&v->list.posX = CVec2(-1.0f, -1.0f);
    v->list.colArr[0].x = 40.0f;
    v->list.colArr[0].y = 176.0f;
    v->list.colArr[0].flag = false;
    v->list.colArr[1].x = 0.0f;
    v->list.colArr[1].y = 48.0f;
    v->list.colArr[1].flag = false;
    v->list.colArr[2].x = 0.0f;
    v->list.colArr[2].y = 48.0f;
    v->list.colArr[2].flag = false;
    v->list.itemArr[0].x = 0.0f;
    v->list.itemArr[0].y = 32.0f;
    v->list.itemArr[0].flag = false;
    for (int i = 1; i < 5; i++) {
        v->list.itemArr[i].x = 12.0f;
        v->list.itemArr[i].y = 32.0f;
        v->list.itemArr[i].flag = false;
    }
}

static __forceinline void ShowStatsList(SStatsView *v)
{
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(288.0f, 112.0f);
    g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &g_fe_403698, 0, &pivot, true, &v->list, (char *)v + 0x7F4);
}

// esc526 (esc501): IntToWStr through a forwarding wrapper, so the aligned 0x7C210 is not its direct caller
// (R11 had sent dst to the stack; the game passes it in EAX).
static __forceinline UTF16 *StatsIntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    return IntToWStr(dst, value, minDigits, separator);
}

// Writes a signed number: the minus sign, then the digits of its magnitude. A function (h17d): the value is evaluated
// before the destination, which gives the game's load order of row 3's sum.
static __forceinline void FormatStat(UTF16 *dst, int value, UTF16 separator)
{
    if (value < 0) {
        value = -value;
        *dst++ = g_minusSign;
    }
    StatsIntToWStr(dst, value, 1, separator);
}

// FUNCTION: 0x0007c210 ?Func_7C210@C_vt_003ABEE4@@QAEXH@Z
// h17d 25 -> MATCH: FormatStat as an inlined function (25 -> 12), and the callbacks as ONE array of 15 indexed
// row * 3 + column like the cells, not rowTab[row].col[column] (12 -> 0; the third arm then takes the first arm's
// plain store order). Earlier notes: (h14d 68 -> 25: InitStatsList in plain element order (x, y, flag of one item after the other). Left: the third arm's font store against its draw store (~200 orders of both cell arms: 25 at best), the load order of g_44D14C in row 3's sum (either operand order, a local, an inlined total: no change), a jmp over loop padding. h11d 352 -> 68:one ShowStatsList after the switch with `default: return;` (the game's arms share that tail; it also gives the zero register), InitStatsList's stores in the game's order, the value negated before the minus sign is stored. Left: XMM homes of colArr's floats, font load. Older: w52d 524 -> 354, insns 547 = game: (1) FormatPairAt hands FormatTextArgs the ADDRESSES OF ITS OWN PARAMS (&a, &b) instead of an `int pair[2]` local: the inlined varargs-style arg temps share slots with spills like the game's [esp+0x20] (524 -> 500); (2) case 0's col loop picks `text` into a local FIRST in each arm (before the pivot store) and stores .text after .colour (the game loads label[row]/text[row] into EDI at the arm head: 450 -> 360); (3) `cells[row * 3 + col].colour` in the `if (col == 1)` arm instead of `row * 3 + 1` (the constant-column form made a third strength-reduced pointer IV: 466 -> 450); (4) case 1's col-0 arm reads `name = v->label[row]` before the pivot store, col-2 arm stores style after draw (494 -> 466); (5) one function-scope `row` for all three row loops (slot [esp+0xc] shared: 360 -> 354). Left: the game's zero register EBX in case 1 (`xor ebx,ebx` after the (-1,-1) store: flag stores `mov [..],bl`, `cmp edi,ebx` for col == 0, `cmp eax,ebx` for rows) where ours keeps &list in EBX and uses immediates/`test`; &list spill [esp+0x24] vs ours [esp+0x20]; xmm numbering; InitStatsList store scheduling. Earlier: esc197 886 -> 535: InitStatsList and the case 0/1 row loops now address everything through v->list / v->cells[row * 3 + col] / v->list.rowTab[row].col[col] at every use (the l/c/k pointer locals made the list a base register and kept col from folding per arm); the block layout of the case 1 loop still differs (the game walks v->label with a stack-spilled pointer, row*3 in EAX); earlier notes: first drafts, 5 compiles: frame, switch order, FormatTextArgs/IntToWStr/FormatMoney/ECB60 calls and constants are in the game's shape, but the game has this in ESI and g_profile in EDI (loaded at entry) where ours has them swapped, the args pair of the inlined FormatBankText at [esp+0x20] (ours +0x28), and the game's row/column loops use a different strength reduction (running cell offsets 0xF0/0x24/4/0x20 spilled to the stack, eax += 3 per row) and keep the cell-pointer fill of case 0 as a third loop; tried: named view pointer vs (cast of this) macro, rec local vs direct g_profile, pair at function scope vs inline block, real AllGoalsDoneFor stand-in; not tried: per-row pointer walks; esc526 535 -> 524: IntToWStr through the StatsIntToWStr forwarder (dst EAX, conv SAME))
// Fills the five label/value rows of the stats list for entry `sel` (this=ECX, sel=EAX): 0 is the
// profile summary (score, ..., money), 1 the goals list with a car icon in the middle column; then
// shows the list (g_widgetMgr+0x49D0).
void C_vt_003ABEE4::Func_7C210(int sel)
{
#define v ((SStatsView *)this)          // no named copy of `this` (it changes the register homes)
    SProfileRecord *rec = g_profile;
    int pair[2];
    int row;
#define FormatPair(out, a, b) FormatPairAt(pair, (out), (a), (b))
    switch (sel) {
    case 1: {
        v->label[0] = g_textBank->strings[0x1B2];
        int done = 0;
        for (int i = 0; i < 4; i++)
            if (AllGoalsDoneFor(i))
                done++;
        FormatPair(v->text[0], done, 4);
        v->label[1] = g_textBank->strings[0x1B3];
        FormatPair(v->text[1], g_calculatedData.m_numCarsUnlocked, 0x43);
        v->label[2] = g_textBank->strings[0x6D9];
        FormatPair(v->text[2], g_calculatedData.m_numSignatures, 0x14);
        v->label[3] = g_textBank->strings[0xBD8];
        FormatPair(v->text[3], g_calculatedData.m_numSpecialGold, 10);
        v->label[4] = g_textBank->strings[0xBD9];
        FormatPair(v->text[4], g_calculatedData.m_numHeadlines, 10);
        InitStatsList(v);
        // cells and calls indexed at every use (no c/k/l pointer locals: the game folds col per arm)
        for (row = 0; row < v->list.rows; row++) {
            for (int col = 0; col < v->list.cols; col++) {
                if (col == 0) {
                    const UTF16 *name = v->label[row];
                    v->cells[row * 3 + col].pivot = CVec2(0.0f, 0.5f);
                    v->cells[row * 3 + col].colour = g_feFade.colour;
                    v->cells[row * 3 + col].text = name;
                    v->cells[row * 3 + col].height = 20.0f;
                    v->cells[row * 3 + col].font = g_graphicsManager.m_font;
                    v->cells[row * 3 + col].style = 0;
                    v->list.calls[row * 3 + col].draw = (void *)DrawFeCellFitB;
                    v->list.calls[row * 3 + col].text = (void *)FeDrawCellText;
                    v->list.calls[row * 3 + col].cell = &v->cells[row * 3 + col];
                } else if (col == 1) {
                    v->icons[row].cell.colour = g_feFade.m_white;
                    v->icons[row].cell.pivot = g_fe_4036A0;
                    v->icons[row].cell.m_18 = g_fe_403668;
                    v->icons[row].cell.m_20 = g_fe_4036A8[row];
                    v->icons[row].cell.m_28 = g_fe_4036D0[row];
                    v->icons[row].tex = g_feTexture464634;
                    v->list.calls[row * 3 + col].draw = (void *)DrawFeIcon;
                    v->list.calls[row * 3 + col].text = (void *)FeDrawIconTextAt;
                    v->list.calls[row * 3 + col].cell = &v->icons[row].cell;
                } else {
                    v->cells[row * 3 + col].pivot = CVec2(1.0f, 0.5f);
                    v->cells[row * 3 + col].colour = g_feFade.colour;
                    v->cells[row * 3 + col].text = v->text[row];
                    v->cells[row * 3 + col].height = 20.0f;
                    v->cells[row * 3 + col].font = g_graphicsManager.m_font;
                    v->cells[row * 3 + col].style = 0;
                    v->list.calls[row * 3 + col].draw = (void *)DrawFeCellFitB;
                    v->list.calls[row * 3 + col].text = (void *)FeDrawCellText;
                    v->list.calls[row * 3 + col].cell = &v->cells[row * 3 + col];
                }
            }
        }
        break;
    }
    case 0: {
        v->label[0] = g_textBank->strings[0xBD7];
        FormatStat(v->text[0], g_calculatedData.m_percentComplete, 0);
        v->label[1] = g_textBank->strings[0x4BE];
        FormatPair(v->text[1], g_calculatedData.m_numCompleted, 0xAD);
        v->label[2] = g_textBank->strings[0x4B0];
        FormatStat(v->text[2], *(int *)((char *)rec + 0x40), g_thousandSep);
        v->label[3] = g_textBank->strings[0x249];
        FormatStat(v->text[3], g_calculatedData.m_offlineTakedowns + *(int *)((char *)rec + 0x200), g_thousandSep);
        v->label[4] = g_textBank->strings[0x4B1];
        FormatMoney(v->text[4], *(int *)((char *)rec + 0x44));
        InitStatsList(v);
        for (row = 0; row < v->list.rows; row++) {
            for (int col = 0; col < v->list.cols; col++) {
                const UTF16 *text;
                if (col == 0) {
                    text = v->label[row];
                    v->cells[row * 3 + col].pivot = CVec2(0.0f, 0.5f);
                } else {
                    text = v->text[row];
                    v->cells[row * 3 + col].pivot = CVec2(1.0f, 0.5f);
                }
                v->cells[row * 3 + col].colour = g_feFade.colour;
                v->cells[row * 3 + col].text = text;
                v->cells[row * 3 + col].height = 20.0f;
                v->cells[row * 3 + col].font = g_graphicsManager.m_font;
                v->cells[row * 3 + col].style = 0;
                if (col == 1)
                    v->cells[row * 3 + col].colour = g_fe_4A2C70;
            }
        }
        for (row = 0; row < v->list.rows; row++) {
            for (int col = 0; col < v->list.cols; col++) {
                v->list.calls[row * 3 + col].draw = (void *)DrawFeCellFitB;
                v->list.calls[row * 3 + col].text = (void *)FeDrawCellText;
                v->list.calls[row * 3 + col].cell = &v->cells[row * 3 + col];
            }
        }
        break;
    }
    default:
        return;
    }
    ShowStatsList(v);
#undef FormatPair
#undef v
}

// FUNCTION: 0x0007cb90
// Rebuilds the icon of the screen for entry `sel` (0..7): closes the two widgets and, for the entries
// that show an icon (2..5), sets up the icon row; 0, 1 and 7 go to the screen's own refresh (0x7C210).
void C_vt_003ABEE4::Func_7CB90(int sel)
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6ED0.m_active)
        g_widgetMgr.m_w6ED0.Release();
    switch (sel) {
    case 0:
    case 1:
    case 7:
        Func_7C210(sel);
        return;
    case 3: {
        int id = 0x84;
        g_widgetMgr.m_w6ED0.Setup(&g_fe_403680.x, 1, &id, &g_fe_403660.x, &g_fe_403668.x, &g_fe_403670.x, &g_fe_4A2C60.x, &g_fe_403690.x);
        break;
    }
    case 4: {
        int id = 0x85;
        g_widgetMgr.m_w6ED0.Setup(&g_fe_403680.x, 1, &id, &g_fe_403660.x, &g_fe_403668.x, &g_fe_403670.x, &g_fe_4A2C60.x, &g_fe_403690.x);
        break;
    }
    case 5: {
        int id = 0x86;
        g_widgetMgr.m_w6ED0.Setup(&g_fe_403680.x, 1, &id, &g_fe_403660.x, &g_fe_403668.x, &g_fe_403670.x, &g_fe_4A2C60.x, &g_fe_403690.x);
        break;
    }
    case 2: {
        int id = 0x88;
        g_widgetMgr.m_w6ED0.Setup(&g_fe_403680.x, 1, &id, &g_fe_403660.x, &g_fe_403668.x, &g_fe_403670.x, &g_fe_4A2C60.x, &g_fe_403690.x);
        break;
    }
    }
}

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// FUNCTION: 0x0007cc90
// Formats `format` with the two integers *args and *rest (each as "%d" in UTF-16) into `out`.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    char text[32];
    SNumberArg a, b;
    a.text = 0;
    sprintf(text, "%d", *args);
    Utf8ToUnicode(text, a.buf, 30);
    b.text = 0;
    sprintf(text, "%d", *rest);
    Utf8ToUnicode(text, b.buf, 30);
    WStrFormat(out, format, a.text ? a.text : a.buf, b.text ? b.text : b.buf, 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
CVec2 g_fe_403660(450.0f, 215.0f);                       // 0x00403660 (q33x: these six are vectors: they lie in the vectors' blocks)
CVec2 g_fe_403668(0.5f, 0.5f);                           // 0x00403668
CVec2 g_fe_403670(240.0f, 272.0f);                       // 0x00403670 (0x403678: the gap in front of the 16-byte colour)
CVec4F g_fe_403680(1.0f, 1.0f, 1.0f, 1.0f);              // 0x00403680
CVec2 g_fe_403690(1.0f, 1.0f);                           // 0x00403690
SVec2Init g_fe_403698Data(336.0f, 272.0f);               // 0x00403698
SVec2Init g_fe_4036A0Data(48.0f, 60.8f);                 // 0x004036A0
SVec2Init g_fe_4036A8Data[5] = {                         // 0x004036A8
    SVec2Init(0.0f, 0.0f), SVec2Init(0.25f, 0.5f), SVec2Init(0.25f, 0.0f), SVec2Init(0.0f, 0.5f), SVec2Init(0.5f, 0.0f),
};
SVec2Init g_fe_4036D0Data[5] = {                         // 0x004036D0
    SVec2Init(0.25f, 0.5f), SVec2Init(0.5f, 1.0f), SVec2Init(0.5f, 0.5f), SVec2Init(0.25f, 1.0f), SVec2Init(0.75f, 0.5f),
};
CVec2 g_fe_4A2C60(0.0f, 0.0f);                           // 0x004A2C60
CVec4F g_fe_4A2C70(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A2C70
// ==== end of data ====
