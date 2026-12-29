// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/carstatbars.cpp.
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k3A69C4 = 0.1f;
extern const float g_k395D54 = 140.0f;
extern const float g_k3A2808 = 500.0f;
extern const float g_k3A7F34 = 10.0f;
#include "frontend/widgets/w3b_feheap.h"
#define FE_REAL_FREEROOT
#include "widget_standins.h"
#include "frontend/carpictures.h"
#include "render/graphicsmgr.h"

// m22w: aligned apart from g_carCursorArrowPivot: Open's loop compares with the end of this array (0x570098), which must
// not be the address of another object. (q33x: carstatbars.cpp defines g_carStatPos now, as in the game)
void *volatile g_escape578[] = { &g_carousel, &g_widgetMgr.m_carView.m_phys, &g_widgetMgr.m_carView.m_loadStep, &g_widgetMgr.m_carView.m_visibleSlot,
                                 &g_frontEndShared.m_progress, &g_frontEndShared.m_phase };

CB3CarStatsComponent g_w578;

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int slot, float dt)
{
    reinterpret_cast<CB3CarStatsComponent *>(0x556358)->Open(slot != 0);   // OpenCarShow: esi = 0x556358, push bool (esc251, ddc)
    g_w578.Init();                  // 0x60A76: lea eax,[edi+0x6428]
    w->Release();
    w->UpdateFrame(*(int *)&dt);
    return g_carousel.SlotColour(slot);    // 0x71A2C: eax=slot, ecx=0x5560F0
}

// esc251: Open (0xBEC10)'s callees and data, ported from decompdecomp's driver.
// Stand-in for CFeSpritePool::Alloc (0x1C6850): this=ECX, layer=EAX, parent on the stack, ret 4 (the callers' call sites).
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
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

#include "cg1/fenode.h"
#include "core/textbank.h"
#include "track/texdict.h"

// i5x: 0x1C1740, the real body: 0xBF860's TU-local FreeRootInline calls it (undefined it is an opaque cdecl call).
void CGt2dFrame::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->FreeChildren();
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
// g_frontEndShared.colour is not escaped: Open loads it once before the first HudFontTextWidth call and keeps it in
// XMM4 across both texts' sprite stores, so nothing the game stores through a pointer can reach it.
void *volatile g_escape578b[] = { &g_textBank, &g_graphicsManager.m_fontSmall, &g_feTextures };

// 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, XMM0 (a leaf: the caller keeps XMM2-XMM4 across it).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// esc330: the two sprite draw callbacks 0xBEC10 stores (address taken only) were undefined, so both function
// pointers were the /FORCE:UNRESOLVED address (tools/foldaudit.py FOLD/DATA/unres). Distinct bodies.
static volatile int g_drawCbSink[2];
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_drawCbSink[0] = (int)spr + (int)ctx; }   // 0x1C1A60
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx) { g_drawCbSink[1] = (int)spr - (int)ctx; } // 0x1C2080
