// Shared stand-ins for the front-end widget harnesses: the 2D library's sprite pool (0x1C6850
// CFeSpritePool::Alloc, 0x1C68C0 CFeSpritePool::Free, 0x1C1610 FeFreeRootSprite), the sprite text
// set-up and the widget manager. Each is shaped to the original's convention
// (docs/research/ltcg-conventions.md). Merged from wave 3's w3a_standins.h and w3b_standins.h
// (docs/research/consolidation-3.md).
//
// Include from ONE file per harness case and select the pieces first:
//   FE_W3B_SET       the heap globals (address-taken), a leaf Free, Alloc, FeFreeRootSprite
//                    (W3B's widget set)
//   FE_INLINE_FEFREE with FE_W3B_SET: leave Free out (the case defines it inline)
//   FE_WIDGETMGR     g_widgetMgr as raw storage, and _purecall
//   FE_FEFREE        g_frontEndShared.m_spritePool and Free with the real body (this on the stack)
//   FE_FREEROOT      g_feHeapLayers (address-taken) and FeFreeRootSprite
//   FE_ALLOC         Alloc
//   FE_SETUPTEXT     CFeSpriteDef::SetupText with the real body
//   FE_FONTTEXT      CFeSpriteDef::SetupFontText with the real body, g_graphicsManager.m_font, g_2dTextDraw
#ifndef HARNESS_WIDGET_STANDINS_H
#define HARNESS_WIDGET_STANDINS_H

#include "frontend/feheap.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/feicons.h"
#include "render/eatrax.h"              // CFont
#include "common/conv.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"

static void (*volatile g_feClob)();
static volatile int g_feSink[16];

#ifdef FE_W3B_SET
#define FE_ALLOC
#ifndef FE_REAL_FREEROOT
#define FE_FREEROOT_FUNC
#endif
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
void *volatile g_feEscape[] = { &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };

// esc691: FE_R2D6_REAL = the unit links the real batch2d.cpp (<tu>.r2d6.cpp), which defines Free itself.
#if !defined(FE_INLINE_FEFREE) && !defined(FE_R2D6_REAL)
// 0x1C68C0 CFeSpritePool::Free out of line: mem=EAX, layer=ECX, this on the stack, ret 4; a leaf
// that uses EDX and ESI (saved).
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    g_feSink[8] = (int)mem;
    g_feSink[9] = layer;
    CFeBlock *block = (CFeBlock *)g_feSink[10];
    CFeBlock *next = block->next;
    block->next = next->prev;
    next->prev = (CFeBlock *)m_layers;
}
#endif
#endif

#ifdef FE_WIDGETMGR
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
#endif

#ifdef FE_FEFREE
// 0x1C68C0 stand-in: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}
#endif

#ifdef FE_FREEROOT
#define FE_FREEROOT_FUNC
void *volatile g_feEscapeLayers[] = { &g_frontEndShared.m_spritePool.m_layers };
#endif

#ifdef FE_FREEROOT_FUNC
// 0x1C1610 FeFreeRootSprite: node=EAX (copied to ESI), calls out.
void FeFreeRootSprite(CFeSpriteDef *node)
{
    g_feSink[8] = (int)node;
    g_feClob();
    g_feSink[9] = node->drawData;
    g_feSink[10] = node->drawData + 1;
    for (int i = 0; i < g_feSink[11]; i++) {    // reuses ESI
        g_feClob();
        g_feSink[12] = i;
    }
}
#endif

#ifdef FE_REAL_FREEROOT
// 0x1C1740 (this=ECX, ret): frees the child nodes of a node; recursive (the second child list
// walk is the pool splice). 0x1C1610 FeFreeRootSprite (node=EAX) frees the children, then the node
// itself from its parent's child list into the parent's pool. Real bodies; `inline` because the
// game inlines the latter into some Release functions (0xBF860) and calls it out of line from
// others. A node keeps {pool, children} (a CFeBlockList) at +0x40 and its parent at +0x48.
struct CFeNodeView
{
    char          m_00[0x40];
    CFeBlockList  kids;                 // +0x40 {pool, first child}
    CFeNodeView  *parent;               // +0x48
    void FreeChildren();                // 0x1C1740
};
inline void CFeNodeView::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CFeNodeView *)(k + 1))->FreeChildren();
    CFeBlock *head = kids.used;
    if (head) {
        CFeBlock *last = head;
        while (last->next)
            last = last->next;
        last->next = kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        kids.heap->freeList = head;
        kids.used = 0;
    }
}
inline void FeListFree(CFeBlockList *list, CFeBlock *block)
{
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: as sprites.cpp
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}
inline void FeFreeRootSprite(CFeSpriteDef *node)
{
    CFeNodeView *n = (CFeNodeView *)node;
    n->FreeChildren();
    FeListFree(&n->parent->kids, (CFeBlock *)node - 1);
}
void *volatile g_keepFreeRoot = (void *)&FeFreeRootSprite;
void (CFeNodeView::*volatile g_keepFreeKids)() = &CFeNodeView::FreeChildren;
#endif

#if defined(FE_ALLOC) && !defined(FE_R2D6_REAL)
// 0x1C6850 CFeSpritePool::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf, like the
// real one, and the real body.
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *b = list->heap->freeList;
    if (b) {
        list->heap->freeList = b->next;
        if (b->next)
            b->next->prev = 0;
        b->next = list->used;
        if (list->used)
            list->used->prev = b;
        list->used = b;
    }
    CFeSpriteDef *s = (CFeSpriteDef *)(b + 1);
    *(int *)((char *)s + 0x38) = parent;
    return s;
}
#endif

#ifdef FE_SETUPTEXT
// 0xF9C00 CFeSpriteDef::SetupText (render/boxsprite, matched): this on the stack, anchor=ESI,
// pivot=EDX, size=ECX, ret 0xC. The real body.
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx) { g_feSink[1] = (int)spr; }
void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                             float b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    drawData = a;
    drawParam = b + 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_frontEndShared.m_white;
    draw = DrawFeTextSprite;
}
#endif

#ifdef FE_FONTTEXT
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
#ifndef FE_REAL_TEXTDRAW                // q21x: the driver links the real sprites.cpp, which has the tables
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };
#endif

// 0x1C0F50 stand-in: the width of a string in a font (font=EDI, text=EDX, XMM0; leaf, keeps XMM2).
static float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
// The real body.
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
#ifdef FE_FONTTEXT_GAMEBODY
    // render2d/sprites's body (1/w in XMM3, the height kept in XMM2); from decompdecomp (esc250).
#ifdef FE_FONTTEXT_TEXTSTACK
    CONV_STACK(text);   // esc352 opt-in: some TUs' LTCG puts text in EBX (game: stack +0x10, ret 0x14)
#endif
    float w = MeasureFontText(font, text);
    *(const unsigned short **)&invSize.y = text;
    *(CFont **)&invSize.x = font;
    float sw = height * w;
    *(float *)&drawData = 1.0f / w;
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = CVec2(sw, height);
    this->colour = *colour;
    this->draw = draw;
#else
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&drawData = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
#ifdef FE_FONTTEXT_XMM3
    XmmBusy4();   // esc195: the game's body computes 1/w in XMM3; callers keep 1.0 in XMM4 across it
#endif
#endif
}
#endif

#ifdef FE_TITLETEXT_GAMEBODY
// esc280/esc282: 0x5A920 FormatTitleText as the game's body (src/hud/timer.cpp, matching); WStrNCpy 0x1B2E20
// must be defined in the TU (declared here).
#include "cg1/wstring.h"
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    const wchar_t *end = src;
    while (*end) {
        if (*end == '\\') {
            WStrNCpy((UTF16 *)dst, (const UTF16 *)src, size);
            return;
        }
        end++;
    }
    const wchar_t *last = src;
    if (lastWord) {
        last = end;
        while (last > src) {
            last--;
            if (*last == ' ') {
                last++;
                break;
            }
        }
    }
    bool wordStart = true;
    wchar_t *out = dst;
    wchar_t font = L'4';
    do {
        bool space = *src == ' ';
        if (!space) {
            wchar_t f;
            if (wordStart || (*src >= '0' && *src <= '9') || *src == '!' || *src == '?') {
                f = src < last ? L'2' : L'4';
                wordStart = false;
            } else {
                f = src < last ? L'1' : L'3';
            }
            if (f != font) {
                if (out - dst >= size - 1)
                    break;
                *out++ = '\\';
                *out++ = f;
                font = f;
            }
            if (*src == '-')
                space = true;
        }
        if (space)
            wordStart = true;
        if (out - dst >= size - 1)
            break;
        *out++ = *src++;
    } while (src < end);
    *out = 0;
}
#endif

// The game's callers of widget helpers build 8-aligned frames; call targets from two such
// functions so that LTCG drops their own `and esp,-8` (see wave3-frontend-2.md).
static CVec2 *volatile g_feAligned;
#define FE_ALIGNED_FRAME() CVec2 fe_v(1.0f, 2.0f); g_feAligned = &fe_v

#endif
