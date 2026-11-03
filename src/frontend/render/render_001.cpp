// Front-end button-glyph sprites (config/tu_split.csv tu 333, 0xF2010-0xF29B0, .CRT$XCU segment
// 314: headers H1 H2 H3 H5 H4). Only 0xF2140 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f2140  (NONMATCHING: esc334 tried glyph copy before the m_28 store (51), copy-construct, a pointer to the table entry, named inv/pos temporaries (46); stack-slot layout only. The game puts the glyph copy at esp+8 and the 1/size temporary at esp+0x10 (the harness swaps them) and computes 1/size.x before loading size.y; convention and stores match; esc46 tried: glyph declared before the m_28 store, glyph = assignment, invSize per component, named inv temp)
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

// FUNCTION: 0x000f2010 InitFeGlyphUvs (NONMATCHING: body identical except entry order: game `xor eax,eax; push esi; xor ecx,ecx`, ours `xor eax,eax; xor ecx,ecx; push esi`; tried: unrolled for, do-while, CVec2 locals (worse), float locals, y-first decl, hoisted rect temps, unsigned i; sv43_07: for/while (10), ++i<=10, two indices, UV pointer walk, hoisted scale locals, b-first decl, in-loop rect decls, n bound (all 2), inline GlyphUv helper (10-73), one shared rect (12); sv67_05: aggregate-init rects, src/dst pointer locals, CFeUvRect r[2], dst pointer before loads (all 2), float-index step 2 (49), byte-offset IV (41), driver call from unaligned helper / -inlT56 link flags (no change); suspect: prologue scheduling of the two IV inits, not source-reachable; esc322 class: prologue push placement (same as 0x2EBE0), skip; best score 6)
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

// FUNCTION: 0x000f2220 DrawFeButtonSprite (NONMATCHING: instruction sequence identical, only stack-slot offsets differ: game temps at esp+0x18 and named CVec2 locals at 0x28/0x30/0x38 with corners at 0x18, ours 8 lower (temps 0x10, corners 0x10); tried: named-local orders, spr->size*ctx->scale operator form, named br/tl locals; esc46: one-expression inset (worse); esc378 97 -> 17: corners[2] declared in an inner block after the inset math (the game overlaps it with the operator temps at 0x18: the "unused bottom 8 bytes" were our corners array being live across the whole function), `(diff * scaled) * 0.5f` (the first-loaded operand takes slot 0x28; scaled*diff 34, a prod local or an outer block: no better). Left: the second corner pair's operand order (game: pos.y via `movaps xmm2,inset.y; addss [esi+4]`, then [esi]+[esi+8]); tried inset + spr->pos, size + pos (no change); esc381: commutative operand order here is not the source order: (size + pos) for the second pair, inset + pos with it, a `const CVec2 &p = spr->pos` alias, corners[1] before corners[0] (132) all leave 17 or worse; component constructors `CVec2(pos.x + inset.x, inset.y + pos.y)` fix the second pair's x order but flip the first pair's sum and the size*scale product (28), so the order follows something function-wide (expression numbering), not the written operands; game's y is `movaps xmm2,inset.y; addss xmm2,[esi+4]` (the pos.y load folded, not hoisted above the r.x temp store as ours is). Also no gain: per-component stores (75), corners[1] - inset reusing the first pair's corner (34); esc396: `corners[0] = pos; corners[0] += inset; corners[1] = pos + size; corners[1] -= inset` (104))
// Draws a button glyph (full rect with UV set B and the faded colour, then the inset rect with UV set A and the raw sprite colour).
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctxp)
{
    CFeButtonCtx *ctx = (CFeButtonCtx *)ctxp;
    CVec4 colour;
    colour.v = _mm_mul_ps(g_feFadeColour2.v, spr->colour.v);
    CVec2 scaled = spr->size * ctx->scale;
    CVec2 diff = g_feGlyphSizeB[ctx->glyph] - g_feGlyphSizeA[ctx->glyph];
    CVec2 inset = (diff * scaled) * 0.5f;
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feButtonTexture);
    {
        CVec2 corners[2];
        corners[0] = spr->pos;
        corners[1] = spr->pos + spr->size;
        Draw2DRects((const C2DColour *)&colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvB[ctx->glyph]);
        corners[0] = spr->pos + inset;
        corners[1] = (spr->pos + spr->size) - inset;
        Draw2DRects((const C2DColour *)&spr->colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvA[ctx->glyph]);
    }
}

// The flag box (0xF24A0 / 0xF2570): a 2x2 grid of glyph cells from g_feFlagBoxTexture, each drawn in the
// "on" or "off" colour by one flag byte at +0x20. Cell sizes and UV rects are this TU's dynamically
// initialised constants (their values come from the original's .data: the MVP link overlays the snapshot).
extern float g_feFlagBoxSize;           // 0x00572428 (32.0: box width and height)
void DrawFeFlagBox(CFeSpriteDef *spr, void *ctx);       // 0x000F2570

// FUNCTION: 0x000f24a0
// Sets the sprite up as a flag box at anchor - pivot * size: the low four bits of flags pick the
// "on" cells (the bytes at +0x20, the draw callback's context).
void CFeSpriteDef::SetupFlagBox(const CVec2 *anchor, const CVec2 *pivot, int flags)
{
    unsigned char *f = (unsigned char *)this + 0x20;
    float s = g_feFlagBoxSize;
    CVec2 boxSize(s, s);
    f[0] = 0; f[1] = 0; f[2] = 0; f[3] = 0;
    if (flags & 1) f[0] = 1;
    if (flags & 2) f[1] = 1;
    if (flags & 4) f[2] = 1;
    if (flags & 8) f[3] = 1;
    pos = *anchor - *pivot * s;
    size = boxSize;
    colour = g_feWhite;
    draw = DrawFeFlagBox;
}

extern C2DTexture *g_feFlagBoxTexture;  // 0x00464688 (g_carSlots+0x670; placeholder name)
extern CVec4 g_feFadeColour3;           // 0x00557960 (g_feFade+0xE0; the "off" cell colour)
extern CVec2 g_feFlagCellK0;            // 0x005723D0 cell 0/1 size factors
extern CVec2 g_feFlagCellK1;            // 0x005723E8 cell 0/1 x offset, cell 1 y offset factors
extern CVec2 g_feFlagCellK2;            // 0x00572438 cell 2/3 size factors
extern CVec2 g_feFlagCellK3;            // 0x00572440 cell 3 x offset, cells 2/3 y offset factors
extern CVec2 g_feFlagUv0[2];            // 0x005723A8
extern CVec2 g_feFlagUv1[2];            // 0x00572410
extern CVec2 g_feFlagUv2[2];            // 0x005723C0
extern CVec2 g_feFlagUv3[2];            // 0x005723F8

// FUNCTION: 0x000f2570 DrawFeFlagBox (NONMATCHING MVP draft from the disassembly (mvploop8); the game also
// builds a dead 6-corner array from spr->pos, omitted)
// Draw callback of SetupFlagBox: ctx points at the four flag bytes (+0x20). The cell geometry is
// computed once from the first box drawn (function statics 0x754BB8..0x754BDC, guard 0x754BE0).
void DrawFeFlagBox(CFeSpriteDef *spr, void *ctx)
{
    static CVec2 s_off3, s_off1, s_size23, s_size01;
    static bool s_init;
    const signed char *flags = (const signed char *)ctx;
    if (!s_init) {
        s_off3   = CVec2(spr->size.x * g_feFlagCellK3.x, spr->size.y * g_feFlagCellK3.y);
        s_off1   = CVec2(spr->size.x * g_feFlagCellK1.x, spr->size.y * g_feFlagCellK1.y);
        s_size23 = CVec2(spr->size.x * g_feFlagCellK2.x, spr->size.y * g_feFlagCellK2.y);
        s_size01 = CVec2(spr->size.x * g_feFlagCellK0.x, spr->size.y * g_feFlagCellK0.y);
        s_init = true;
    }
    CVec4 colours[2];
    colours[0].v = _mm_mul_ps(g_feFadeColour3.v, spr->colour.v);
    colours[1].v = _mm_mul_ps(g_feFadeColour2.v, spr->colour.v);
    Set2DTexture(g_feFlagBoxTexture);
    CVec2 c[2];
    c[0] = CVec2(s_off1.x, 0.0f);
    c[1] = CVec2(s_off1.x + s_size01.x, s_size01.y);
    Draw2DRects((const C2DColour *)&colours[flags[0]], &spr->pos, c, 1, g_feFlagUv0);
    c[0] = CVec2(s_off1.x, s_off1.y);
    c[1] = CVec2(s_off1.x + s_size01.x, s_off1.y + s_size01.y);
    Draw2DRects((const C2DColour *)&colours[flags[1]], &spr->pos, c, 1, g_feFlagUv1);
    c[0] = CVec2(0.0f, s_off3.y);
    c[1] = CVec2(s_size23.x, s_off3.y + s_size23.y);
    Draw2DRects((const C2DColour *)&colours[flags[2]], &spr->pos, c, 1, g_feFlagUv2);
    c[0] = CVec2(s_off3.x, s_off3.y);
    c[1] = CVec2(s_off3.x + s_size23.x, s_off3.y + s_size23.y);
    Draw2DRects((const C2DColour *)&colours[flags[3]], &spr->pos, c, 1, g_feFlagUv3);
}

