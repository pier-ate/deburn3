// 2D/UI rendering library: sprite nodes, config/tu_split.csv (0x1C0F50-0x1C57C0). Only the small
// functions are decompiled so far.
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/conv.h"
#include "render/eatrax.h"      // CFont
#include "cg1/twod.h"

// FUNCTION: 0x001c1610
// Frees a root node: its children first, then the node itself from its parent's list into the pool.
void FeFreeRootSprite(CFeSpriteDef *def)
{
    CFeNode *node = (CFeNode *)def;
    node->FreeChildren();
    CFeBlockList *list = &node->parent->kids;
    CFeBlock *block = (CFeBlock *)node - 1;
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

// FUNCTION: 0x001c1740
void CFeNode::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CFeNode *)(k + 1))->FreeChildren();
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

// FUNCTION: 0x001c17a0
void CFeNodeOwner::SaveRect()
{
    CFeNode *n = m_root;
    // pos and size are copied as four plain dwords, the colour with one movaps
    int *dst = (int *)&n->savedPos;
    const int *src = (const int *)&n->pos;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    n->savedColour = n->colour;
    for (CFeBlock *k = m_root->kids.used; k; k = k->next)
        ((CFeNode *)(k + 1))->ApplyClip(&m_root->savedPos);
}

// FUNCTION: 0x001c4a00
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data)
{
    CFeSprite spr;
    CVec2 pos(0.0f, 0.0f);
    spr.SetImage(&pos, &data->pivot, &data->size, &data->colour, data->texture, &data->uv0,
                 &data->uv1, 0);
    *out = spr.size;
}

// FUNCTION: 0x001c0fe0
float MeasureFontAdvance(const CFont *font, const unsigned short *text)
{
    float w = font->Find(*text)->advance;
    for (text++; *text; text++)
        w = font->Find(*text)->advance + w;
    return font->texSize.x * w;
}

// FUNCTION: 0x001c1530
CFeNode *CFeNode::AddChild()
{
    CFeBlock *block = kids.heap->freeList;
    if (block) {
        kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids.used = block;
    }
    CFeNode *n = (CFeNode *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->parent = this;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// FUNCTION: 0x001c15a0
CFeNode *CFeNode::AddChildAt(const CVec2 *pos, const CVec2 *size, const CVec4 *colour)
{
    CFeBlock *block = kids.heap->freeList;
    if (block) {
        kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids.used = block;
    }
    CFeNode *n = (CFeNode *)(block + 1);
    n->parent = this;
    n->pos = *pos;
    n->size = *size;
    n->colour = *colour;
    return n;
}

// FUNCTION: 0x001c1930
// Draw callback of a plain coloured rectangle sprite.
void Draw2DSprite(CFeSprite *spr, void *ctx)
{
    CVec2 rect[2];
    rect[0] = spr->pos;
    rect[1] = CVec2(spr->pos.x + spr->size.x, spr->pos.y + spr->size.y);
    CVec2 origin(0.0f, 0.0f);
    Draw2DFlatRects(rect, &spr->colour, &origin, 1);
}

// FUNCTION: 0x001c19a0
void CFeSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *colour, CTexture *texture, const CVec2 *uv0,
                         const CVec2 *uv1, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(colour);
    CONV_STACK(texture);
    CONV_STACK(uv0);
    CONV_STACK(flags);
    int *raw = (int *)this;
    raw[0xC] = (int)texture;
    raw[0xD] = flags;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    raw[0xA] = ((const int *)uv1)[0];
    raw[0xB] = ((const int *)uv1)[1];
    CVec2 off = *size * *pivot;
    this->pos = *pos - off;
    this->size = *size;
    this->colour = *colour;
    draw = Draw2DSprite;
}

// FUNCTION: 0x001c1b20 ?SetupFontText@CFeSpriteDef@@QAEXPAUCFont@@PBUCVec2@@1PBUCVec4@@PBGP6AXPAU1@PAX@ZM@Z (NONMATCHING 17 instrs differ: the 1/w store is scheduled after the font/text stores and the CVec2 temporaries sit 8 bytes higher in the frame; tried: operator forms, local order, sz local, member-order, hoisted inv)
// Lays out a string in a font: invSize/m_28 keep the font, the text and 1/width; the sprite is
// `height` high and as wide as the text, placed at anchor - pivot * size.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = HudFontTextWidth(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    float inv = 1.0f / w;
    float sw = w * height;
    *(float *)&m_28 = inv;
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = CVec2(sw, height);
    this->colour = *colour;
    this->draw = draw;
}

// FUNCTION: 0x001c1bf0
void CFeSpriteDef::SetupStyledText(float u0, float u1, float height, int style, const unsigned short *text, const CVec2 *scale,
                                   const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                   CFont *font)
{
    SetupFontText(font, anchor, pivot, colour, text, g_2dTextDraw[style], height);
    CVec2 ts(scale->x / size.x, scale->y / size.y);
    textScale = *(CFeTextScale *)&ts;
}

// FUNCTION: 0x001c1c50
void CFeSpriteDef::SetupCaptionText(float u0, float u1, float height, const unsigned short *text, const CVec4 *colour,
                                    const CVec2 *anchor, const CVec2 *pivot, CFont *font,
                                    int extra)
{
    SetupFontText(font, anchor, pivot, colour, text, DrawFeCaptionText, height);
    CVec2 ts(1.0f / size.x, 1.0f / size.y);
    textScale = *(CFeTextScale *)&ts;
    *(int *)&m_2C = extra;
}

// FUNCTION: 0x001c4ee0
void CFeSpriteDef::SetupStyledTextB(float u0, float u1, float height, int style, const unsigned short *text, const CVec2 *scale,
                                    const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                    CFont *font)
{
    SetupFontText(font, anchor, pivot, colour, text, g_2dTextDrawB[style], height);
    CVec2 ts(scale->x / size.x, scale->y / size.y);
    textScale = *(CFeTextScale *)&ts;
}

// FUNCTION: 0x001c4f40
void CFeSpriteDef::SetupCaptionTextB(float u0, float u1, float height, const unsigned short *text, const CVec4 *colour,
                                     const CVec2 *anchor, const CVec2 *pivot, CFont *font,
                                     int extra)
{
    SetupFontText(font, anchor, pivot, colour, text, DrawFeCaptionTextB, height);
    CVec2 ts(1.0f / size.x, 1.0f / size.y);
    textScale = *(CFeTextScale *)&ts;
    *(int *)&m_2C = extra;
}

// FUNCTION: 0x001c1a60
// Draw callback of a textured rectangle sprite (ctx = the sprite's uv/texture/palette block).
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx)
{
    CVec2 rect[2];
    rect[0] = spr->pos;
    rect[1] = CVec2(spr->pos.x + spr->size.x, spr->pos.y + spr->size.y);
    CTexture *tex = ctx->texture;
    int pal = ctx->palette;
    if (pal == 0) {
        Set2DTexture(tex);
    } else {
        if (g_2dBatchCount > 0)
            Flush2D();
        D3DDevice_SetPalette(0, (&tex->palette)[pal]);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
    Draw2DRects(rect, (const C2DColour *)&spr->colour, &g_2dZero, 1, (const CVec2 *)ctx);
}

// FUNCTION: 0x001c2080
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
        Set2DTexture(ctx->font->texture);
        CVec2 origin(0.0f, 0.0f);
        Draw2DRects(g_2dCorners, (const C2DColour *)&spr->colour, &origin, n, g_2dUVs);
    }
}

// FUNCTION: 0x001c51a0
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsB(spr, ctx);
    if (n > 0) {
        Set2DTexture(ctx->font->texture);
        CVec2 origin(0.0f, 0.0f);
        Draw2DRects(g_2dCorners, (const C2DColour *)&spr->colour, &origin, n, g_2dUVs);
    }
}

// FUNCTION: 0x001c5230 (NONMATCHING the shadow-offset temp sits at [esp+0x18] and the copy at [esp+0x10], original has them the other way round and loads ctx->font earlier; tried: copy-init, assign from temp, origin declared first, CVec2[2] array, operator* temp)
// Text sprite with a drop shadow: the rectangles first in black (own alpha) at the scaled offset,
// then in the sprite colour.
void Draw2DTextShadowB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsB(spr, ctx);
    if (n > 0) {
        const float *scale = (const float *)ctx;
        CVec4 shadow;
        shadow.x = 0.0f;
        shadow.y = 0.0f;
        shadow.z = 0.0f;
        shadow.w = spr->colour.w;
        CVec2 origin = spr->size * *(const CVec2 *)(scale + 4);
        Set2DTexture(ctx->font->texture);
        Draw2DRects(g_2dCorners, (const C2DColour *)&shadow, &origin, n, g_2dUVs);
        origin.x = 0.0f;
        origin.y = 0.0f;
        Draw2DRects(g_2dCorners, (const C2DColour *)&spr->colour, &origin, n, g_2dUVs);
    }
}

// FUNCTION: 0x001c2110 (NONMATCHING same slot swap as 0x1c5230; tried: same list)
void Draw2DTextShadowA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
        const float *scale = (const float *)ctx;
        CVec4 shadow;
        shadow.x = 0.0f;
        shadow.y = 0.0f;
        shadow.z = 0.0f;
        shadow.w = spr->colour.w;
        CVec2 origin = spr->size * *(const CVec2 *)(scale + 4);
        Set2DTexture(ctx->font->texture);
        Draw2DPoly(g_2dCorners, &shadow, &origin, n, g_2dUVs);
        origin.x = 0.0f;
        origin.y = 0.0f;
        Draw2DPoly(g_2dCorners, &spr->colour, &origin, n, g_2dUVs);
    }
}
