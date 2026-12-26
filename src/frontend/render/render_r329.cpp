// render_r329: the game's source file of row 329 of config/xcu/header_profiles.csv. Part of render_001.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"
#include "frontend/fefade.h"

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
    colour = g_feFade.m_white;
    draw = DrawFeFlagBox;
}

extern C2DTexture *g_feFlagBoxTexture;  // 0x00464688 (g_carSlots+0x670; placeholder name)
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
    const CVec2 &k = g_feFlagCellK2;    // matching (p8x): one name more, since the two colours are parts of one object (24 without)
    static CVec2 s_size23 = spr->size * k;
    static CVec2 s_size01 = g_feFlagCellK0 * spr->size;
    static CVec2 s_zero(0.0f, 0.0f);
    const signed char *flags = (const signed char *)ctx;
    CVec4 colours[2];
    colours[0].v = _mm_mul_ps(g_feFade.m_fade3.v, spr->colour.v);
    colours[1].v = _mm_mul_ps(g_feFade.m_fade2.v, spr->colour.v);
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
