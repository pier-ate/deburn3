// Front-end widget CB3VSelectComponent (config/tu_split.csv, 0xF0E70-0xF2010, g_widgetMgr+0xAC4): a
// vertical menu with a highlight bar. Only the small methods are here so far. (p7_fe)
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

const float krBarScale = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // CMenuItem
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "hud/timerwidget.h"          // FormatTitleText
#include "core/textbank.h"
#include <float.h>
#include "core/conv.h"
#include "core/maths.h"                 // ClampF (the staggered slide clamp)
#include "render/graphicsmgr.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/C_vt_003AB5D8.h"       // CFeSprite, g_feIconUVs
#include "frontend/menudesc.h"
#include "core/vec2init.h"
#include "cg1/wstring.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"

// The file's own constants, in the game's order (row 327 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krItemGap       = 2.0f;
const float krSlideShare    = 0.9f;
const float krSlideDistance = 320.0f;
const float krHalfWay       = 0.5f;
const float krBarTravel     = 640.0f;
const float krFullAlpha     = 1.0f;
const float krNoTime        = 0.0f;

const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x00408AF0
const float krHighlightRatio = krBarScale;                              // 0x00572188 0.6
const float krSelectCursorPaddingPixels = krHighlightRatio * 18.0f + kBarBorder.x; // 0x00572148 14.8
const float krItemWindow = 1.0f - krSlideShare;                         // 0x005721AC 0.1
const float krInvItemSpan = 1.0f / krItemWindow;                        // 0x00572150 10
const float krShowDuration = krFontScaleY;                              // 0x00572158 0.4

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants327(float r) { return r * krSlideDistance + r * krFullAlpha + r * krNoTime + r * krPopupWidth; }

// ---- from C_vt_003AB4C8.cpp (tools/filemerge.py --move) ----
// The start of CB3VSelectComponent's layout (include/frontend/widgetmgr.h; the rest is in
// src/frontend/widgets/C_vt_003AB558.cpp).
struct C558Init
{
    char  m_00[0x14];
    void *sprites[2][9];                // +0x14
    char  m_5C[0xC4 - 0x5C];
    float m_C4;                         // +0xC4
};

// FUNCTION: 0x000f0df0
void CB3VSelectComponent::Init()
{
    Register(4);
    C558Init *d = (C558Init *)this;
    for (int i = 0; i < 9; i++) {
        d->sprites[0][i] = 0;
        d->sprites[1][i] = 0;
    }
    d->m_C4 = -1.0f;
}
// ---- end of it ----

// The layout of m_data (the object starts at +0x0C).
struct C558Data
{
    CFeListPos   *list;                 // +0x0C
    CMenuItem    *items;                // +0x10
    CFeSpriteDef *sprites[18];          // +0x14 one per item
    CFeSpriteSetup *bar;                // +0x5C
    CFeSpriteDef *m_60;                 // +0x60 (layer)
    char          m_64[0xA8 - 0x64];
    CFeSpriteDef *root;                 // +0xA8
    float         m_AC;                 // +0xAC
    float         itemH;                // +0xB0
    float         m_B4;                 // +0xB4 height of the selected item
    float         y;                    // +0xB8
    float         width;                // +0xBC
    float         m_C0;
    float         m_C4;                 // +0xC4
    float         m_C8;                 // +0xC8
    float         m_CC;                 // +0xCC (glow timer)
    bool          m_D0;                 // +0xD0 (glow direction)
    bool          m_D1;                 // +0xD1 (items slide in from the right: Setup's `flag`)
    bool          m_D2;                 // +0xD2
    bool          m_D3;                 // +0xD3
    bool          centred;              // +0xD4
};

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// FUNCTION: 0x000f0e70
void CB3VSelectComponent::SetupDefault(CFeListPos *list, CMenuItem *items, float width)
{
    Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, list, items, false, width, false);
}

// FUNCTION: 0x000f1160 ?RefreshItem@CB3VSelectComponent@@QAEXH_NM@Z
// Redraws item `index`: its label (colour by state, shrunk to fit width m_C0) and, if the item has
// one, the small title above it.
void CB3VSelectComponent::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    C558Data &d = *(C558Data *)m_data;
    CVec2 pivot(0.0f, 0.5f);
    float y = (d.itemH + krItemGap) * (float)index + d.y;
    int style;
    float height;
    if (d.items[index].enabled) {
        style = 2;
    } else if (selected) {
        style = 1;
    } else {
        style = 0;
    }
    if (selected) {
        height = d.m_B4;
        d.m_C8 = 0.0f;
    } else {
        height = d.itemH;
    }
    CFont *font = g_graphicsManager.m_font;
    const unsigned short *text = d.items[index].text;
    float w = HudFontTextWidth(font, text);
    if (w * height > d.m_C0)
        height = d.m_C0 / w;
    if (d.centred)
        pivot.x = 0.5f;
    CFeSpriteDef *spr = d.sprites[index];
    CVec2 anchor(width, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
    if (d.sprites[9 + index]) {
        wchar_t *buf = (wchar_t *)d.m_64;
        FormatTitleText(buf, (const wchar_t *)g_textBank->strings[0xF4], 0x20, false);
        CVec2 pivot2(0.5f, 1.15f);
        CVec2 pos(width, y);
        ((CHudSprite *)d.sprites[9 + index])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot2, &g_feFade.m_white, 1, 2, 0, d.itemH * 0.75f, buf, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000f1320 ?MoveBar@CB3VSelectComponent@@QAEXM@Z
// esc373 (84 -> MATCH): the driver now links the real SetupBar 0xFB810 (net_005 include, as the AB588/AB4C8
// drivers do; the stand-in had anchor/pivot in ECX/EDX, swapped); body: `half = 0` declared after `base` (zero in
// XMM5 from the top), `width = diff + 640` named early, `x = diff * -0.5f` before the centred test, `if` (not
// ternary) for half, pivot constructed after the test (0.5 loaded late, pivot.x stored last).
void CB3VSelectComponent::MoveBar(float t)
{
    C558Data &d = *(C558Data *)m_data;
    int idx = d.list->pos;
    CFeSpriteDef *item = d.sprites[idx];
    float top = item->size.x + krSelectCursorPaddingPixels;
    float base = d.width * 2.0f + krMenuTotalWidth;
    float half = 0.0f;
    t = (top - base) * t + base;
    float diff = t - top;
    float width = diff + krBarTravel;
    float x = diff * -0.5f;
    if (d.centred)
        half = item->size.x * 0.5f;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(x - half, (d.itemH + krItemGap) * (float)idx + d.y);
    d.bar->SetupBar(&anchor, &pivot, width, d.width, t, &g_feFade.m_white);
}

// Frees a node's children, then the node itself from its parent's list: FeFreeRootSprite 0x1C1610's body. A copy, because
// the whole-program link calls FeFreeRootSprite from Release and the game expands it (as in C_vt_003AB4C8.cpp).
static __forceinline void FreeRootInline(CGt2dFrame *node)
{
    node->FreeChildren();
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000f1db0
// j1x MATCH (53 -> 0): the loop stops at the first item without a sprite; the game's `je 0xf1e99` leaves the loop, which
// the diff hides because it masks branch targets. With two exits the counter counts up in its slot as in the game.
// Earlier drafts skipped the item instead (~2,000 loop / free forms). h18w: m_active cleared before the layer sums;
// esc539: the bar sprite is freed without a null test (behaviour, 0xF1EE8).
// Slot 1: free the item sprites (two rows of nine), the bar sprites and the root node.
void CB3VSelectComponent::Release()
{
    C558Data &d = *(C558Data *)m_data;     // esc618: the through-`this` form of Setup is neutral here (78)
    int layer = m_layer;
    m_active = false;                   // h18w: right after the layer, as in 0xF0910 (78 -> 67)
    int textLayer = layer + 1;
    int l2 = layer + 2;
    int l3 = layer + 3;
    int i = 0;
    do {
        if (d.sprites[i + 9]) {
            g_feFade.m_texDict.FreeInline(d.sprites[i + 9], l3);
            d.sprites[i + 9] = 0;
        }
        if (!d.sprites[i])
            break;                      // the list ends at the first item without a sprite (0xF1E31 -> 0xF1E99)
        g_feFade.m_texDict.FreeInline(d.sprites[i], l2);
        d.sprites[i] = 0;
        i++;
    } while (i < 9);
    if (d.m_60) {
        g_feFade.m_texDict.FreeInline(d.m_60, layer);
        d.m_60 = 0;
    }
    // esc539: no null test here (0xF1EE8 frees d.bar unconditionally).
    g_feFade.m_texDict.FreeInline(d.bar, textLayer);
    d.bar = 0;
    FreeRootInline((CGt2dFrame *)d.root);
    d.root = 0;
}

// FUNCTION: 0x000f1f90
void CB3VSelectComponent::SetItemDisabled(int index, bool disabled)
{
    C558Data &d = *(C558Data *)m_data;
    d.items[index].enabled = !disabled;
    RefreshItem(index, *(int *)(m_data + 0x98) == index, d.width);
}

// FUNCTION: 0x000f1fc0
// (formerly not matching: formerly not matching the game pushes EDI at entry, before the first branch; ours pushes it inside `if (!a)` (XMM5 width solved, esc3); tried: early return, while, int cast, i declared/initialised at the top, ternary clamp, 0 > x, float zero local)
void CB3VSelectComponent::SetFlags(bool a, bool b)
{
    C558Data &d = *(C558Data *)m_data;
    if (d.m_C4 < 0.0f)
        d.m_C4 = 0.0f;
    d.m_D2 = a;
    d.m_D3 = b;
    if (!a) {
        for (int i = 0; i < d.list->count; i++)
            RefreshItem(i, false, d.m_AC);
    }
}

// The game expands CGt2dFrame::AddChild 0x1C1530 inside Setup 0xF0EA0 (free-list pop at 0xF0F65-0xF0F96, then
// the pos/size/colour stores); the out-of-line copy is render2d_005's. The harness never inlines the real body
// (esc363: real body as a call, 297; -inlT56 changes nothing here), so Setup expands this TU-local copy.
static __forceinline CGt2dFrame *FrameAddChild(CGt2dFrame *f)
{
    CFeBlockList *k = &f->kids;                 // the game's `lea edx,[eax+0x40]`
    CFeBlock *block = k->heap->freeList;
    if (!block)
        block = 0;                              // the game's `xor eax,eax; jmp` (a pop helper's return 0)
    else {
        k->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = k->used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        k->used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    block++;                                    // esc613: pos block-relative, then the advance (esc612 form)
    n = (CGt2dFrame *)block;
    n->parent = f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    CVec4 *col = &n->colour;
    col->x = 1.0f;
    col->y = 1.0f;
    col->z = 1.0f;
    col->w = 1.0f;
    return n;
}

// FUNCTION: 0x000f0ea0 ?Setup@CB3VSelectComponent@@QAE_NMMMMPAUCFeListPos@@PAUCMenuItem@@_NM2@Z (f38s 16 -> MATCH:
// `m_active = true; m_0B = false;` are the first two statements, above the layer locals; in the game the two byte
// stores precede the l3 / textLayer spills and `xor ebx,ebx` sits before the 0.4f store. History: esc618 50 -> 39: BEHAVIOUR FIX: the game frees a stale title also when the item
// is highlighted (`mov eax,[edi]` before the highlight `je`; highlighted + title -> `jne` into the free path), so the
// title is read into `old` before the test and the arms are `hl && !old` -> Alloc, else `old` -> free (50 -> 40 for
// the early load, -> 39 for the arms; nested if/else with the free in both arms: 102, two inline copies). Left: the
// prologue pushes (game push ebx/xor ebx before the width load, push ebp/edi before the l3/textLayer spills).
// esc613: 110 -> 101 with FrameAddChild in the esc612 form (block-relative pos,
// `block++; n = block`, parent, size/colour through CVec2*/CVec4*), -> 60 with d.list->count in both the d.y sum and
// the loop condition (the param form alone in either: 94 / 182). Left: the game returns true (`mov al,1`, the header
// declares void: changing it touches ~10 stand-ins), which reorders the tail stores and the prologue pushes;
// esc556: 291 -> 110: AddChild expanded (FrameAddChild above: 173; its `&kids`
// pointer and `if (!block) block = 0;` 158), the root stores through `r = d.root` read back (the game keeps both the
// inline's stores and these: 128), layer locals in the game's order l2, l3, textLayer (110). Left: the game pushes
// EBX/EBP/EDI interleaved with the first stores (ours later), stores the inline's pos.x/pos.y off the block
// ([eax+8] before `add eax,8`) and the parent before size/colour (ours after: block-relative pos stores 134), and
// reads d.list back for list->count where ours uses the param (d.list->count: 199). Older: draft from the
// disassembly (mvploop10), harness-visible p552)
// Lays out the menu: a root node under g_feTextureId, a label sprite per item (layer+2), a title sprite for
// highlighted items (layer+3; a stale one is freed), each drawn by RefreshItem, then the bar (layer+1).
// this=ESI, flag=CL, eight arguments on the stack (ret 0x20); returns true (AL) in the game.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    // esc618: the data block is reached through `this` at every use (as members of the component would be), not
    // through a `C558Data &d` local (that local is a second base pointer to the same object: 39 -> 16).
#define d (*(C558Data *)m_data)
    // f38s: the widget is switched on before the layer numbers are read (the game's byte stores come before the
    // l3 / textLayer spills; after `d.m_C0 = width` the spills came first, 16)
    m_active = true;
    m_0B = false;
    int layer = m_layer;
    int l2 = layer + 2;
    int l3 = layer + 3;
    int textLayer = layer + 1;
    *(float *)(m_data + 0xCC - 0x0C) = 0.4f;
    d.m_C0 = width;
    *(bool *)(m_data + 0xD0 - 0x0C) = false;
    *(bool *)(m_data + 0xD1 - 0x0C) = flag;
    d.width = x;
    d.m_AC = flag ? x + 320.0f : x - 320.0f;
    d.m_C8 = -1.0f;
    d.itemH = itemH;
    d.list = list;
    d.items = items;
    *(int *)(m_data + 0xA4 - 0x0C) = -1;
    d.m_B4 = gap;
    CGt2dFrame *root = FrameAddChild((CGt2dFrame *)g_feFade.m_texDict.m_textureId);
    d.root = (CFeSpriteDef *)root;
    // Through the member read back (the game keeps both sets of stores; through `root` ours drops the first)
    CGt2dFrame *r = (CGt2dFrame *)d.root;
    r->pos.x = 0.0f;
    r->pos.y = 0.0f;
    r->size.x = 1.0f;
    r->size.y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    d.y = y - ((float)d.list->count - 1.0f) * (d.itemH + krItemGap) * 0.5f;
    for (int i = 0; i < d.list->count; i++) {
        d.sprites[i] = g_feFade.m_texDict.Alloc((int)d.root, l2);
        CFeSpriteDef *&title = d.sprites[9 + i];
        CFeSpriteDef *old = title;      // esc618: loaded before the highlight test (the game's mov eax,[edi] before je)
        if (d.items[i].highlight && !old) {
            title = g_feFade.m_texDict.Alloc((int)d.root, l3);
        } else if (old) {
            g_feFade.m_texDict.FreeInline(old, l2);    // the game frees it in layer+2 and keeps the pointer
        }
        RefreshItem(i, false, d.m_AC);
    }
    d.bar = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc((int)d.root, textLayer);
    MoveBar(0.0f);
    d.centred = b1C;
    d.m_60 = 0;
    d.m_D2 = true;
    d.m_D3 = true;
    d.m_C4 = -1.0f;
    return true;
}
#undef d

// MVP draft, harness-visible since p568.
// The slide/fade globals of the menu (0.0 in the image: set by the .CRT$XCU initialisers).
#include "audio/sfxplayer.h"

// A sprite's x position, written back as a whole CVec2 (the game reads the pair into a temporary, sets x and
// copies it back).
static __forceinline void SetPosX(CFeSpriteDef *s, float x)
{
    CVec2 p = s->pos;
    p.x = x;
    s->pos = p;
}

// The loops over the items walk a pointer based at the titles (sprites[9], +0x38 in the game); the item itself is
// nine entries before it.
static __forceinline void C558PlaceTitle(CFeSpriteDef **title)
{
    CFeSpriteDef *t = title[0];
    if (t)
        t->pos = CVec2(title[-9]->pos.x - 0.5f * t->size.x, t->pos.y);
}

// The items other than `keep` move together to the side by (1 - t) * 320; `keep` fades and flashes.
static __forceinline void C558SlideOut(CB3VSelectComponent *w, C558Data &d, const float &t, int keep, bool fadeTitle,
                                       CVec2 &p)
{
    float u = t;
    if (*(int *)((char *)&d + 0x98) >= 0) {
        *(int *)((char *)&d + 0x98) = -1;
        int i = 0;
        if (i < d.list->count) {
            do {
                if (i == keep) {
                    w->RefreshItem(i, true, d.width);
                    d.sprites[i]->m_2C = -1.0f;
                } else {
                    w->RefreshItem(i, false, d.width);
                }
                i++;
            } while (i < d.list->count);
            // m18w: the same value read again behind the calls (volatile, in two equal arms): only this puts the game's
            // `xorps xmm6,xmm6` in front of the reload of t. Matching form, no other effect.
            u = (int)w > 0 ? *(MATCH_VOLATILE const float *)&t : *(MATCH_VOLATILE const float *)&t;
        }
    }
    float flash, alpha;
    if (u < krHalfWay) {             // esc483: the game tests 0.5 > t, this arm first (0xF1554)
        alpha = u * 2.0f;
        flash = 1.0f - alpha;
    } else {
        alpha = 1.0f;
        flash = -1.0f;
    }
    float x;
    const float off = 1.0f - u;
    if (d.m_D1)
        x = off * 320.0f + d.width;
    else
        x = d.width - off * 320.0f;
    int i = 0;
    if (d.list->count > 0) {
        CFeSpriteDef **title = &d.sprites[9];
        do {
            if (i != keep) {
                CFeSpriteDef *s = title[-9];
                p = s->pos;
                if (d.centred && !fadeTitle)
                    p.x = x - s->size.x * 0.5f;
                else
                    p.x = x;
                s->pos = p;
                C558PlaceTitle(title);
            }
            i++;
            title++;
        } while (i < d.list->count);
    }
    if (keep >= 0) {
        CVec4 *colour = &d.sprites[keep]->colour;
        CVec4 c = *colour;
        c.w = alpha;
        *colour = c;
        // The flash value +0x2C, through the sprite's draw data (+0x20), read again from the list (0xF1658).
        float *drawData = (float *)&d.sprites[keep]->invSize;
        drawData[3] = flash < 0.0f ? -1.0f : flash + 2.0f;
        CFeSpriteDef *t2 = d.sprites[9 + keep];
        if (fadeTitle && t2)
            t2->colour = c;
    }
}

// h9w 482 -> 44 (same 622 instructions as the game, 10 of them moved; ~2100 builds over hand-written alternatives):
// (1) the `* 320.0f` written in both arms of the left/right test, with `1 - t` named before it: gives the game's in-place
// `addss off,[width]` and every XMM home of the slide-out; (2) alpha before flash in BOTH arms; (3) one function-scope
// CVec2 for the item writes; (4) the loops over a pointer at sprites[9], set inside an explicit `count > 0` guard (the
// game's `lea ecx,[esi+0x38]` comes after the guard's compare); (5) the keep sprite's colour through a pointer, its flash
// through the draw data; (6) `m_C8 += dt` and one ternary. What was left then, three reloads and the pointer's lea in the two
// slide-in loops: m18w.
// FUNCTION: 0x000f1410 ?Slot0@CB3VSelectComponent@@ (m18w 30 -> MATCH, 55 builds: the slide-in loops indexed with the title's address taken first (-12), t and dt read again behind the calls through volatile in equal arms (-18). m9w 30, 10 forms: a BLOCK_BORDER at each pair 30-45, equal arms on the title pointer 42. h14w 44 -> 30, the link's score: the driver gives the menu timing globals storage of their own; left: five scheduling pairs, 201 one-step edits give none; older: w61a 482 kept: tried a named `CVec2 tp` for the title temp in C558PlaceTitle (497: p stays at 0x30 sharing the glow slot, game p 0x28 and title temp sharing glow) and C558PlaceTitle without the `t` local, d.sprites[9 + i] spelled out (535, base stays sprites[0]); w52f 535 -> 482 (insns 618 of 622): (1) no `dur` local: g_feMenuAnimTime is read at each use (head, `(g_feMenuAnimTime - m_C4) / g_feMenuAnimTime`, `m_C4 / g_feMenuAnimTime`): the game's XMM1/XMM0 homes of dur / C4 agree, ~16 register rows gone (535 -> 516; dur in the arms 566, dur declared in the block 516 same); (2) the slide-in loop reads `s` after x (535 -> 532); (3) the flash block is `if (d.m_C8 < 0.0f) return; c = dt + m_C8; ... if (!(0.4f > c)) f = -1` (the game's `comiss xmm6,[m]; ja`: 516 -> 509); (4) C558SlideItems: `float step = 0.9f / n` before the loop (-5) and the x written in each arm of the CVec2 copy: `CVec2 p = s->pos; if (centred) half = ..; if (m_D1) p.x = x + width - half; else p.x = width - x - half;` (504 -> 482). Left (482): the loops' index form (ours `mov ecx,0x2c; [esi+ecx-0x18]` in the slide-in / case-2 loops, pointer at sprites[0] in the others; the game walks a pointer at sprites[9] = esi+0x38 in all of them: splitting sprites[18] into sprites[9] + titles[9], a title-first load, a row pointer, `d.sprites[i]` after the title: no change or worse), CVec2 temporary slots (game p at [esp+0x28], title temp at 0x30; ours reversed), the `sel = pos` store after the RefreshItem pushes, 0.4 / rate constant homes in the flash block (the game uses the rate as a memory operand); earlier: w48k 742 -> 535 (insns 615 of 622): (1) harness: 0x141400 Func_141400 (this=EAX) stand-in in the driver (UNRES-REGS, 742 -> 741); (2) `float step = 0.9f / (float)n` named before the slide-in loop (the game divides before the `jle` guard; inside the loop VC hoists it after the guard); (3) C558PlaceTitle is `__forceinline` (it was a call in the phase-5 sel < 0 loop: `call 0x...; mov ecx,edi; mov edx,ebx`); (4) the x written into a CVec2 copy IN EACH ARM (`CVec2 p = s->pos; if (a) p.x = ..; else p.x = ..; s->pos = p;`) for the slide-in, the phase-5 sel < 0 loop and the slide-out loop: the game copies the pair into the slot first and stores each arm's value there (f33a's lever; SetPosX(s, cond ? a : b) computes x in a register and merges the store): 741 -> 558; (5) the glow arms in the game's order: `if (d.m_D0) { p = m_CC - dt; .. } else { p = m_CC + dt; .. }` (m_D0 arm first, the shared `a = p * rate` tail): 558 -> 535. Left (535): both loop families keep index addressing (`mov ecx, 0x2c; [esi+ecx-0x18]`) where the game walks a pointer based at sprites[9] (see 0xEFF90's base note), the three `d.centred` arms of SlideItems still go through SetPosX (not yet in-arm), register homes (xmm constants), the 0xF1DB0-style loop counter; older: w43a 1133 -> 742 (instructions 521 -> 604 of 622): every sprite x write through a CVec2 temporary (SetPosX: `CVec2 p = s->pos; p.x = x; s->pos = p;`; the title as `t->pos = CVec2(x, t->pos.y)`: 935 -> 742), ClampF for the staggered clamp (maxss/minss), m_D1 / m_D0 / m_CC as named fields read at every use (no cached `flag`), the keep sprite's colour as `CVec4 c = s->colour; c.w = alpha; s->colour = c; t2->colour = c`, the glow colour as a CVec4 local copied from g_feCameraTarget in case 5, g_fe_557A60 read inside each case. Left: the title-place block of the phase-5 `sel < 0` loop (+0x666..+0x6b9), the glow `p = m_CC - dt` arm and a `lea` vs `add eax,0x10` pair on the keep colour; register homes (this in ESI in the game, EDI in ours). esc483 1598 -> 1155: switch arms in jump-table order (2, 5, 3/4 with its own MoveBar), the slide-out (m_D2) arm first, the 0.5 > t arm first in C558SlideOut; left: ours is ~100 instructions shorter (some expanded helper or duplicated loop the game has), 564 moved rows; compare block by block from 0xF169A (slide-in) next)
// Slot 0, the per-frame update (this=ECX, dt on the stack): the slide in/out of the items (timer +0xC4, or
// the screen transition in phases 2-4), and in phase 5 the root's glow, the selection change (sound, the old
// and new items redrawn, the bar moved) and the flash of the selected item (+0xC8).
void CB3VSelectComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    CVec2 tmp;          // the one position temporary the item writes share (the game's [esp+0x28])
#define d (*(C558Data *)m_data)     // esc618: through `this` at every use, as in Setup 0xF0EA0 (1155 -> 1133)
    if (d.m_C4 >= 0.0f)
        d.m_C4 = dt + d.m_C4;
    // w52f: the global is read at each use (no `dur` local): 535 -> 516 (the game keeps it in XMM1, C4 in XMM0)
    if (d.m_D2) {
        if (d.m_C4 >= krShowDuration)
            d.m_C4 = krShowDuration;
    } else if (d.m_C4 >= krShowDuration) {
        d.m_C4 = -1.0f;
    }
    if (d.m_C4 >= 0.0f) {
        // esc483: the slide-out (m_D2 set) is the first arm in the game (0xF14A1 `je` to the slide-in).
        if (d.m_D2) {
            float t = (krShowDuration - d.m_C4) / krShowDuration;
            int keep = d.m_D3 ? (int)d.list->pos : -1;
            C558SlideOut(this, d, t, keep, true, tmp);
            MoveBar(t);
            return;
        }
        {
            float t = d.m_C4 / krShowDuration;
            int n = d.list->count;
            float step = 0.9f / (float)n;
            int i = 0;
            if (n > 0) {
                do {
                    // m18w: indexed, the title's address taken first: VC sets its own pointer (+0x38) up last, as the game
                    CFeSpriteDef *&title = d.sprites[9 + i];
                    const float off = (float)i * step;
                    const float v = ClampF(t, off, krItemWindow + off);
                    float x = 1.0f - (v - off) * krInvItemSpan;
                    CFeSpriteDef *s = d.sprites[i];
                    CVec2 p = s->pos;
                    if (d.m_D1)
                        p.x = x * 320.0f + d.width;
                    else
                        p.x = d.width - x * 320.0f;
                    s->pos = p;
                    C558PlaceTitle(&title);
                    i++;
                } while (i < d.list->count);
            }
            MoveBar(t);
            return;
        }
    }
    switch (g_feFade.m_phase) {
    case 2: {
        // The items slide in from the side, one after another (t: 0..1 of the whole slide).
        int n = d.list->count;
        float step = 0.9f / (float)n;
        float t = g_feFade.m_progress;
        float half = 0.0f;
        int i = 0;
        if (n > 0) {
            do {
                CFeSpriteDef *&title = d.sprites[9 + i];
                float off = (float)i * step;
                float v = ClampF(t, off, off + krItemWindow);
                CFeSpriteDef *s = d.sprites[i];
                float x = 1.0f - (v - off) * krInvItemSpan;
                tmp = s->pos;
                if (d.centred)
                    half = s->size.x * 0.5f;
                // w52f: the x written in each arm of the copy (0xF18E7..0xF1919); h9w: the `* 320` in each arm too.
                if (d.m_D1)
                    tmp.x = x * 320.0f + d.width - half;
                else
                    tmp.x = d.width - x * 320.0f - half;
                s->pos = tmp;
                C558PlaceTitle(&title);
                i++;
            } while (i < d.list->count);
        }
        MoveBar(t);
        return;
    }
    // esc483: arms in jump-table order (0xF1D9C: 2 -> 0xF1812, 5 -> 0xF198C, 3/4 -> 0xF1B99).
    case 5: {
        CVec4 glow = g_feFade.m_white;      // the root's colour, alpha set below
        float a;
        a = d.m_CC;
        if (d.m_D0) {
            a -= dt;
            d.m_CC = a;
            if (a <= 0.0f) {
                a = 0.0f;
                d.m_CC = a;
            } else {
                a *= krInvFontScaleX;
            }
        } else {
            a += dt;
            d.m_CC = a;
            if (a >= 0.4f) {
                a = 1.0f;
                d.m_CC = 0.4f;
            } else {
                a *= krInvFontScaleX;
            }
        }
        glow.w = a;
        d.root->colour = glow;
        int &sel = *(int *)(m_data + 0xA4 - 0x0C);
        if ((int)d.list->pos != sel) {
            if (sel < 0) {
                int i = 0;
                if (d.list->count > 0) {
                    CFeSpriteDef **title = &d.sprites[9];
                    do {
                        CFeSpriteDef *s = title[-9];
                        tmp = s->pos;
                        if (d.centred)
                            tmp.x = d.width - s->size.x * 0.5f;
                        else
                            tmp.x = d.width;
                        s->pos = tmp;
                        C558PlaceTitle(title);
                        i++;
                        title++;
                    } while (i < d.list->count);
                }
            } else {
                RefreshItem(sel, false, d.width);
            }
            g_sfx.Func_141400();
            const float width = d.width;
            sel = d.list->pos;
            RefreshItem(sel, true, width);
            MoveBar(1.0f);
            // m18w: dt read again behind the calls, as t in C558SlideOut (the game clears XMM6 first)
            dt = (int)this > 0 ? *(MATCH_VOLATILE float *)&arg : *(MATCH_VOLATILE float *)&arg;
        }
        if (d.m_C8 < 0.0f)
            return;
        d.m_C8 = dt + d.m_C8;
        float flash = d.m_C8;           // p8x: a local (80 without, since the phase and the colours are parts of g_feFade)
        d.sprites[sel]->m_2C = flash < 0.4f ? flash * krInvFontScaleY : -1.0f;
        return;
    }
    case 3:
    case 4: {
        float progress = g_feFade.m_progress;
        int keep = g_feFade.m_phase == 3 ? (int)d.list->pos : -1;
        C558SlideOut(this, d, progress, keep, false, tmp);
        MoveBar(progress);
        return;
    }
    }
}
#undef d

// The older eight-argument declaration (screens_009): the same call with flag (CL) clear.
void CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, short *cursor, CMenuItem *items, bool flag,
                          float width)
{
    Setup(x, y, itemH, gap, (CFeListPos *)cursor, items, flag, width, false);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
