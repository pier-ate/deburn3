// The screen that picks one of the 100 crash junctions from a list ("1. <name>" ...), used by multiplayer crash modes.
// The code calls the junctions "vehicles" (g_crashEventIds, GetPickedCrashEvent).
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

// The file's own constants, in the game's order: none.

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
#include "frontend/flowviews.h"
#include "frontend/felobby.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "frontend/scrollbar.h"           // g_iconRects, g_feArrowTexture
#include "frontend/fesprite.h"          // Draw2DImage

// FUNCTION: 0x00073c60
// Leaves the current screen; called by the game modes.
void FeExitScreen()
{
    BeginScreenExit(true);
}


UTF16 *__fastcall FormatCrashEventText(int unused, int index);   // 0x00074680
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// Start contains the whole set-up of the scrolling menu (CB3ScrollVSelectComponent::Setup 0xE2D80, with the sprite
// allocation 0x1C1580 and SetupBar 0xFB810) as inlined code. The Start... helpers below are those functions written
// out again; see src/frontend/widgets/scrollvselect.cpp for the originals.
extern const float krLeftMenuArrowPositionX;  // 0x005718E0
extern const float krLeftRowX;  // 0x0057191C
extern const float krMenuLeftBarMidY;  // 0x00571970
extern const float krVSelectScrollArrowOffset;  // 0x0057190C
extern const float krScrollBarClearance;  // 0x00571950
extern const float krScrollListMenuExtentX;     // 0x005718C8 (scrollvselect.cpp's copy of the screen width)
extern const float krRowPitch;  // 0x005718AC the row pitch

static __forceinline CFeBlock *StartTakeBlock(CFeHeapLayer *l)
{
    // The heap must be reached through the layer, the used list through a pointer of its own.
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

// `offset` is the layer's byte offset in the layer table; must be so.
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
    // ONLY-MATCHING: the ternary decides nothing, both arms are the same.
    bar->invSize = CVec2(a > b ? 1.0f / size.x : 1.0f / size.x, 1.0f / size.y);
    float *range = (float *)&bar->m_28;     // both ends must go through one pointer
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
    float gain = w->Raw<MATCH_VOLATILE float>(0x4C);     // ONLY-MATCHING: volatile, so it is loaded before +0x44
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
    // true here, unlike in Setup 0xE2D80 itself; LayoutLabel below reads it.
    w->Raw<bool>(0x5A) = true;
    w->Raw<char>(0x59) = 3;
    w->Raw<int>(0x3C) = -1;
    w->Raw<float>(0x40) = krMenuLeftBarMidY - krRowPitch * 3.0f;
    w->Raw<float>(0x54) = -1.0f;
    for (int i = 0; i < w->Raw<char>(0x58); i++) {
        w->Raw<CFeSpriteDef *>(0x14 + i * 4) = StartNewSprite(tex, layer1 * sizeof(CFeHeapLayer));
        w->LayoutLabel(i);
    }
    layer *= sizeof(CFeHeapLayer);          // from here on the byte offset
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

static __forceinline void SetItem(CB3CrashJunctionSelectPage::Item *item, const UTF16 *text, bool locked)
{
    item->text = text;
    item->locked = locked;
}

// FUNCTION: 0x00073ce0 ?Start@CB3CrashJunctionSelectPage@@QAE_N_NHHH@Z
// Opens the screen: the 100 junctions (after an optional "random" row) with their texts and lock flags, the title
// (one of three, or with the number a + 1 in it), the menu bar and the prompts.
// `flag` adds the "random" row; (b, c) are the halves of the id that gets the cursor.
bool CB3CrashJunctionSelectPage::Start(bool flag, int a, int b, int c)
{
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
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
        UTF16 *text = FormatCrashEventText(0, i);
        m_texts[index] = text;
        SetItem(&m_items[index], text, IsLocked(i));
        const int *idw = (const int *)&g_crashEventIds[i];
        if (b == idw[0] && c == idw[1])
            m_04 = index;
        index++;
    }

    if (a == -1) {
        if (g_gameMode == 2) {
            if (g_twoPlayerMode != 3)
                g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x534 / 4]);
            else
                g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x538 / 4]);
        } else {
            g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x560 / 4]);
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
        g_widgetMgr.m_heading.SetText(0xE, buf);
    }
    StartSetList(&m_list, m_04, index);
    StartScrollSetup(&g_widgetMgr.m_scrollVSelect, &m_list, (CMenuItem *)&m_items[0], g_feFade.m_texDict.m_textureId);
#if defined(_M_IX86) && _MSC_VER < 1400
    // ONLY-MATCHING: never run and leaves no code, but decides the order of a sum above. Must stand behind the set-up.
    if (0) {
        StartSlideBar(&g_widgetMgr.m_scrollVSelect, 0.0f);
        StartSlideBar(&g_widgetMgr.m_scrollVSelect, 0.0f);
    }
#endif
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x111, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00074450
// The screen's update (virtual slot 0): while idle, Accept picks the entry (when it isn't locked),
// Back leaves, Up/Down move the cursor; the prompt bar shows the select button only for an unlocked entry.
void CB3CrashJunctionSelectPage::Update()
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
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (m_items[m_list.pos].locked) {
        unsigned __int64 mask = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;
        w.SetPrompts(mask, 3);
        g_sfx.PlayVertical();
    } else {
        unsigned __int64 mask = w.Raw<unsigned __int64>(0x10) | 0x10;
        w.SetPrompts(mask, 3);
        g_sfx.PlayVertical();
    }
}

// FUNCTION: 0x00074640
// The junction the screen has picked; entry 0 of a list with a "random" row is any unlocked one.
CgsID GetPickedCrashEvent(const SCrashEventPick *picker)
{
    if (picker->m_random) {
        if (picker->m_index == 0)
            return PickRandomCrashEvent();
        return g_crashEventIds[picker->m_index - 1];
    }
    return g_crashEventIds[picker->m_index];
}

// Takes `count` characters from the front-end text heap.
static __forceinline UTF16 *AllocFeText(int count)
{
    UTF16 *p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += count;
    return p;
}

// FUNCTION: 0x00074680
// Builds "<[-]index + 1>. <name>" in the front-end text heap and returns it; the name is text 0x5AD +
// index (0x47B for a negative index). The unused parameter must stay.
UTF16 *__fastcall FormatCrashEventText(int unused, int index)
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
