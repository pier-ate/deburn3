// Shared stand-ins for the wave-3 widget harnesses (W3A). Include from ONE file per harness case
// and select pieces with the W3A_* macros. Each is shaped to the original's convention
// (docs/research/ltcg-conventions.md).
#ifndef HARNESS_W3A_STANDINS_H
#define HARNESS_W3A_STANDINS_H

#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/feicons.h"
#include "render/eatrax.h"              // CFont
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_w3Clob)();
static volatile int g_w3Sink[16];

#ifdef W3A_WIDGETMGR
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }
#endif

#ifdef W3A_FEFREE
CFeTexDict g_feTexDict;
// 0x1C68C0 stand-in: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body.
void CFeTexDict::Free(void *mem, int layer)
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

#ifdef W3A_FREEROOT
#include "frontend/fesprite.h"
CFeHeapLayer *g_feHeapLayers;
void *volatile g_w3aEscape[] = { &g_feHeapLayers };
// 0x1C1610 FeFreeRootSprite: node=EAX (copied to ESI), calls out (as W3B's stand-in).
void FeFreeRootSprite(CFeSpriteDef *node)
{
    g_w3Sink[8] = (int)node;
    g_w3Clob();
    g_w3Sink[9] = node->m_28;
    g_w3Sink[10] = node->m_28 + 1;
    for (int i = 0; i < g_w3Sink[11]; i++) {    // reuses ESI
        g_w3Clob();
        g_w3Sink[12] = i;
    }
}
#endif

#ifdef W3A_ALLOC
// 0x1C6850 CFeTexDict::Alloc: this=ECX, layer=EAX, root on the stack (ret 4); leaf, like the real one.
CFeSpriteDef *CFeTexDict::Alloc(int layer, int root)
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
    *(int *)((char *)s + 0x38) = root;
    return s;
}
#endif

#ifdef W3A_SETUPTEXT
// 0xF9C00 CFeSpriteDef::SetupText (render_010, matched): this on the stack, anchor=ESI,
// pivot=EDX, size=ECX, ret 0xC. The real body.
CVec4 g_feWhite;
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx) { g_w3Sink[1] = (int)spr; }
void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                             float b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    m_2C = b + 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFeTextSprite;
}
#endif

#ifdef W3A_FONTTEXT
CFont *g_font;
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_w3Sink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };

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
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
}
#endif

#endif
