// Online screen C_vt_003ABFAC (config/tu_split.csv tu 246, 0x90FC0-0x92160, .CRT$XCU segment 235:
// headers H1 H2 H3 H5 H4 H6 H7).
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
#include "core/consts/highlightfade.h"
#include "frontend/online/screens_C_vt_003ABFAC.h"
#include <stdio.h>
#include <string.h>
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"          // SLobbyAccount
#include "frontend/menuflow.h"          // g_menuFlow (the account form is its state at +0x830)
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/screenmgr.h"
#include "frontend/textpanel.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fesprite.h"          // Draw2DImage
#include "frontend/online/screens_C_vt_003ABF04.h"      // g_feFade.m_strings.m_next
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 248 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMessageTextHeight = 26.0f;

const CVec2 kCaptionPosition(krMenuTotalWidth * 0.5f, 120.0f);          // 0x00404D30 320
const CVec2 kCaptionPivot(0.5f, 0.0f);                                  // 0x00404D38
const CVec2 kPanelAnchor(64.0f, 112.0f);                                // 0x00404D40
const CVec2 kPanelSize(512.0f, 64.0f);                                  // 0x00404D48

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants248(float r) { return r * krPopupWidth; }

extern const float krOnlineDownArrowAnchorX;  // 0x00571968
extern const float krLobbyLabelPivotX;  // 0x00571920
extern const float krScrollLobbyAnchorY;  // 0x005718A4
extern const float krRowPitch;  // 0x005718AC the row pitch
extern const float krVSelectScrollArrowOffset;  // 0x0057190C
extern const float krScrollBarClearance;  // 0x00571950
extern const float krScrollListMenuExtentX;     // 0x005718C8 (C_vt_003AB588.cpp's copy of the screen width)
extern CVec2 g_fe_4A2ED0;               // 0x004A2ED0 (0, 0)

// The text box and the panel behind it (.data constants at 0x404D30..0x404D4C).

// A field of widget `w` by offset. A macro, not CFeWidget::Raw<T>: in a function this large VC stops expanding the
// template member and calls it out of line, the game has none of those calls (i6o).
#define WIDGET_AT(T, off) (*(T *)((char *)w + (off)))

// CFeTexDict::Alloc (0x1C6850) expanded in place at every site of Activate, in the two forms that give the game's
// address arithmetic: the block taken through the layer (the row loop), or through the layer's block list.
static __forceinline CFeBlock *TakeLayerBlock(CFeHeapLayer *l)
{
    CFeBlock *block = l->blocks.heap->freeList;
    if (!block)
        return 0;
    l->blocks.heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlockList *list = &l->blocks;
    CFeBlock *used = list->used;
    if (!used)
        block->next = 0;
    else {
        block->next = used;
        used->prev = block;
    }
    list->used = block;
    return block;
}

static __forceinline CFeBlock *TakeListBlock(CFeBlockList *list)
{
    CFeBlock *block = list->heap->freeList;
    if (!block)
        return 0;
    list->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *used = list->used;
    if (!used)
        block->next = 0;
    else {
        block->next = used;
        used->prev = block;
    }
    list->used = block;
    return block;
}

static __forceinline CFeSpriteDef *NewRowSprite(int parent, int layer)
{
    CFeTexDict &dict = g_feFade.m_texDict;  // p8x: here and in NewSprite (Activate 5 without: base / index order of the layer address)
    CFeSpriteDef *spr = (CFeSpriteDef *)(TakeLayerBlock(&dict.m_layers[layer]) + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

static __forceinline CFeSpriteDef *NewSprite(int parent, int layer)
{
    CFeTexDict &dict = g_feFade.m_texDict;
    CFeSpriteDef *spr = (CFeSpriteDef *)(TakeListBlock(&dict.m_layers[layer].blocks) + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}

static __forceinline void SetItem(COnlineScreen3ABFAC::SItem *item, const unsigned short *text, bool enabled)
{
    item->text = text;
    item->enabled = enabled;
}

// CFeSprite::SetImage with the Draw2DImage callback, expanded in place (as in src/frontend/screens/C_vt_003ABEBC.cpp).
static __forceinline void SetImageHere(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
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

// CFeSpriteSetup::SetupBar (0xFB810) expanded in place. The reciprocals are taken from the parameters, not from
// `size`: the game loads 1.0 afresh for each of the two divisions (0x91562, 0x915ED; 82 -> 22).
static __forceinline void SetupBarHere(CFeSpriteSetup *bar, const CVec2 *anchor, const CVec2 *pivot,
                                       float width, float a, float b, const CVec4 *colour)
{
    CVec2 size(width, g_barHeight);
    // m56x: one assignment, as in SetupBar itself. g_barHeight is escaped in the whole-program link (SetupBar matches only
    // like that), so a read of it behind the store of invSize.x is a second load there: 64 (m39x's word-by-word copy).
    bar->invSize = CVec2(1.0f / width, 1.0f / g_barHeight);
    float *lo = (float *)&bar->m_28;        // m39x: a store through a pointer of its own stays in front of the later ones
    bar->m_2C = b;
    *lo = a;
    bar->pos = *anchor - size * *pivot;
    bar->size = size;
    // m56x: a pointer of its own again: every earlier store gets one more successor in the scheduler, which puts the store of
    // invSize.x (priority 26 -> 27) in front of the second division (26), as in the game (6 without it).
    CVec4 *to = &bar->colour;
    to->v = colour->v;
    bar->draw = DrawFeBar;
}

// CB3ScrollVSelectComponent::MoveBar expanded in place (the same body as src/frontend/widgets/C_vt_003AB588.cpp).
static __forceinline void SlideBarHere(CB3ScrollVSelectComponent *w, float t)
{
    int idx = WIDGET_AT(signed char, 0x59);
    CFeSpriteDef *row = WIDGET_AT(CFeSpriteDef *, 0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    float base = krScrollListMenuExtentX;
    float slid = (top - base) * t + base;
    float diff = slid - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * krRowPitch + WIDGET_AT(float, 0x40));
    float a = WIDGET_AT(float, 0x44);
    a -= WIDGET_AT(float, 0x4C) * rowTop;
    SetupBarHere((CFeSpriteSetup *)WIDGET_AT(void *, 0x38), &anchor, &pivot, diff + 640.0f, a, slid,
                 &g_feFade.m_white);       // m20s: 0x557990 under the name the rest of this file uses (16 -> 14)
}

// CFeSpriteSetup::SetupPanelEx (0xFAD30) expanded in place (the same body as src/frontend/widgets/C_vt_003AB538.cpp).
static __forceinline void SetupPanelExInline(CFeSpriteSetup *p, const CVec2 *anchor, const CVec2 *pivot,
                                             const CVec2 *size, int a, int b)
{
    p->invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    p->m_28 = a;
    *(int *)&p->m_2C = b;
    p->pos = *anchor - *size * *pivot;
    p->size = *size;
    p->colour = g_feFade.m_white;
    p->draw = DrawFePanelEx;
}

// frontend/textpanel.h's BuildText and ShowTextPanel (mode true) with SetupPanelEx expanded too (0x916C2..0x91994):
// the text box on the text-panel widget and the panel sprite behind it. `width` is by value here: the game loads it
// before the branch on Activate's `b`.
static __forceinline bool BuildPromptText(C_vt_003AB550 *w, const CVec2 *textPos, const CVec2 *textPivot,
                                          const unsigned short *text, float height, float width, int a, int b)
{
    w->m_active = true;
    w->m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    g_feTextBoxParams.offset = CVec2(0.0f, 0.0f);
    g_feTextBoxParams.font = g_graphicsManager.m_font;
    g_feTextBoxParams.scale = 1.0f;
    g_feTextBoxParams.size = height;
    g_feTextBoxParams.a = -1;
    g_feTextBoxParams.b = -1;
    WIDGET_AT(CFeSpriteDef *, 0x30) = NewSprite(root, w->m_layer + 1);
    WIDGET_AT(CFeSpriteDef *, 0x30)->SetupTextBox(width, textPos, textPivot, &g_feFade, text, &g_feTextBoxParams, a, b);
    WIDGET_AT(void *, 0x34) = 0;
    return true;
}

static __forceinline bool ShowPromptBox(C_vt_003AB550 *w, int flags, const CVec2 *textPos, const CVec2 *textPivot,
                                        const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                                        const unsigned short *text, float height)
{
    int root = g_feFade.m_texDict.m_textureId;
    bool ok = BuildPromptText(w, textPos, textPivot, text, height, size->x, 3, 0);
    CFeSpriteSetup *panel = (CFeSpriteSetup *)NewSprite(root, w->m_layer);
    WIDGET_AT(CFeSpriteSetup *, 0x34) = panel;
    SetupPanelExInline(panel, anchor, pivot, size, flags | 0x18, 0);
    return ok;
}

// m4p (16): the bar's stores through a range pointer 25, AssignRef 33, other orders 76-164, eight places for BLOCK_BORDER 62-95.
// m10l (16): 46 more forms of SetupBarHere's stores and arguments (volatile, border, AssignRef, order) 16-164.
// FUNCTION: 0x00090fc0 ?Activate@COnlineScreen3ABFAC@@ (MATCH m39x 14 -> 0, three changes in SetupBarHere computed with
// tools/schedorder.py: priority = height + number of successors, ties by source order. NOT in the whole-program link:
// 64 there (14 before), the two loads of 1.0f are joined in XMM7; cause open, not the symbol pad (0 at all 64). History: i6o 918 -> 16, with one behaviour fix (the down
// arrow's y): the set-up of the matched Setup 0xE2D80, block takes with the early return, the row sprite through a
// pointer array, no Raw<T> calls, the box width by value, the reciprocals from the parameters; harness: the real
// SetupTextBox (XMM0-5 only) and Func_E3140's clobbers. Then left, both in the bar: the place of `divss xmm6,xmm5`
// and of `[eax+0x28] = a`. Older: 942 (w34a, was 1133; skeleton 366 -> 314, insns 533 -> 579, game 613): SetupPanelEx (ShowPromptBox) and SetupBar (SetupBarHere) expanded in place as the game does (1133 -> 1042), the five-text heap loop as `int n = 0; do {..} while (n < 5)` (a for loop is fully unrolled, the game's stays rolled `mov esi,5 .. dec esi; jne`: 1042 -> 982), the six list items through their own `SItem *` locals (950), the row sprites through a `CFeSpriteDef **` base (the game indexes [edi*4+abs], not a walked pointer: 942); left: the heap-loop / list-pos stores order (game stores m_pos/m_count first), `lea eax,&m_pos` before `lea ecx,m_items`, the first arrow image's colour/y evaluation order, the shared panel tail of the two ShowPromptBox arms. Earlier: structure, callees, conventions, frame (and esp,-16, sub esp,0x28), the five inlined Allocs and both text-box arms follow the disassembly; ~590 diff lines are register homes/schedule (game: heap loop counter in ESI, widget constants hoisted into XMM5/XMM1 before the Alloc loop, `this` fields written in a different order); tried: heap pointer local vs += form, inline Alloc stand-in + -inlT90 harness link, two ShowTextPanel arms; esc625: `g_feFade.m_strings.m_next += 0x20` on the global (esc624) gives the game's copy-then-add in both heap blocks, 1188 -> 1133)
// Makes this the current screen: the five room names (from the lobby, or the account form's name when `a`),
// the list widget over them and the text box on its panel (`b` picks the prompt text). this = EBX.
bool COnlineScreen3ABFAC::Activate(bool a, bool b)
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    int n = 0;
    do {
        unsigned short *p = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        m_text[n++] = p;
    } while (n < 5);
    unsigned short *p = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_name = p;
    if (a) {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3DA]);
        Utf8ToUnicode((const char *)&g_menuFlow + 0x854, m_name, 0x20);
    } else {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x40B]);
    }
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    for (int i = 0; i < 5; i++)
        Utf8ToUnicode(g_netSession.m_lobby.m_rooms[i], m_text[i], 0x20);

    SetListPos((CFeListPos *)&m_pos, 0, 6);
    SetItem(&m_items[0], m_text[0], false);
    SetItem(&m_items[1], m_text[1], false);
    SetItem(&m_items[2], m_text[2], false);
    SetItem(&m_items[3], m_text[3], false);
    SetItem(&m_items[4], m_text[4], false);
    SetItem(&m_items[5], g_textBank->strings[0x3FC], false);

    // CB3ScrollVSelectComponent::Setup (0xE2D80, frontend/widgets/C_vt_003AB588.cpp) expanded: five rows, the third
    // selected, centred labels.
    CB3ScrollVSelectComponent *w = &g_widgetMgr.m_w0C8C;
    CFeListPos *list = (CFeListPos *)&m_pos;
    int tex = g_feFade.m_texDict.m_textureId;
    WIDGET_AT(bool, 0xA) = true;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    WIDGET_AT(bool, 0xB) = false;
    int layer = WIDGET_AT(short, 8);
    int rowLayer = layer + 1;
    WIDGET_AT(float, 0x50) = width;
    WIDGET_AT(float, 0x48) = krOnlineDownArrowAnchorX;
    WIDGET_AT(float, 0x44) = krLobbyLabelPivotX;
    WIDGET_AT(float, 0x4C) = 0.5f;
    WIDGET_AT(char, 0x58) = 5;
    WIDGET_AT(CFeListPos *, 0xC) = list;
    WIDGET_AT(void *, 0x10) = m_items;
    WIDGET_AT(bool, 0x5A) = false;
    WIDGET_AT(char, 0x59) = 2;
    WIDGET_AT(int, 0x3C) = -1;
    WIDGET_AT(float, 0x40) = krScrollLobbyAnchorY - krRowPitch * 2.0f;
    WIDGET_AT(float, 0x54) = -1.0f;
    CFeSpriteDef **rowSprites = &WIDGET_AT(CFeSpriteDef *, 0x14);
    for (int i = 0; i < WIDGET_AT(char, 0x58); i++) {
        rowSprites[i] = NewRowSprite(tex, rowLayer);
        w->Func_E3140(i);
    }
    WIDGET_AT(CFeSpriteDef *, 0x30) = NewSprite(tex, layer);
    WIDGET_AT(CFeSpriteDef *, 0x34) = NewSprite(tex, layer);
    CVec4 colour;
    colour = g_feFade.colour;
    float y = (float)(WIDGET_AT(char, 0x58) - 1) * krRowPitch * 0.0f + WIDGET_AT(float, 0x40) - krVSelectScrollArrowOffset;
    if (WIDGET_AT(CFeListPos *, 0xC)->pos == 0)
        colour = g_feFade.m_highlight;
    SetImageHere((CFeSprite *)WIDGET_AT(CFeSpriteDef *, 0x30), CVec2(WIDGET_AT(float, 0x48), y), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour, g_feArrowTexture[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_feFade.colour;
    // i6o behaviour fix: the down arrow sits below the LAST row, no `* 0.0f` as for the up arrow (0x91447: mulss pitch;
    // addss [+0x40]; addss [0x57190C]); the draft put it over the top row (the same slip as esc473's in Setup).
    float y2 = (float)(WIDGET_AT(char, 0x58) - 1) * krRowPitch + WIDGET_AT(float, 0x40);
    y2 += krVSelectScrollArrowOffset;
    if (WIDGET_AT(CFeListPos *, 0xC)->pos == WIDGET_AT(CFeListPos *, 0xC)->count - 1)
        colour2 = g_feFade.m_highlight;
    SetImageHere((CFeSprite *)WIDGET_AT(CFeSpriteDef *, 0x34), CVec2(WIDGET_AT(float, 0x48), y2), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour2, g_feArrowTexture[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    WIDGET_AT(CFeSpriteDef *, 0x38) = NewSprite(tex, layer);
    SlideBarHere(w, 0.0f);

    if (b)
        ShowPromptBox(&g_widgetMgr.m_w4A30, 3, &kCaptionPosition, &kCaptionPivot, &kPanelAnchor, &g_fe_4A2ED0, &kPanelSize,
                      g_textBank->strings[0x415], krMessageTextHeight);
    else
        ShowPromptBox(&g_widgetMgr.m_w4A30, 3, &kCaptionPosition, &kCaptionPivot, &kPanelAnchor, &g_fe_4A2ED0, &kPanelSize,
                      g_textBank->strings[0x3FB], krMessageTextHeight);
    m_state = 0;
    m_flag = a;
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}

// FUNCTION: 0x000919f0 ?Slot0@COnlineScreen3ABFAC@@UAEXXZ
// Per-frame update in phase 5. State 0: the keyboard cursor (up/down move, accept on the last entry opens
// the keyboard, back leaves); 1: the keyboard (d-pad moves, accept selects, the shoulder buttons change
// page, back closes it); 2: waits for the lobby request (success leaves, failure shows the error prompt);
// 3: the error prompt. this = EBP.
void COnlineScreen3ABFAC::Slot0()
{
    CONV_ALIGN_NEED();                  // the original realigns (`and esp,-8`) with no local of its own
    if (g_feFade.m_phase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    switch ((unsigned char)m_state) {
    case 3:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 0;
        return;
    case 0:
        if (g_game.input.MenuUp(0) && ((CFeListPos *)&m_pos)->Prev())
            return;
        if (g_game.input.MenuDown(0) && ((CFeListPos *)&m_pos)->Next())
            return;
        if (g_game.input.MenuAccept(0)) {
            if (m_pos != 5)
                return;
            m_state = 1;
            w.Func_CDDD0(true, 0);
            w.Func_D0120(0x280);
            w.SetText(m_name, false);
            *(int *)&w.m_320C[0] = 0x11;
            return;
        }
        if (g_game.input.MenuBack(0))
            OnlineScreenBack(3);
        return;
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            CloseCursor();
        }
        return;
    }
    case 2:
        CLobbyClient *lobby = &g_netSession.m_lobby;    // a virtual call (slot 3), not devirtualised
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            OnlineScreenAccept();
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            if (code != -7) {
                m_state = 3;
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
            g_feFade.m_result = 0x22;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
        }
        return;
    }
}

// FUNCTION: 0x00091f10 ?ConfirmName@COnlineScreen3ABFAC@@
// The name was typed (state 1): converts it, checks its length (4..16) and that it does not start with
// a digit, then registers the account (when the form was filled in) and waits (state 2), or shows the
// error prompt (state 3). this = EBX.
void COnlineScreen3ABFAC::ConfirmName()
{
    if (m_state != 1)
        return;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    char gender[2];
    char born[9];
    char name[0x10];
    UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4), name, 0x10);
    Utf8ToUnicode(name, m_name, 0x20);
    if (strlen(name) > 0x10 || strlen(name) < 4) {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        FeSetPrompt(2, g_textBank->strings[0x3D4], 0, false);
        return;
    }
    if (name[0] >= '0' && name[0] <= '9') {
        m_state = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        FeSetPrompt(2, g_textBank->strings[0x3D5], 0, false);
        return;
    }
    if (m_flag) {
        char *form = (char *)&g_menuFlow;
        _snprintf(born, 9, "%4d%02d%02d", *(int *)(form + 0x850), *(int *)(form + 0x848), *(int *)(form + 0x84C));
        *(short *)gender = *(unsigned char *)(form + 0x91C) ? 0x4D : 0x46;
        strncpy(form + 0x854, name, 0x20);
        SLobbyAccount account;
        account.m_name = form + 0x854;
        account.m_password = form + 0x874;
        account.m_mail = form + 0x894;
        account.m_parentMail = form + 0x8D4;
        account.m_born = born;
        account.m_gender = gender;
        account.m_spamA = *(bool *)(form + 0x91A);
        account.m_spamB = *(bool *)(form + 0x91B);
        account.m_from = form + 0x914;
        account.m_lang = form + 0x917;
        g_netSession.m_lobby.RegisterAccount(&account);
    }
    m_state = 2;
    FeSetPrompt(0, g_textBank->strings[0xA2], 0xF, false);
}

// FUNCTION: 0x00092140 ?CloseCursor@COnlineScreen3ABFAC@@
// Called by Slot0 (this in EBP) and the flow state 0x6CC60 (this = g_screenMgr+0x...).
void COnlineScreen3ABFAC::CloseCursor()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
CVec2 g_fe_4A2ED0(0.0f, 0.0f);                           // 0x004A2ED0
// ==== end of data ====
