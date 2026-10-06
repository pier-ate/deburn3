// Front-end button-glyph sprites (config/tu_split.csv tu 333, 0xF2010-0xF29B0, .CRT$XCU segment
// 314: headers H1 H2 H3 H5 H4). Only 0xF2140 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f2140  (NONMATCHING: stack-slot layout only. The game puts the glyph copy at esp+8 and the 1/size temporary at esp+0x10 (the harness swaps them) and computes 1/size.x before loading size.y; convention and stores match; esc46 tried: glyph declared before the m_28 store, glyph = assignment, invSize per component, named inv temp)
// 7 callers (0xD406E ... 0xD45CD).
void CFeSpriteDef::SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id)
{
    m_28 = id;
    CVec2 glyph = g_feButtonSizes[id];
    invSize = CVec2(1.0f / glyph.x, 1.0f / glyph.y);
    pos = *anchor - *pivot * glyph;
    size = glyph;
    colour = g_feWhite;
    draw = DrawFeButtonSprite;
}

// FUNCTION: 0x000f2010 InitFeGlyphUvs (NONMATCHING: body identical except entry order: game `xor eax,eax; push esi; xor ecx,ecx`, ours `xor eax,eax; xor ecx,ecx; push esi`; tried: unrolled for, do-while, CVec2 locals (worse), float locals, y-first decl, hoisted rect temps, unsigned i)
// Converts the glyph pixel rectangles (position + size, 128x64 texture) to UVs. One caller (0x63050).
void InitFeGlyphUvs()
{
    CFeUvRect a, b;
    int i = 0;
    do {
        float pay = g_feGlyphPosA[i].y, pax = g_feGlyphPosA[i].x;
        a.u0 = pax * (1.0f / 128.0f);
        a.v0 = pay * (1.0f / 64.0f);
        a.u1 = (g_feGlyphSizeA[i].x + pax) * (1.0f / 128.0f);
        a.v1 = (g_feGlyphSizeA[i].y + pay) * (1.0f / 64.0f);
        g_feGlyphUvA[i] = a;
        float pby = g_feGlyphPosB[i].y, pbx = g_feGlyphPosB[i].x;
        b.u0 = pbx * (1.0f / 128.0f);
        b.v0 = pby * (1.0f / 64.0f);
        b.u1 = (g_feGlyphSizeB[i].x + pbx) * (1.0f / 128.0f);
        b.v1 = (g_feGlyphSizeB[i].y + pby) * (1.0f / 64.0f);
        g_feGlyphUvB[i] = b;
        i++;
    } while (i < 11);
}

// FUNCTION: 0x000f2220 DrawFeButtonSprite (NONMATCHING: instruction sequence identical, only stack-slot offsets differ: game temps at esp+0x18 and named CVec2 locals at 0x28/0x30/0x38 with corners at 0x18, ours 8 lower (temps 0x10, corners 0x10); tried: named-local orders, spr->size*ctx->scale operator form, named br/tl locals; esc46: one-expression inset (worse))
// Draws a button glyph (full rect with UV set B and the faded colour, then the inset rect with UV set A and the raw sprite colour).
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctxp)
{
    CFeButtonCtx *ctx = (CFeButtonCtx *)ctxp;
    CVec4 colour;
    colour.v = _mm_mul_ps(g_feFadeColour2.v, spr->colour.v);
    CVec2 scaled = spr->size * ctx->scale;
    CVec2 diff = g_feGlyphSizeB[ctx->glyph] - g_feGlyphSizeA[ctx->glyph];
    CVec2 prod = scaled * diff;
    CVec2 inset = prod * 0.5f;
    CVec2 origin(0.0f, 0.0f);
    CVec2 corners[2];
    Set2DTexture(g_feButtonTexture);
    corners[0] = spr->pos;
    corners[1] = spr->pos + spr->size;
    Draw2DRects(corners, (const C2DColour *)&colour, &origin, 1, (const CVec2 *)&g_feGlyphUvB[ctx->glyph]);
    corners[0] = spr->pos + inset;
    corners[1] = (spr->pos + spr->size) - inset;
    Draw2DRects(corners, (const C2DColour *)&spr->colour, &origin, 1, (const CVec2 *)&g_feGlyphUvA[ctx->glyph]);
}
