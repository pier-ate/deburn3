// The screen that picks one of the 100 crash junctions from a list ("1. <name>" ...): for a single crash event, for the crash
// games of two players and for each round of a crash party.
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
#include "frontend/crasheventpick.h"
#include "frontend/randomunlock.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include <stdio.h>
#include "cg1/unicode.h"
#include "vehicle/snapshotbuffer.h"
#include "frontend/flowviews.h"
#include "frontend/carpictures.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "frontend/scrollbar.h"           // g_iconRects, g_feSharedIconTextures
#include "frontend/fesprite.h"          // Draw2DImage

// FUNCTION: 0x00073c60
// Leaves the current screen; called by the game modes.
void FeExitScreen()
{
    BeginScreenExit(true);
}


UTF16 *__fastcall FormatCrashEventText(int unused, int index);   // 0x00074680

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
    CFeBlock *block = StartTakeBlock((CFeHeapLayer *)((char *)g_frontEndShared.m_spritePool.m_layers + offset));
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->nodeBytes = parent;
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
    CFeImageCtx *ctx = (CFeImageCtx *)spr->context;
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
                                        float width, float left, float right, const CVec4 *colour)
{
    CVec2 size(width, g_barHeight);
    // ONLY-MATCHING: the ternary decides nothing, both arms are the same.
    bar->invSize = CVec2(left > right ? 1.0f / size.x : 1.0f / size.x, 1.0f / size.y);
    float *range = (float *)&bar->drawData;     // both ends must go through one pointer
    range[0] = left;
    range[1] = right;
    bar->pos = *anchor - size * *pivot;
    bar->size = size;
    bar->colour = *colour;
    bar->draw = DrawFeBar;
}

// MoveBar 0xE32F0's body: the highlight bar `t` of the way along its slide.
static __forceinline void StartSlideBar(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->m_centreRow;
    CFeSpriteDef *row = w->m_labels[idx];
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    float base = krScrollListMenuExtentX;
    float slid = (top - base) * t + base;
    float diff = slid - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * krRowPitch + w->m_top);
    float gain = *(MATCH_VOLATILE float *)&w->m_pivotX;     // ONLY-MATCHING: volatile, so it is loaded before m_x
    float left = w->m_x - gain * rowTop;
    StartSetupBar((CFeSpriteSetup *)w->m_bar, &anchor, &pivot, 640.0f + diff, left, slid, &g_frontEndShared.m_white);
}

static __forceinline void StartScrollSetup(CB3ScrollVSelectComponent *w, CFeListPos *list, CMenuItem *items, int parent)
{
    int layer = w->m_layer;
    w->m_active = true;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    w->m_0B = false;
    int layer1 = layer + 1;
    w->m_maxTextWidth = width;
    w->m_arrowX = krLeftMenuArrowPositionX;
    w->m_x = krLeftRowX;
    float slide = 0.0f;
    w->m_pivotX = slide;
    w->m_rows = 7;
    w->m_list = list;
    w->m_items = items;
    // true here, unlike in Setup 0xE2D80 itself; LayoutLabel below reads it.
    w->m_showGreyed = true;
    w->m_centreRow = 3;
    w->m_shown = -1;
    w->m_top = krMenuLeftBarMidY - krRowPitch * 3.0f;
    w->m_pulseTime = -1.0f;
    for (int i = 0; i < w->m_rows; i++) {
        w->m_labels[i] = StartNewSprite(parent, layer1 * sizeof(CFeHeapLayer));
        w->LayoutLabel(i);
    }
    layer *= sizeof(CFeHeapLayer);          // from here on the byte offset
    w->m_upArrow = StartNewSprite(parent, layer);
    w->m_downArrow = StartNewSprite(parent, layer);
    float y = (float)(w->m_rows - 1) * krRowPitch * slide + w->m_top - krVSelectScrollArrowOffset;
    CVec4 colour;
    colour = g_frontEndShared.colour;
    if (w->m_list->pos == 0)
        colour = g_frontEndShared.m_dimmed;
    StartSetImage((CFeSprite *)w->m_upArrow, CVec2(w->m_arrowX, y), CVec2(0.5f, 0.5f), CVec2(17.0f, 9.0f), &colour,
                  g_feSharedIconTextures[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_frontEndShared.colour;
    float y2 = (float)(w->m_rows - 1) * krRowPitch + w->m_top;
    y2 += krVSelectScrollArrowOffset;
    if (w->m_list->pos == w->m_list->count - 1)
        colour2 = g_frontEndShared.m_dimmed;
    StartSetImage((CFeSprite *)w->m_downArrow, CVec2(w->m_arrowX, y2), CVec2(0.5f, 0.5f), CVec2(17.0f, 9.0f), &colour2,
                  g_feSharedIconTextures[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    w->m_bar = StartNewSprite(parent, layer);
    StartSlideBar(w, 0.0f);
}

static __forceinline void SetItem(CB3CrashJunctionSelectPage::Item *item, const UTF16 *text, bool locked)
{
    item->text = text;
    item->locked = locked;
}

// FUNCTION: 0x00073ce0 ?Start@CB3CrashJunctionSelectPage@@QAE_N_NHHH@Z
// Opens the screen: the 100 junctions (after an optional "random" row) with their texts and lock flags, the title
// (one of three, or "SELECT JUNCTION <round + 1>" for a round of a crash party; -1: none), the menu bar and the prompts.
// (idLow, idHigh) are the halves of the id of the junction that gets the cursor.
bool CB3CrashJunctionSelectPage::Start(bool withRandomRow, int round, int idLow, int idHigh)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_picked = 0;
    m_hasRandomRow = withRandomRow;
    // The rows.
    int index = 0;
    if (withRandomRow) {
        const UTF16 *any = g_textBank->strings[TEXT_RANDOM];
        m_texts[index] = any;
        index++;
        m_items[0].locked = false;
        m_items[0].text = any;
    }
    for (int i = 0; i < 100; i++) {
        UTF16 *text = FormatCrashEventText(0, i);
        m_texts[index] = text;
        SetItem(&m_items[index], text, IsCrashEventLocked(i));
        const int *idw = (const int *)&g_crashEventIds[i];
        if (idLow == idw[0] && idHigh == idw[1])
            m_picked = index;
        index++;
    }

    // The title.
    if (round == -1) {
        if (g_gameMode == GAMEMODE_MULTIPLAYER) {
            if (g_twoPlayerMode != MULTI_DOUBLE_IMPACT)
                g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_TEAM_CRUSH]);
            else
                g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_DOUBLE_IMPACT]);
        } else {
            g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_JUNCTION_SELECTION]);
        }
    } else {
        const UTF16 *fmt = g_textBank->strings[TEXT_SELECT_JUNCTION];
        int length = WStrLen(fmt);
        UTF16 *buf = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next = buf + length + 4;
        struct { UTF16 digits[0x1E]; const UTF16 *str; } roundText;
        char number[0x20];
        roundText.str = 0;
        sprintf(number, "%d", round + 1);
        Utf8ToUnicode(number, roundText.digits, 0x1E);
        WStrFormat(buf, fmt, roundText.str ? roundText.str : roundText.digits, 0, 0, 0);
        g_widgetMgr.m_heading.SetText(HEADING_MENU, buf);
    }
    // The scrolling menu.
    StartSetList(&m_list, m_picked, index);
    StartScrollSetup(&g_widgetMgr.m_scrollVSelect, &m_list, (CMenuItem *)&m_items[0], g_frontEndShared.m_spritePool.m_rootNode);
#if defined(_M_IX86) && _MSC_VER < 1400
    // ONLY-MATCHING: never run and leaves no code, but decides the order of a sum above. Must stand behind the set-up.
    if (0) {
        StartSlideBar(&g_widgetMgr.m_scrollVSelect, 0.0f);
        StartSlideBar(&g_widgetMgr.m_scrollVSelect, 0.0f);
    }
#endif
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00074450
// The screen's update (virtual slot 0): while idle, Accept picks the entry (when it isn't locked),
// Back leaves, Up/Down move the cursor; the prompt bar shows the select button only for an unlocked entry.
void CB3CrashJunctionSelectPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuAccept(0)) {
        int pos = m_list.pos;
        if (!m_items[pos].locked) {
            m_picked = pos;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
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
    CB3PromptsComponent &prompts = g_widgetMgr.m_prompts;
    if (m_items[m_list.pos].locked) {
        unsigned __int64 mask = prompts.m_prompts & ~0x10ULL;       // without HINT_CONTINUE
        prompts.SetPrompts(mask, PADARROW_UP_DOWN);
        g_sfx.PlayVertical();
    } else {
        unsigned __int64 mask = prompts.m_prompts | HINT_CONTINUE;
        prompts.SetPrompts(mask, PADARROW_UP_DOWN);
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
    UTF16 *p = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += count;
    return p;
}

// FUNCTION: 0x00074680
// Builds "<[-]index + 1>. <name>" in the front-end text heap and returns it; the name is text TEXT_CRASH_EVENT_NAME +
// index ("invalid game id" for a negative index). The unused parameter must stay.
UTF16 *__fastcall FormatCrashEventText(int unused, int index)
{
    const UTF16 *name = g_textBank->strings[index >= 0 ? index + TEXT_CRASH_EVENT_NAME : TEXT_LOBBY_INVALID_GAME_ID];
    UTF16 *buf = AllocFeText(WStrLen(name) + 6);
    UTF16 *out = buf;
    int number = index + 1;
    if (number < 0) {
        number = -number;
        *out++ = g_minusSign;
    }
    const UTF16 *separator = (const UTF16 *)L". ";
    out = IntToWStr(out, number, 0, 0);
    while (*out)
        out++;
    *out = *separator;
    while (*separator) {
        separator++;
        out++;
        *out = *separator;
    }
    const UTF16 *nameChar = name;
    while (*out)
        out++;
    *out = *nameChar;
    while (*nameChar) {
        nameChar++;
        out++;
        *out = *nameChar;
    }
    return buf;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
