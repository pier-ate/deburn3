// strikeout extra (esc674): the REAL bodies of the two 2D-library callees of CreateScoreObject 0x56200, copied from
// src/cg1/render2d/render2d_005.cpp (0x1C1B20 CFeSpriteDef::SetupFontText with 0x1C0F50 HudFontTextWidth) and
// src/cg1/render2d/render2d_006.cpp (0x1C6850 CFeTexDict::Alloc). The driver's models of them (own glyph structs,
// direct punned stores, XmmBusy4; a leaf Alloc that wrote only a sink) scored 0x56200 18 while it matches in the
// whole-program link (esc673 rule 1: real body, not an imitation). Copies, not #includes of the src files: the
// driver stands in for the rest of the 2D library (Flush2D, Draw2DRects, FeTextRectsB, Set2DMode).
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "core/conv.h"
#include "render/eatrax.h"      // CFont
#include "cg1/twod.h"
#include "frontend/feheap.h"

float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = HudFontTextWidth(font, text);
    CFont **fontSlot = (CFont **)&invSize.x;
    const unsigned short **textSlot = (const unsigned short **)&invSize.y;
    float *invWidth = (float *)&m_28;
    *fontSlot = font;
    *textSlot = text;
    float sw = w * height;
    *invWidth = 1.0f / w;
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = sz;
    this->colour = *colour;
    this->draw = draw;
}

CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}
