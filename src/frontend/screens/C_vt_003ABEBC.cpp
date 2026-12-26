// Front-end car-select screen TU (config/tu_split.csv tu 189, 0x73CE0-0x74750; headers
// H1 H2 H3 H5 H4 H6). Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 195 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants195(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include <stdio.h>
#include "cg1/unicode.h"
#include "vehicle/netsnapshot.h"
#include "frontend/p17_fe.h"
#include "frontend/felobby.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "frontend/C_vt_003AB5D8.h"       // g_iconRects, g_feArrowTexture
#include "frontend/fesprite.h"          // Draw2DImage

// ---- screens_007.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00073c60
// Called from the game-mode code at 0x2628C.
void FeExitScreen()
{
    BeginScreenExit(true);
}
// ---- end of it ----


UTF16 *__fastcall FormatVehicleSlotText(int unused, int index);   // 0x00074680 (index=EDX)
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// esc483: Start expands CB3ScrollVSelectComponent::Setup 0xE2D80 completely, with the sprite Allocs
// (0x1C1580 free-list take), CFeSprite::SetImage, MoveBar(0) and CFeSpriteSetup::SetupBar 0xFB810 all
// inline; the only call left is Func_E3140 per row. The copies below follow src/frontend/widgets/
// C_vt_003AB588.cpp (Setup, SetupSetImage, SlideBar) and SetupBar; the inlined width reads 0x56A8CC where
// the out-of-line Setup reads 0x571890.
extern const float krLeftMenuArrowPositionX;  // 0x005718E0
extern const float krLeftRowX;  // 0x0057191C
extern const float krMenuLeftBarMidY;  // 0x00571970
extern const float krVSelectScrollArrowOffset;  // 0x0057190C
extern const float krScrollBarClearance;  // 0x00571950
extern const float krScrollListMenuExtentX;     // 0x005718C8 (C_vt_003AB588.cpp's copy of the screen width)
extern const float krRowPitch;  // 0x005718AC the row pitch

static __forceinline CFeBlock *StartTakeBlock(CFeHeapLayer *l)
{
    // matching (i3s): the heap through the layer, the used list through its own pointer
    CFeBlock *block = l->blocks.heap->freeList;
    if (!block)
        return 0;
    l->blocks.heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlockList *list = &l->blocks;
    CFeBlock *u = list->used;
    if (!u)
        block->next = 0;
    else {
        block->next = u;
        u->prev = block;
    }
    list->used = block;
    return block;
}

// m26w: the layer comes as its byte offset in the layer table (layer * sizeof(CFeHeapLayer)): once the caller turns its
// variable into the offset in place, the table is the base of the address as in the game (31 -> 25)
static __forceinline CFeSpriteDef *StartNewSprite(int parent, int offset)
{
    CFeBlock *block = StartTakeBlock((CFeHeapLayer *)((char *)g_feFade.m_texDict.m_layers + offset));
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

static __forceinline void StartSetList(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}

static __forceinline void StartSetImage(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                        const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    CFeImageCtx *ctx = (CFeImageCtx *)((char *)spr + 0x20);
    ((int *)ctx)[4] = (int)texture;
    ((int *)ctx)[5] = flags;
    CVec2 *uv = (CVec2 *)ctx;
    uv[0] = *uv0;
    uv[1] = *uv1;
    CVec2 off = size * pivot;
    spr->pos = pos - off;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

static __forceinline void StartSetupBar(CFeSpriteSetup *bar, const CVec2 *anchor, const CVec2 *pivot,
                                        float width, float a, float b, const CVec4 *colour)
{
    CVec2 size(width, g_barHeight);
    // matching (m38x, 25 -> 2): equal arms; the compare leaves no code, but `a` gets its register before the bar height
    bar->invSize = CVec2(a > b ? 1.0f / size.x : 1.0f / size.x, 1.0f / size.y);
    float *range = (float *)&bar->m_28;     // matching (i5s, 60 -> 37): both ends through one pointer
    range[0] = a;
    range[1] = b;
    bar->pos = *anchor - size * *pivot;
    bar->size = size;
    bar->colour = *colour;
    bar->draw = DrawFeBar;
}

// MoveBar 0xE32F0's body: the highlight bar `t` of the way along its slide.
static __forceinline void StartSlideBar(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->Raw<signed char>(0x59);
    CFeSpriteDef *row = w->Raw<CFeSpriteDef *>(0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    float base = krScrollListMenuExtentX;
    float slid = (top - base) * t + base;
    float diff = slid - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * krRowPitch + w->Raw<float>(0x40));
    float gain = w->Raw<MATCH_VOLATILE float>(0x4C);     // matching (k4s, 37 -> 31): loaded before +0x44
    float a = w->Raw<float>(0x44) - gain * rowTop;
    StartSetupBar(((CFeSpriteSetup *)w->Raw<void *>(0x38)), &anchor, &pivot, 640.0f + diff, a, slid, &g_feFade.m_white);
}

static __forceinline void StartScrollSetup(CB3ScrollVSelectComponent *w, CFeListPos *list, CMenuItem *items, int tex)
{
    int layer = w->Raw<short>(8);
    w->Raw<bool>(0xA) = true;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    w->Raw<bool>(0xB) = false;
    int layer1 = layer + 1;
    w->Raw<float>(0x50) = width;
    w->Raw<float>(0x48) = krLeftMenuArrowPositionX;
    w->Raw<float>(0x44) = krLeftRowX;
    float slide = 0.0f;
    w->Raw<float>(0x4C) = slide;
    w->Raw<char>(0x58) = 7;
    w->Raw<CFeListPos *>(0xC) = list;
    w->Raw<CMenuItem *>(0x10) = items;
    // esc632 behaviour fix: true here, unlike Setup 0xE2D80's false (the game's Start stores
    // `mov byte ptr [0x550c16], 1` at 0x73F7B, w = 0x550BBC, before the Func_E3140 row loop, which reads it).
    w->Raw<bool>(0x5A) = true;
    w->Raw<char>(0x59) = 3;
    w->Raw<int>(0x3C) = -1;
    w->Raw<float>(0x40) = krMenuLeftBarMidY - krRowPitch * 3.0f;
    w->Raw<float>(0x54) = -1.0f;
    for (int i = 0; i < w->Raw<char>(0x58); i++) {
        w->Raw<CFeSpriteDef *>(0x14 + i * 4) = StartNewSprite(tex, layer1 * sizeof(CFeHeapLayer));
        w->Func_E3140(i);
    }
    layer *= sizeof(CFeHeapLayer);          // m26w: from here on the byte offset
    w->Raw<CFeSpriteDef *>(0x30) = StartNewSprite(tex, layer);
    w->Raw<CFeSpriteDef *>(0x34) = StartNewSprite(tex, layer);
    float y = (float)(w->Raw<char>(0x58) - 1) * krRowPitch * slide + w->Raw<float>(0x40) - krVSelectScrollArrowOffset;
    CVec4 colour;
    colour = g_feFade.colour;
    if (w->Raw<CFeListPos *>(0xC)->pos == 0)
        colour = g_feFade.m_highlight;
    StartSetImage((CFeSprite *)w->Raw<CFeSpriteDef *>(0x30), CVec2(w->Raw<float>(0x48), y), CVec2(0.5f, 0.5f), CVec2(17.0f, 9.0f), &colour,
                  g_feArrowTexture[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_feFade.colour;
    float y2 = (float)(w->Raw<char>(0x58) - 1) * krRowPitch + w->Raw<float>(0x40);
    y2 += krVSelectScrollArrowOffset;
    if (w->Raw<CFeListPos *>(0xC)->pos == w->Raw<CFeListPos *>(0xC)->count - 1)
        colour2 = g_feFade.m_highlight;
    StartSetImage((CFeSprite *)w->Raw<CFeSpriteDef *>(0x34), CVec2(w->Raw<float>(0x48), y2), CVec2(0.5f, 0.5f), CVec2(17.0f, 9.0f), &colour2,
                  g_feArrowTexture[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    w->Raw<CFeSpriteDef *>(0x38) = StartNewSprite(tex, layer);
    StartSlideBar(w, 0.0f);
}

static __forceinline void SetItem(C_vt_003ABEBC::Item *item, const UTF16 *text, bool locked)
{
    item->text = text;
    item->locked = locked;
}

// FUNCTION: 0x00073ce0 ?Start@C_vt_003ABEBC@@QAE_N_NHHH@Z (m38x 25 -> MATCH, 69 builds: the zero and the pitch follow from the bar's tail: `a` had to be coloured before g_barHeight, one more use in equal arms does it (StartSetupBar, 25 -> 2); three never-run bar slides in front are the symbols that turn the row loop's two addresses (2 -> 0). HISTORY: m35x 25 unchanged, 12 builds: dead reads of the table, the offset or the pitch 25, the row offset in front of the loop under two names 145. m31w 25 unchanged, 22 builds: 190 to 640 more symbols (rule 211, 66 to 221 dead locals) turn the row loop's two addresses: 23, so an inlined layer of the original is missing; nothing turns XMM4 / XMM5 (names, zero and pitch declared, read or used otherwise 25-107). m26w 31 -> 25, 30 builds: `layer` becomes the byte offset in place after the row loop; left: the row loop's two addresses (`layer1` in place is folded into layer * 16 + 16, 145) and pitch / zero in each other's XMM5 / XMM4 (slide as a parameter, literal, re-read, declared earlier: 25-54). m22w 31 unchanged, 17 builds: never-run StartNewSprite / StartSlideBar / StartScrollSetup in front and the layer offsets as locals in four orders, all 31. k4s 37 -> 31: volatile read of the bar's gain fixes
// the tail; left: XMM4/XMM5 exchanged between the zero and the pitch, the index order in the four block takes. i3s 127 -> 60: the early pop after sprintf is the
// NEXT callee's aligned entry (Utf8ToUnicode holds an 8-aligned object: ALIGN_NEED in the driver, 116; the whole-program
// link scored 116 already); the row entry through SetItem, the taken block's heap / used list through two pointers, the
// bar's vectors in MoveBar's order (60). Left: [edx+eax+4] index order in the four block takes (9 address forms, no
// change) and the bar tail (gain kept in a register, 21 forms no change). i2d 127 unchanged, 33 forms: the game pops sprintf's arguments at once, no form of the call does that here. h15d 127 unchanged, 12 forms (gain / a products, index order, locked / text order): the game cleans the stack right after sprintf here and in 0x57040 only, cause unknown. h11d 326 -> 127: the menu set-up in the form of the matched Setup 0xE2D80 (SetImage takes its vectors by const reference, MoveBar as its own inline), the list through StartSetList, items by index, driver escapes &g_feArrowTexture. Left: `add esp,0xc` right after sprintf, the bar tail's XMM homes. Older: w52i: returns bool true as the game (`mov al,1` at 0x74441 before the epilogue; callers 0x6A11C / 0x6B3EC / 0x6B469 / 0x6B557 / 0x6C8F5 ignore AL, 0x6A11C is `call; pop esi; ret`), return type in the decorated name; w52d 571 -> 456 (insns 460 vs 466): StartSetImage takes pivot and size as FOUR FLOATS (CVec2 is align(8): by-value C2719) and builds its CVec2s inside, instead of const CVec2 * to the caller's locals: the pointer form kept both locals in stack memory (+0x28/+0x2c temps) where the game folds the (17,9)/(0.5,0.5) constants into XMM; scalar `pos` gave the same code (left as a pointer). Left: sprintf pop (`add esp,0xc` before push 0x1e), the zero register EDI/EBX in the Alloc compares (`cmp ecx,edi` vs ours `test`), index slot [esp+0x14] (game) vs [esp+0x10], XMM numbering/scheduling in the bar tail. w49u 602 -> 571: the `t.empty[0] = 0` store dropped (the game stores only t.str = 0 before sprintf; Utf8ToUnicode writes the terminator); no effect: the real Utf8ToUnicode leaf in the driver, PIN_FUNC(sprintf) as screens_019's driver, a named `nil` pointer for the Alloc compares (const-folded), count stored before pos (597, worse); left: the game pops sprintf's 12 bytes at once (`add esp,0xc` before `push 0x1e`) while ours defers it to one `add esp,0x10` after Utf8ToUnicode (lea offsets +0xC), the zero register EDI in the Alloc compares (ours keeps (layer+1)*16 in EDI, the game in [esp+0x18]). w23d: returning bool (header screenmgr.h `bool Start(..)` + 3 driver stand-ins in flow_014/flow_018/C_vt_003AC1F0) 602 -> 598 only; an uninitialised first argument for FormatVehicleSlotText(dummy, i) loads ECX from a slot (607); the zero register: the game uses EDI (xor edi,edi) for the Alloc compares after `this` is spilled; older: esc483 1476 -> 603: Setup 0xE2D80 expanded through the TU-local StartScrollSetup copy (Allocs, SetImage, MoveBar(0), SetupBar all inline, Func_E3140 the only call; conv now SAME), one SetText per title arm with g_textBank in a local (the game tail-merges the calls), IsLocked, `index` is the one counter from the start, the id compared as two dwords; left: the ECX the game leaves unset for FormatVehicleSlotText's dummy (ours xor ecx), tex spilled/layer in EBX vs ours swapped, the game's 0 register (EDI) in the Alloc compares, SetImage size stores +0xC before +8, MoveBar's t=0 read from .rdata while slide is XMM4; the trailing `mov al, 1` suggests Start returns bool (0x6A121 caller tail); id (b, c) is really one CgsID param (callers push a 64-bit pair))
// w61b 452 -> 397 (insns 467 vs 466): (1) StartScrollSetup keeps `int layer1 = layer + 1` as its own local for the row
// Allocs: VC otherwise folds (layer + 1) * 16 into layer * 16 + 16 and holds layer * 16 in EDI, which pushed the zero
// register into EBX across the whole function (the game keeps `layer` in EBX, shifts layer1 per use and re-zeroes EDI
// inside each inlined Alloc): 452 -> 433; (2) harness: Func_E3140's stand-in clobbers only XMM0-3/ECX/EDX (the game's
// body writes no more: xmmclobber.py) through a call-free noinline __asm helper instead of the opaque g_ssClob(), so the
// pitch and zero stay in XMM across the row loop as the game's: 433 -> 409 (a store through an unknown pointer in the
// stand-in turned its `this` into ECX: conv DIFF); (3) harness: PIN_FUNC(FormatVehicleSlotText) dropped, the real body is
// in the TU and LTCG gives it EDX only (conv SAME) with no `xor ecx,ecx`: 409 -> 397. Left: sprintf pop (`add esp,0xc`
// before `push 0x1e`), tex in ECX (game) vs EDX, XMM numbering of pitch/zero (game XMM5/XMM4, ours XMM7), the arrow
// images' CVec2 temp stores and the size constants' load positions.
// Opens the car-select screen: the 100 vehicle slots (plus the optional "any" row) with their
// texts and lock flags, the title ("Select a car" or "Car n"), the menu bar and the prompts.
// `flag` adds the "any" row first; `id` (b, c) is the vehicle that gets the cursor.
bool C_vt_003ABEBC::Start(bool flag, int a, int b, int c)
{
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    m_04 = 0;
    m_08[0] = flag;
    int index = 0;
    if (flag) {
        const UTF16 *any = g_textBank->strings[0xB2C / 4];
        m_texts[index] = any;
        index++;
        m_items[0].locked = false;
        m_items[0].text = any;
    }
    for (int i = 0; i < 100; i++) {
        UTF16 *text = FormatVehicleSlotText(0, i);
        m_texts[index] = text;
        SetItem(&m_items[index], text, IsLocked(i));
        const int *idw = (const int *)&g_vehicleIds[i];
        if (b == idw[0] && c == idw[1])
            m_04 = index;
        index++;
    }

    if (a == -1) {
        if (g_gameMode == 2) {
            if (g_fe_463AFC != 3)
                g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x534 / 4]);
            else
                g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x538 / 4]);
        } else {
            g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x560 / 4]);
        }
    } else {
        const UTF16 *fmt = g_textBank->strings[0x2C90 / 4];
        int length = WStrLen(fmt);
        UTF16 *buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next = buf + length + 4;
        struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
        char number[0x20];
        t.str = 0;
        sprintf(number, "%d", a + 1);
        Utf8ToUnicode(number, t.empty, 0x1E);
        WStrFormat(buf, fmt, t.str ? t.str : t.empty, 0, 0, 0);
        g_widgetMgr.m_w0A98.SetText(0xE, buf);
    }
    // esc483 behaviour fix: the game sets the list position/count before the menu set-up (0x73EB9..0x73EF1:
    // pos = the picked entry, count = rows written); the draft passed m_list unset.
    StartSetList(&m_list, m_04, index);
    StartScrollSetup(&g_widgetMgr.m_w0C8C, &m_list, (CMenuItem *)&m_items[0], g_feFade.m_texDict.m_textureId);
#if defined(_M_IX86) && _MSC_VER < 1400
    // matching (m38x, moved here by o4x, 2 -> 0): never run and no code; 2 or 3 slides behind the set-up give the row loop's layer offset a
    // symbol number that puts the layer table first in the sum (rule 211). In front of it they also move `layer` itself (0 -> 6).
    if (0) {
        StartSlideBar(&g_widgetMgr.m_w0C8C, 0.0f);
        StartSlideBar(&g_widgetMgr.m_w0C8C, 0.0f);
    }
#endif
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x00074450
// (esc67: matches once Func_D5DA0 takes the mask as one unsigned __int64: the lo-then-hi loads follow from the u64 local)
// Car-select screen update (virtual slot 0): while idle, Accept picks the entry (when it isn't locked),
// Back leaves, Up/Down move the cursor; the prompt overlay then shows the entry's lock state.
void C_vt_003ABEBC::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuAccept(0)) {
        int pos = m_list.pos;
        if (!m_items[pos].locked) {
            m_04 = pos;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
        return;
    }
    if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else {
        if (!g_game.input.MenuDown(0))
            return;
        if (!m_list.Next())
            return;
    }
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (m_items[m_list.pos].locked) {
        unsigned __int64 mask = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;
        w.Func_D5DA0(mask, 3);
        g_sfx.Func_141400();
    } else {
        unsigned __int64 mask = w.Raw<unsigned __int64>(0x10) | 0x10;
        w.Func_D5DA0(mask, 3);
        g_sfx.Func_141400();
    }
}

// FUNCTION: 0x00074640
// The vehicle the screen has picked; entry 0 of the random list is "any unlocked vehicle".
CgsID GetPickedVehicle(const SVehiclePick *picker)
{
    if (picker->m_random) {
        if (picker->m_index == 0)
            return PickRandomUnlocked();
        return g_vehicleIds[picker->m_index - 1];
    }
    return g_vehicleIds[picker->m_index];
}

// Takes `count` characters from the front-end text heap (inline in FormatVehicleSlotText; ddc's form).
static __forceinline UTF16 *AllocFeText(int count)
{
    UTF16 *p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += count;
    return p;
}

// FUNCTION: 0x00074680 (index arrives in EDX via a __fastcall dummy first param: PIN_FUNC in the driver; esc245: ddc's AllocFeText/WStrLen form)
// Builds "<[-]index + 1>. <name>" in the front-end text heap and returns it; the name is text 0x5AD +
// index (0x47B for a negative index).
UTF16 *__fastcall FormatVehicleSlotText(int unused, int index)
{
    const UTF16 *name = g_textBank->strings[index >= 0 ? index + 0x5AD : 0x47B];
    UTF16 *buf = AllocFeText(WStrLen(name) + 6);
    UTF16 *p = buf;
    int number = index + 1;
    if (number < 0) {
        number = -number;
        *p++ = g_minusSign;
    }
    const UTF16 *s = (const UTF16 *)L". ";
    p = IntToWStr(p, number, 0, 0);
    while (*p)
        p++;
    *p = *s;
    while (*s) {
        s++;
        p++;
        *p = *s;
    }
    const UTF16 *n = name;
    while (*p)
        p++;
    *p = *n;
    while (*n) {
        n++;
        p++;
        *p = *n;
    }
    return buf;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
