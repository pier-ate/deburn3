// Front-end button-glyph sprites (config/tu_split.csv tu 333, 0xF2010-0xF29B0, .CRT$XCU segment
// 314: headers H1 H2 H3 H5 H4). Only 0xF2140 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f2140 ?SetupButton@CFeSpriteDef@@QAEXPBUCVec2@@0H@Z
// History (f38c MATCH: the inverse size and the glyph index are the two members of the callback context at +0x20,
// written through one `CFeButtonCtx *`, scale first; a context local copied whole 67, glyph first 44). Earlier notes: w21c (twins 0xFB810 SetupBar / 0xC7F10: SetupBar stores `*(float *)&m_28 = a` after invSize exactly like ours, so the twin does not show the early store; 8 unchanged); esc601: an EXTRA early `m_28` store through an `int *` slot right after the glyph
// copy (or `int *idSlot = &m_28` before it), with the late plain store kept, puts that early store exactly where the
// game's single store is (4, one extra instruction: not a form to keep); with only the early store in any spelling
// (slot pointer, char* offset, `spr` copy, const-ref glyph) the glyph/temp slots move (44); permuter 540 s mix: 7 only
// via a dead duplicate draw store (rejected); esc573 16 -> 8: invSize stored through a `CVec2 *inv` local; left: the m_28 store,
// game right after the glyph loads, ours after the invSize stores; tried esc573: an int pointer for m_28 (16, 8 with
// inv too), m_28 before the inv store / at the top / between glyph and inv (44-51: slots), after pos (14), a named
// r copied through inv (8); before: esc528 46 -> 16: `m_28 = id` written after the invSize store gives the game's glyph slots ([esp+8]) and temp slots; left: the game schedules the m_28 store right after the two glyph loads, ours between the invSize.x/.y stores; tried esc528: m_28 between glyph and invSize (51), at the end (worse), after pos/colour, invSize per component, inv temp, CVec2(1,1)/glyph (same), glyph decl+assign; esc334 tried glyph copy before the m_28 store (51), copy-construct, a pointer to the table entry, named inv/pos temporaries (46); stack-slot layout only. The game puts the glyph copy at esp+8 and the 1/size temporary at esp+0x10 (the harness swaps them) and computes 1/size.x before loading size.y; convention and stores match; esc46 tried: glyph declared before the m_28 store, glyph = assignment, invSize per component, named inv temp)
// 7 callers (0xD406E ... 0xD45CD).
void CFeSpriteDef::SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id)
{
    CVec2 glyph = g_feButtonSizes[id];
    // The bytes at +0x20 are the draw callback's context (DrawFeButtonSprite reads them as a CFeButtonCtx).
    // matching (f38c): both members written through one context pointer, scale first; the game then schedules
    // the glyph store right after the glyph loads and keeps the copy at [esp+8] (8 -> MATCH)
    CFeButtonCtx *c = (CFeButtonCtx *)&invSize;
    c->scale = CVec2(1.0f / glyph.x, 1.0f / glyph.y);
    c->glyph = id;
    pos = *anchor - *pivot * glyph;
    size = glyph;
    colour = g_feWhite;
    draw = DrawFeButtonSprite;
}

// FUNCTION: 0x000f2010 InitFeGlyphUvs (NONMATCHING 6; m18r unchanged, 13 forms (for / while, offsets, references, both link orders): `push esi` stays one row late; m8r unchanged, ~75 forms. DO NOT add an unused `CVec2 unused(0.0f, 0.0f);` behind `i`: it scores 0 in this harness only because the driver's frame is aligned; the real caller 0x63050 has a plain frame, so in the whole-program link the 8-aligned local brings `and esp,-8` and the score is 49. The same local without alignment (12 forms: struct, array, ints, four floats) 6; BLOCK_BORDER 12-48. m4b unchanged, 39 forms: 6 or 12-130; esc573: permuter 600 s mix: 6, not retried by hand; body identical except entry order: game `xor eax,eax; push esi; xor ecx,ecx`, ours `xor eax,eax; xor ecx,ecx; push esi`; tried: unrolled for, do-while, CVec2 locals (worse), float locals, y-first decl, hoisted rect temps, unsigned i; sv43_07: for/while (10), ++i<=10, two indices, UV pointer walk, hoisted scale locals, b-first decl, in-loop rect decls, n bound (all 2), inline GlyphUv helper (10-73), one shared rect (12); sv67_05: aggregate-init rects, src/dst pointer locals, CFeUvRect r[2], dst pointer before loads (all 2), float-index step 2 (49), byte-offset IV (41), driver call from unaligned helper / -inlT56 link flags (no change); suspect: prologue scheduling of the two IV inits, not source-reachable; esc322 class: prologue push placement (same as 0x2EBE0), skip; f3c: rects of a local type with an empty inline constructor (a, b, either, before/after i: no dead-tuple effect, 6), dst pointers taken before the loads, const CVec2 references for the four tables (6), a plain `for` (the loop is peeled: 10 rows); best score 6; n10x unchanged: an unused parameter in ESI, dead results of inline functions and 57,000 random spellings all give our order; the save must fall into block 1 of the shrink-wrapping pass, docs/research/batches/n10x.md)
// f38c (still 6): `int i; AssignRef(i, 0)` (esc631's dead-tuple lever: the push does not move), `while (++i < 11)`,
// i declared before the rects; `for (int i = 0; i < 11; i++)` / `while (i < 11)` / unsigned are fully unrolled by VC
// (449 instructions), `for (..; i != 11; ..)` keeps the loop with a jne back edge (9).
// n15x (still 6, about 340 compile-only forms): vanishing inner loops, an iterator class, a bool, __assume(i < 11), barriers, guards
// folded late, second counters, table pointers set before the loop: all keep the 64 instructions and our order of the pushes.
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

// FUNCTION: 0x000f2220 DrawFeButtonSprite
// Draws a button glyph (full rect with UV set B and the faded colour, then the inset rect with UV set A and the raw sprite colour).
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctxp)
{
    // matching (permuter_near1103b, stack-slot packing; the plain form scored 17): ctxp is cast at every use (the
    // macro; with a `CFeButtonCtx *ctx` local plus the plain sprite reads below the function differs), the sprite
    // goes through the copies s/sA/sB and the second corner is stored through a chain of pointer copies
#define ctx ((CFeButtonCtx *)ctxp)
    CVec4 colour;
    CFeSpriteDef *s = spr;
    colour.v = _mm_mul_ps(g_feFadeColour2.v, spr->colour.v);
    // the inset as one expression (with named scaled/diff locals the second corner pair's operands swap)
    CVec2 inset = ((g_feGlyphSizeB[ctx->glyph] - g_feGlyphSizeA[ctx->glyph]) * (s->size * ctx->scale)) * 0.5f;
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feButtonTexture);
    {
        CVec2 corners[2];
        corners[0] = s->pos;
        {
            CVec2 *c2 = corners;
            CVec2 *c1 = c2;
            {
                CVec2 *c = c1;
                c[1] = s->pos + s->size;
            }
        }
        CFeSpriteDef *sA = s;
        Draw2DRects((const C2DColour *)&colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvB[ctx->glyph]);
        CFeSpriteDef *sB = s;
        corners[0] = inset + sB->pos;
        corners[1] = (sA->pos + s->size) - inset;
        Draw2DRects((const C2DColour *)&s->colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvA[ctx->glyph]);
    }
#undef ctx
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
// In the order the game's dynamic initialisers (0x2B5180..) run, i.e. the original definition order.
extern CVec2 g_feFlagCellK2;            // 0x00572438 cell 2/3 size factors
extern CVec2 g_feFlagCellK0;            // 0x005723D0 cell 0/1 size factors
extern CVec2 g_feFlagCellK3;            // 0x00572440 cell 3 x offset, cells 2/3 y offset factors
extern CVec2 g_feFlagCellK1;            // 0x005723E8 cell 0/1 x offset, cell 1 y offset factors
extern CVec2 g_feFlagUv0[2];            // 0x005723A8
extern CVec2 g_feFlagUv1[2];            // 0x00572410
extern CVec2 g_feFlagUv2[2];            // 0x005723C0
extern CVec2 g_feFlagUv3[2];            // 0x005723F8

// matching (i3b): the wrapper's two reference parameters count as symbols of DrawFeFlagBox (see its note).
static __forceinline CVec2 AddVec2(const CVec2 &a, const CVec2 &b) { return a + b; }

// FUNCTION: 0x000f2570 DrawFeFlagBox (i3b 6 -> MATCH: which operand VC loads first in `[mem] * [mem]` depends on how many
// initialised locals, inline parameters and temporaries the function has, not on the source order of the product: N dead
// `int u = 0;` locals flip the products one after the other (N = 22 matches). AddVec2 at the four `c[1] =` sums and the first
// product as size * K gives the right number without dead locals. Older notes: w51g 6 unchanged: the third static's x row (`movss xmm0,[0x572438]; mulss xmm0,[esi+8]`, game: K2.x loaded first) is not reachable by source order: a file-local forceinline `r.x = K2.x * size.x; r.y = size.y * K2.y` helper (game's mixed operand order) keeps the size.x-first load and flips later products: 30; w51b 493 -> 6: the five statics are each initialised where they are
// declared (own guard bit 1..0x10 of 0x754BE0; the old `static bool s_init` flag gave one guard and a 200-insn shape), from
// CVec2 products (`size * K` expression temporaries: the game's [esp+8]/[esp+0xc] copy before the static stores); the
// fifth static (0, 0) is written and never read; c is an 8-element array whose c[2..7] the game fills with
// (pos.x + off1.x, pos.y) and never reads (frame 0x68; stores kept because c escapes to Draw2DRects); cells 2-4 are
// `c[1] = c[0] + size`; w51b 78 -> 6: the six copies are `CVec2(cx, cy)` of two float locals (`cx = pos.x + off1.x`,
// `cy = pos.y`; the game loads pos.y first and keeps both in XMM), as one repeated expression 78, a loop 84, a `corner`
// CVec2 151, pos + CVec2(..) 39, a `dead[6]` local or a pointer walk: the array is deleted as dead. Left: 2 operand rows,
// the first multiply of the third static (the game loads K2.x first and then mulss size.x, ours size first; every
// operator form of the product gives the same code, the explicit `CVec2(K2.x * size.x, size.y * K2.y)` 81, a
// `CVec2(K2.x, K2.y) * size` 30; the operand order of the products depends on the rest of the function, so re-check
// it after any change: build/agent_w51b/combo.py flips them per static)
// f38c: the game's dynamic initialisers run K2 (0x572438), K0, K3, K1, so K2 is the first of the four defined in
// the original; declaring the externs in that order changes nothing (6). build/agent_w51b/combo2.tsv: all 16
// operand-order combinations of the four products score 6, so the source order of `a * b` is not the lever.
// Draw callback of SetupFlagBox: ctx points at the four flag bytes (+0x20). The cell geometry is
// computed once from the first box drawn (function statics 0x754BB8..0x754BDC, guard 0x754BE0).
void DrawFeFlagBox(CFeSpriteDef *spr, void *ctx)
{
    // Each static has its own guard bit (0x754BE0 bits 1..0x10), initialised where it is declared.
    static CVec2 s_off3 = spr->size * g_feFlagCellK3;
    static CVec2 s_off1 = g_feFlagCellK1 * spr->size;
    static CVec2 s_size23 = spr->size * g_feFlagCellK2;
    static CVec2 s_size01 = g_feFlagCellK0 * spr->size;
    static CVec2 s_zero(0.0f, 0.0f);
    const signed char *flags = (const signed char *)ctx;
    CVec4 colours[2];
    colours[0].v = _mm_mul_ps(g_feFadeColour3.v, spr->colour.v);
    colours[1].v = _mm_mul_ps(g_feFadeColour2.v, spr->colour.v);
    // c[2..7] are filled and never read (the game keeps the stores because c escapes to Draw2DRects)
    CVec2 c[8];
    float cx = spr->pos.x + s_off1.x;
    float cy = spr->pos.y;
    c[2] = CVec2(cx, cy);
    c[3] = CVec2(cx, cy);
    c[4] = CVec2(cx, cy);
    c[5] = CVec2(cx, cy);
    c[6] = CVec2(cx, cy);
    c[7] = CVec2(cx, cy);
    Set2DTexture(g_feFlagBoxTexture);
    c[0] = CVec2(s_off1.x, 0.0f);
    c[1] = AddVec2(c[0], s_size01);
    Draw2DRects((const C2DColour *)&colours[flags[0]], &spr->pos, c, 1, g_feFlagUv0);
    c[0] = s_off1;
    c[1] = AddVec2(c[0], s_size01);
    Draw2DRects((const C2DColour *)&colours[flags[1]], &spr->pos, c, 1, g_feFlagUv1);
    c[0] = CVec2(0.0f, s_off3.y);
    c[1] = AddVec2(c[0], s_size23);
    Draw2DRects((const C2DColour *)&colours[flags[2]], &spr->pos, c, 1, g_feFlagUv2);
    c[0] = s_off3;
    c[1] = AddVec2(c[0], s_size23);
    Draw2DRects((const C2DColour *)&colours[flags[3]], &spr->pos, c, 1, g_feFlagUv3);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
