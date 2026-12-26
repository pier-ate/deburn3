// render_004 (config/tu_split.csv 0xF67B0-0xF8480): front-end text measuring.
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
#include "cg1/twodtext.h"
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/maths.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"          // Vec4Min
#include "render/graphicsmgr.h"

// FeTextDrawA (0xF7C20) and its strip builder (0xF7710): the italic front-end text. The glyphs go into the 2D
// library's scratch strip (g_2dCorners / g_2dUVs): 4 points per glyph, joined by 2 degenerate points.
#include "core/vec2init.h"
#include "frontend/textsprite.h"
#include "core/vec4init.h"
#include "cg1/twod.h"
float MeasureFeText(const unsigned short *text, unsigned char flags);

// The text-sprite fields SetText fills after the common ones (+0x20 .. +0x37).
struct SFeTextTail
{
    const unsigned short *text;         // +0x20
    float                 invWidth;     // +0x24 1 / the string's width (0 when it has none)
    float                 invX;         // +0x28
    float                 invY;         // +0x2C
    unsigned char         colour[3];    // +0x30 colour clamped to 1, as bytes
    unsigned char         flags;        // +0x33
    unsigned char         colour2[3];   // +0x34
    unsigned char         zero;         // +0x37
};

void FeTextDrawA(CFeSprite *spr, void *ctx);            // 0xF7C20 (flags & 0x10)
void FeTextDrawB(CFeSprite *spr, void *ctx);            // 0xF6DC0
void NullFunction();                                    // 0x20CD0

// Componentwise min for SetText. The asm names the reference parameters themselves, not address locals as
// collisionhull.h's Vec4Min does: inlined, `a` is then the caller's own pointer parameter (the game reads
// colour / colour2 straight from their parameter slots, `mov esi, [ebp+0x10]`) and only &one is spilled.
// esc684: with Vec4Min's `pa = &a` copy each colour pointer got a second slot, and SetText's convention came
// out as pos=EAX, pivot=ECX with text on the stack; with this form it is the game's text=EAX, pivot=ECX.
static inline CVec4 FeVec4Min(const CVec4 &a, const CVec4 &b)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
#else
    return Vec4Min(a, b);
#endif
}

// FUNCTION: 0x000f68e0 ?SetText@CFeSprite@@
// (esc684 120 -> 6: the game's convention (text=EAX, pivot=ECX, pos on the stack, ret 0x20) with FeVec4Min above
// naming its reference parameters in the asm, and one CVec4 `b` for both byte colours. f3c 6 -> MATCH: the two
// reciprocals are stored through one `float *inv = &t->invX` pair pointer; with `t->invX = ..; t->invY = ..` the
// text store sank below the two divss and `lea ecx, [one]` rose above them. No better before that: text stored
// before Place / through this (19), after the floats (10-11), a named CVec2 size (6), Vec4Min with pointer
// parameters, 1/sx and 1/height in locals, Place written out (62), `one.x / sx` (58).)
// Lays a string out in this sprite: its width is measured, scaled by height * scale and limited to
// maxWidth; the sprite is placed at pos - pivot * size and takes the colour(s) and a draw callback.
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const unsigned short *text, unsigned char flags, float maxWidth)
{
    CONV_STACK_THIS();
    CONV_STACK(height);
    CONV_STACK(scale);
    CONV_STACK(maxWidth);
    CVec4 one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 1.0f;
    one.w = 1.0f;
    float w = MeasureFeText(text, flags);
    float sx;
    float invW = 0.0f;
    PFN_FeSpriteFn fn;
    if (w > 0.0f) {
        sx = MinF(w * height * scale, maxWidth);
        invW = 1.0f / w;
        fn = (flags & 0x10) ? FeTextDrawA : FeTextDrawB;
    } else {
        sx = height;
        fn = (PFN_FeSpriteFn)NullFunction;
    }
    CVec4 c;
    if (flags & 8) {
        c = *colour;
    } else {
        c.x = 1.0f;
        c.y = 1.0f;
        c.z = 1.0f;
        c.w = colour->w;
    }
    Place(*pos, *pivot, CVec2(sx, height), c, fn);
    SFeTextTail *t = (SFeTextTail *)((char *)this + 0x20);
    t->text = text;
    float *inv = &t->invX;              // the (1 / width, 1 / height) pair
    inv[0] = 1.0f / sx;
    inv[1] = 1.0f / height;
    t->invWidth = invW;
    CVec4 b =FeVec4Min(*colour, one) * 255.99f;
    t->colour[0] = (unsigned char)b.x;
    t->colour[1] = (unsigned char)b.y;
    t->colour[2] = (unsigned char)b.z;
    b = FeVec4Min(*colour2, one) * 255.99f;
    t->colour2[0] = (unsigned char)b.x;
    t->colour2[1] = (unsigned char)b.y;
    t->colour2[2] = (unsigned char)b.z;
    t->flags = flags;
    t->zero = 0;
}

// w33c: CFont::Find with the character as an int (the game's first lookup zero-extends it with movzx; esc546, render2d_005).
static __forceinline const CFontGlyph *FeFindGlyphInt(const CFont *font, int c)
{
    const CFontGlyph *g = font->buckets[c & 0x7F];
    while (g->code != (unsigned short)c && g != font->last)
        g++;
    return g;
}

// FUNCTION: 0x000f6b40 BuildFeTextRects (MATCH since h10d, 130 -> 0: the write pointers and n are set right after the first
// lookup (-> 2), pos is declared before ts / scale (the order of two loads in front of the loop, -> 0). h9p 149 -> 130 (form
// found by h8p): scale and pos are updated in place as CVec2s, no scalar copies of width / x / y and no pin on pos.
// Older notes: f43i 154 -> 149(CONV_EXPOSE(pos): the game's pos is a stack slot; ts / scale / n / x / y / w / kern / corner exposed too are worse, 158-245); f43h 163 -> 154: (a) the character is ONE int variable for both lookups (`int ch = *text;` before the first Find, `ch = *text; if (!(unsigned short)ch) return n;` in the loop: the game's `movzx edi,[edi]; test di,di`; a loop-local `int ch` is 168, it flips two commutative float operands of the body); (b) CONV_EXPOSE(tail) for CONV_STACK(tail): tail's slot is really its own, so the text is parked in spr's slot [ebp+8] as in the game. Tried f43h: a member-wise user copy of texSize through a derived CVec2 constructor (185: the floats are forwarded, VC resolves `this`), no pin on spr (174: spr arrives in EDX), tail read through a volatile view at every use (199: the game's text / tail rows, but spr in ESI and the flags tested from memory), `int n = 0` after corner / uv with the exposed tail (240). The twin 0x1C4FA0 shows the cause is not g_graphicsManager.m_font: there the font is a local in EDI and is NOT reloaded, while ctx is re-read from [ebp+0xc] after each CVec2 store group as tail is here: the game treats every store to the CVec2 locals as a write that may hit an address-taken parameter or a global, ours forwards through them; w57d 229 -> 163:`int n = 0;` declared right before the loop (after kern / y), not at the top: n then lives in EAX across the loop as the game's (the dword-copy scratch becomes EDI as the game's); tried and worse: corner / uv declared after kern / y (205), `flags` read once into a local after pos (193), n before y (163, same); left: tail in EBX / spr reloaded in ours, spr in EBX and tail reloaded from [ebp+0xc] in the game (the pin makes tail a stack variable: ours CSEs its loads), the three g_graphicsManager.m_font reloads, the head CVec2 temporaries order; w49ad 232 -> 229: the in-loop lookup through FeFindGlyphInt as the first one (the int char: the game's `movzx edi,[edi]` + `mov ecx,edi; and ecx,0x7f; cmp word [ecx+0x1c],di`); the g_graphicsManager.m_font reload is register pressure, not aliasing (the game's Find clobbers ECX = font with `mov ecx,[ecx+0x1c]`, so the texSize reads reload g_graphicsManager.m_font; ours keeps font in EDX/EBX): field-wise `ts.x = g_graphicsManager.m_font->texSize.x; ts.y = ..` is 248 and `spr->size * CVec2(g_graphicsManager.m_font->texSize.x, .y)` 236 (both load the floats straight from the font register); left: n in EAX across the loop (ours spills it into the tail slot [ebp+0xc] because EAX is the dword-copy scratch, the game's scratch is EDI), spr in EBX / tail reloaded for the flags, the three g_graphicsManager.m_font reloads; w21c 234 -> 232 (twin 0x4B280): `x = g->advance * w + x; x += kern;` gives the game's mulss / +x / +kern order (one expression `+ x + kern` emitted +kern before +x); left: the game re-reads g_graphicsManager.m_font three times (Find, texSize.x, texSize.y: ours once, kept in EDX), spr in EBX / text in spr's slot, n in EAX (ours in the tail slot), the loop char load `movzx edi,[edi]` (ours `xor edi,edi; mov di,[eax]`, the twin the reverse), the flags byte load sits after the pos copy in the game; esc440 352 -> 234: written in its twin FeTextRectsB's (0x1C4FA0) CVec2-temporary form (ts copy, scale = size * ts, pos copy, off/tl/ext temporaries, *corner++), with g_graphicsManager.m_font read at each use (no font local: the game reloads it); left: the game re-reads g_graphicsManager.m_font between texSize.x and .y (ours loads both at once), spr=EBX/text in spr's arg slot; tried: spr->size * CVec2(g_graphicsManager.m_font->texSize.x, .y) (238); earlier: p551 harness build (was an MVP draft, mvploop35): both params on the stack (CONV_STACK) as the game; the font-scale CVec2 prologue now has the game's shape; differs: the game has no `and esp,-8` (frame 0x44, ours 0x2c + realign), keeps spr in EBX and the glyph/loop floats in stack slots, ours keeps them in XMM registers; tried: plain float locals, CONV_STACK, CVec2 scale local)
// spr and tail on the stack (convprobe 0xF6B40: stack[+4,+8], caller-pop). The upright text's layout: one axis-aligned rectangle per visible glyph,
// g_2dCorners[2i] / [2i+1] = min / max corner and g_2dUVs the same for the uvs. Returns the glyph count.
int BuildFeTextRects(CFeSprite *spr, SFeTextTail *tail)
{
    CONV_STACK(spr);
    CONV_EXPOSE(tail);                  // f43h: its slot stays its own (the text is parked in spr's, as the game's [ebp+8])
    const unsigned short *text = tail->text;
    int ch = *text;
    const CFontGlyph *g = FeFindGlyphInt(g_graphicsManager.m_font, ch);
    CVec2 *corner = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    int n = 0;
    CVec2 pos;
    CVec2 ts = g_graphicsManager.m_font->texSize;
    CVec2 scale = spr->size * ts;
    scale.x *= tail->invWidth;
    pos = spr->pos;
    if (!(tail->flags & 0x40))
        pos.x -= g->offset.x * scale.x;
    float kern = 0.0f;
    if (tail->flags & 0x20)
        kern = g_graphicsManager.m_font->Find(' ')->advance * scale.x * -0.2f;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            CVec2 off = g->offset * scale;
            CVec2 tl = pos + off;
            *corner++ = tl;
            *uv++ = g->uv;
            CVec2 ext = g->uvSize * scale;
            *corner++ = tl + ext;
            *uv++ = g->uv + g->uvSize;
            n++;
        }
        text++;
        ch = *text;
        if (!(unsigned short)ch)
            return n;
        pos.x = g->advance * scale.x + pos.x;
        pos.x += kern;
        g = FeFindGlyphInt(g_graphicsManager.m_font, ch);
    }
}
extern SVec2Init g_feGlowOffsetsData[];  // 0x00408FE0 (unit offsets of the glow passes)
#define g_feGlowOffsets ((CVec2 *)g_feGlowOffsetsData)

// CVec2's component product with the x factor read through MATCH_VOLATILE (matching only: the glow loop below loads a.x
// first, and the plain operator* puts the other factor first there).
static __forceinline CVec2 MulLeftFirst(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = *(MATCH_VOLATILE const float *)&a.x * b.x;
    r.y = a.y * b.y;
    return r;
}

// FUNCTION: 0x000f6dc0 FeTextDrawB (MATCH, l3b 2 -> 0: volatile reads of size.x at the top (it turns the glow loop's product
// round, 6) and of scale.x in the glow loop. h9p 664 -> 2: c0 / c1 at function level and pts / uv / cols shared by the two
// arms (664 -> 66), the rectangle's corners filled in place, pts[2] before pts[1] (29 -> 2). Left: one commuted product,
// `size.x * tail->invX` (the game loads size.x first); reference, copy and member forms of both operands tried.
// l1t: `sx = size.x; sx *= invX;` 8, ternaries with equal arms 8-53; a volatile read of size.x gives the entry's product but
// turns a later `size.x` product round (6). 10 forms, 2 at best.
// Older notes, for the form before h9p: w48l 670 -> 664 (`float h = spr->size.y` read once in the vertical arm); tried and worse: pts / uv filled in place (`pts[3] = *--r; pts[0] = *--r; pts[1] = CVec2(pts[0].x, pts[3].y) ...`) 687; left: frame 0x144 vs 0x114 (three 16-byte slots more), homes (game spr=EDI tail=ESI count=EBX, ours spr=ESI tail=EBX count=EDI), ~27 extra copy insns in the two loop bodies; the do-while / kFeStripPoints levers of FeTextDrawA do not apply (B walks r / t pointers and passes local pts / uv arrays) | w45b 814 -> 670 (insns 525 -> 512, game 485): both gradient arms build cols[4] by statements, `cols[0] = Lerp(..); cols[3] = Lerp(..); cols[1] = <the one that is copied, x arm cols[3], y arm cols[0]>; cols[2] = <the other>` (the game's colour copies: one scalar copy of each Lerp result right after it, the other two by movaps: 814 -> 702; the `CVec4 left, right; cols = { left, left, right, right }` form copied all four by dwords; the x arm of the game runs left, right, left, right (bytes at 0xF7326: cols[2] = the first Lerp, cols[1] = the second; behaviour fix: the x arm used to be left, left, right, right); the glow step as in FeTextDrawA: `glow.v = spr->colour.v` (the game's one movaps), `glowK = (float)zero * (0.2f / 255.0f); glow.w = glowK * colour.w` (the constant multiplies first; one expression put colour.w first), `scale = scale * spr->size` and `off = scale * g_feGlowOffsets[i]` (the size / offset operand loads first): 702 -> 670; tried and worse: cols {left, right, left, right} from named locals (786), chained `cols[2] = cols[0] = Lerp()` (757), pts / uv arrays filled in place `pts[3] = *--r; pts[0] = *--r` (729; the game does keep br / tl in the array slots, 0xB0 / 0x98, but the order of the remaining stores then differs); left: homes (game spr=EDI tail=ESI count=EBX, ours spr=ESI tail=EBX count=EDI), frame 0x114 vs 0x124 (ours has one more 16-byte local), ~28 extra copy insns in the two loop bodies, slots). Earlier w44b 1040 -> 814 (insns 571 -> 525, game 485): the gradient loops are do-while pointer walks, no pre-test (`r = g_2dCorners + 2 * count; do { CVec2 br = *--r, ubr = *--t; CVec2 tl = *--r, utl = *--t; ..} while (r > g_2dCorners)`: the game's `sub ebx,8` twice, `cmp ebx, g_2dCorners; ja`), and the quad / uv arrays are loop-local aggregate initialisers of the four CVec2 locals (`CVec2 pts[4] = { tl, CVec2(tl.x, br.y), CVec2(br.x, tl.y), br }`: 1040 -> 1017 -> 908 -> 814; assigning pre-declared arrays element by element was +30 insns); left: homes (game spr=EDI tail=ESI count=EBX, ours spr=ESI tail=EBX count=EDI), frame 0x114 vs 0x124, ~40 extra copy insns in the two loop bodies (ours loads both uv halves into registers up front); esc455 1269 -> 1081: FeTextDrawA's operator-form gradient (k, c0 = c0 * k, two Lerp results per rectangle into a cols[] initialiser; 1119) and glow step (1081); left: the per-rectangle corner/uv quad build and slots; earlier: p567 harness build (was an MVP draft); from the disassembly (mvploop35); esc181: 1359 -> 1355 with FeTextDrawA's head form (g_graphicsManager.m_font local, Vec2 scale, DrawRectsRef temporaries); left: the game keeps 0.0 in XMM7 across the head (re-zeroed after every call), the gradient tail (485 vs 563 insns))
// Draw callback of the upright text sprites (SetText with flags & 0x10 clear: the HUD's text). The same
// passes as FeTextDrawA (shadow 2, outline 1, flat 8 or a vertical / horizontal (4) two-colour gradient,
// glow +0x17), drawn as glyph rectangles (Draw2DRects 0x1C7430) instead of a slanted strip; the gradient
// draws each glyph as a 4-point coloured strip (0x1C7960), last glyph first.
void FeTextDrawB(CFeSprite *spr, void *ctx)
{
    // h9p: c0 / c1 at function level and pts / uv / cols shared by the two gradient arms (the game's frame).
    CVec2 zero(0.0f, 0.0f);
    const CFont *font = g_graphicsManager.m_font;
    SFeTextTail *tail = (SFeTextTail *)ctx;
    float alpha2 = spr->colour.w * spr->colour.w;
    const CVec2 &size = spr->size;
    CVec2 scale = Vec2(*(MATCH_VOLATILE const float *)&size.x * tail->invX, size.y * tail->invY);   // matching: read first
    CVec4 c0, c1;
    int count;
    count = BuildFeTextRects(spr, tail);
    Set2DTexture((C2DTexture *)font->texture);
    if (tail->flags & 2) {
        // CVec4 (16-byte aligned), not C2DColour: Draw2DRects packs the colour with movaps (#GP in r7)
        CVec4 shadow;
        shadow.y = shadow.x = 0.0f; shadow.z = 0.0f;
        shadow.w = alpha2 * 0.75f;
        DrawRectsRef(&shadow, scale * 2.5f, count);
    }
    if (tail->flags & 1) {
        CVec4 outline;
        outline.w = alpha2;
        outline.x = 0.0f; outline.y = 0.0f; outline.z = 0.0f;
        CVec2 off = scale * 1.2f;
        float ny = 0.0f - off.y;
        for (int i = 2; i != 0; i--) {
            DrawRectsRef(&outline, off, count);
            float nx = 0.0f - off.x;
            DrawRectsRef(&outline, Vec2(nx, ny), count);
            off.x = nx;
        }
    }
    if (tail->flags & 8) {
        Draw2DRects((const C2DColour *)&spr->colour, &zero, g_2dCorners, count, g_2dUVs);
    } else {
        // esc455: operator form as FeTextDrawA (k through operator*(float), c0 = c0 * k, Lerp asm per corner pair).
        CVec4 cols[4];
        CVec4 k = spr->colour * (1.0f / 255.0f);
        c0.x = (float)tail->colour[0];
        c0.y = (float)tail->colour[1];
        c0.z = (float)tail->colour[2];
        c0.w = 255.0f;
        c1.x = (float)tail->colour2[0];
        c1.y = (float)tail->colour2[1];
        c1.z = (float)tail->colour2[2];
        c1.w = 255.0f;
        c0 = c0 * k;
        c1 = c1 * k;
        const CVec2 *r = &g_2dCorners[count * 2];
        const CVec2 *t = &g_2dUVs[count * 2];
        CVec2 pts[4], uv[4];                    // the glyph's corners: 0 and 3 read back, 1 and 2 mixed from them
        if (tail->flags & 4) {
            float x0 = g_2dCorners[0].x;
            float span = g_2dCorners[2 * count - 1].x - x0;
            x0 -= span * 0.005f;
            float inv = 0.990099f / span;
            do {
                pts[3] = *--r;
                uv[3] = *--t;
                pts[0] = *--r;
                uv[0] = *--t;
                pts[2].x = pts[3].x;
                pts[2].y = pts[0].y;
                pts[1].x = pts[0].x;
                pts[1].y = pts[3].y;
                uv[2].x = uv[3].x;
                uv[2].y = uv[0].y;
                uv[1].x = uv[0].x;
                uv[1].y = uv[3].y;
                // The game's colours run left, right, left, right here (a quirk of the horizontal arm: the
                // second vertex gets the right-hand colour); the vertical arm below is bottom, bottom, top, top.
                cols[0] = Lerp(c0, c1, (pts[0].x - x0) * inv);
                cols[3] = Lerp(c0, c1, (pts[3].x - x0) * inv);
                cols[2].v = cols[0].v;
                cols[1].v = cols[3].v;
                Draw2DColouredVerts(&zero, pts, 4, uv, cols);
            } while (r > g_2dCorners);
        } else {
            float h = spr->size.y;
            float y0 = spr->pos.y - h * 0.005f;
            float inv = 0.990099f / h;
            do {
                pts[0] = *--r;
                uv[0] = *--t;
                pts[3] = *--r;
                uv[3] = *--t;
                pts[1].x = pts[3].x;
                pts[1].y = pts[0].y;
                pts[2].x = pts[0].x;
                pts[2].y = pts[3].y;
                uv[1].x = uv[3].x;
                uv[1].y = uv[0].y;
                uv[2].x = uv[0].x;
                uv[2].y = uv[3].y;
                cols[0] = Lerp(c0, c1, (pts[0].y - y0) * inv);
                cols[3] = Lerp(c0, c1, (pts[3].y - y0) * inv);
                cols[1].v = cols[0].v;
                cols[2].v = cols[3].v;
                Draw2DColouredVerts(&zero, pts, 4, uv, cols);
            } while (r > g_2dCorners);
        }
    }
    if (tail->zero) {
        CVec4 glow;
        glow.v = spr->colour.v;                  // the game copies the colour with one movaps
        glow.w = (float)tail->zero * (0.2f / 255.0f);
        glow.w *= spr->colour.w;
        // esc455: operator form as FeTextDrawA (w45b: the size operand loads first, scale * size).
        scale = scale * spr->size;
        scale = scale * 0.06f;
        scale.x = tail->invWidth * scale.x;
        Set2DMode(1);
        for (int i = 0; i < 8; i++) {
            CVec2 off = MulLeftFirst(scale, g_feGlowOffsets[i]);
            Draw2DRects((const C2DColour *)&glow, &off, g_2dCorners, count, g_2dUVs);
        }
        Set2DMode(0);
    }
}

// h13b 118 -> MATCH: g_graphicsManager.m_font in a local read before the first lookup (CFont::Find for all three lookups), the tail's flags in a
// byte local, the size as a reference, the space's advance scaled in three statements (as BuildTextSpriteStrip), the baseline
// after the scale.
// FUNCTION: 0x000f7710 BuildFeTextStrip (MATCH since h13b; earlier history: h10d 365 -> 118: walking pts / uvs pointers set right after the first
// lookup, as in BuildTextSpriteStrip 0xF86A0 (MATCH); the loop agrees but for the slots. Left: the first lookup (the game keeps
// tail in EDX and g_graphicsManager.m_font in ECX up to the ' ' lookup, ours tail in ECX), uvs - 1 in [ebp+8] and count in [ebp-0xc]. h9p 473 -> 375: the character is one int for both lookups, pos is a stack
// object, scale.x is scaled in place, the join arm copies uvs before pts; 1,463 climbed forms. Left: as below, the homes of
// count and the uvs - 1 pointer and the per-pointer adds. Older notes: w51b no change (473; game 333 insns, ours 320: the game updates its ten IVs one by one next to their last use, ours at the end of the arm with `mov eax,0x10`): tried pts/uvs/count declaration permutations, `CVec2 *p = pts + count` locals (481), `count++` between stores (592), pts stores then uvs stores (504), uv before pts store (477), pos as two floats (557), scale.y local; w33c 474 -> 473: the first lookup through FeFindGlyphInt (int char: the game's movzx + `cmp word [ebx+0x1c],cx`, esc546); the remaining gap is allocation and the induction-variable set: the game keeps font NOT live across the first lookup (the sentinel `mov esi,[esi+0x1c]` clobbers it and g_graphicsManager.m_font is re-read into ECX after the shear divide), g in [ebp-8], tail in EDX and text in ECX; both sides have the same ten IVs (pts/uvs at count-1 .. count+3) but the game keeps count in [ebp-0xc] and the uvs-8 pointer in the dead arg slot [ebp+8] (ours the reverse) and adds each IV separately at the loop bottom (ours `mov eax,0x10; add ..,eax`); tried: CONV_EXPOSE(g) (543: g stored to [ebp-0x5c], no g_graphicsManager.m_font reload); esc453 843 -> 474: 843 -> 474: CVec2-operator form as its twin BuildFeTextRects
// (every corner/uv pair a named CVec2 the game copies out with integer moves; tl = off + CVec2(pos.x, pos.y)
// 488 -> 474); left: scheduling of the copy-outs, IV registers, the first glyph lookup (xor/mov di vs movzx), the
// game re-reads g_graphicsManager.m_font after it and keeps g in [ebp-8]; was a p560 harness build of an MVP draft, mvploop8)
// w59d (473 unchanged): tools/stmtsweep.py runs 0-2 (the tl/br shear adds, the count>0 arm's five statements, the main arm's nine
// stores): every valid move 478-485, none better. The game's IV adds sit next to each spilled IV's last use inside the count>0 arm
// (`mov ebx,[ebp-0x14]; add ebx,0x10; mov [ebp-0x14],ebx`), ours `mov eax,0x10; add [mem],eax` at the arm's end.
// spr=EAX, tail on the stack. Returns the number of strip points (at most 0x1F7 + 6).
int BuildFeTextStrip(CFeSprite *spr, SFeTextTail *tail)
{
    CONV_STACK(tail);
    const unsigned short *text = tail->text;
    CONV_EXPOSE(text);
    const CFont *font = g_graphicsManager.m_font;
    int ch = *text;
    const CFontGlyph *g;
    g = font->Find(ch);
    CVec2 *pts = g_2dCorners;
    CVec2 *uvs = g_2dUVs;
    int count = 0;
    const CVec2 &size = spr->size;
    float shear = (tail->invX / tail->invY) * (spr->size.x / spr->size.y);
    shear *= 0.3f;
    CVec2 ts = font->texSize;
    CVec2 scale;
    scale = ts * size;
    float baseline = spr->size.y * font->baseline + spr->pos.y;
    scale.x *= tail->invWidth;
    CVec2 pos;
    pos = spr->pos;
    unsigned char flags = tail->flags;
    if (!(flags & 0x40))
        pos.x -= g->offset.x * scale.x;
    float kern = 0.0f;
    if (flags & 0x20) {
        kern = font->Find(' ')->advance;
        kern *= scale.x;
        kern *= -0.2f;
    }
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if ((unsigned int)count > 0x1F7)   // unsigned here (ja), signed in the join test (jle)
                return count;
            CVec2 off = g->offset * scale;
            CVec2 tl = pos + off;
            CVec2 br = scale * g->uvSize + tl;
            float sTop = (baseline - tl.y) * shear;
            float sBot = (baseline - br.y) * shear;
            CVec2 c1 = CVec2(br.x + sTop, tl.y);
            CVec2 c2 = CVec2(tl.x + sBot, br.y);
            tl.x += sTop;
            br.x += sBot;
            CVec2 uv0 = g->uv;
            CVec2 uv1 = g->uvSize + uv0;
            CVec2 u1 = CVec2(uv1.x, uv0.y);
            CVec2 u2 = CVec2(uv0.x, uv1.y);
            if (count > 0) {
                pts[0] = pts[-1];
                uvs[0] = uvs[-1];
                pts[1] = tl;
                uvs[1] = uv0;
                pts += 2;
                uvs += 2;
                count += 2;
            }
            pts[0] = tl;
            uvs[0] = uv0;
            pts[1] = c1;
            uvs[1] = u1;
            pts[2] = c2;
            uvs[2] = u2;
            pts[3] = br;
            uvs[3] = uv1;
            pts += 4;
            uvs += 4;
            count += 4;
        }
        text++;
        ch = *text;
        if (!(unsigned short)ch)
            return count;
        pos.x = g->advance * scale.x + pos.x;
        pos.x += kern;
        g = font->Find(ch);
    }
}


static const int kFeStripPoints = 508;

// FUNCTION: 0x000f7c20 FeTextDrawA (MATCH since h9c, 4 -> 0: the invariant `0.990099f / h` written at both uses instead of
// a local before the loop. h9p 337 -> 4: q set before the direction test and colours by statements
// (155), c0 / c1 at function level (144 -> 13), one off for both shadow passes (11 -> 4). Left: the stack slots of y0 and inv
// in the vertical arm are crossed (0x18 / 0x38); declaration order and names do not move them.
// Older notes, for the form before h9p: w48l 586 -> 382 (insns 468 -> 457 = the game's): the gradient loops are do-while with the decrement first (`q = g_2dCorners + count + 2; do { q -= 6; ..; } while (q > g_2dCorners);`: the game's `sub ebx,0x30` at the top and `cmp ebx, corners; ja`, the old `for (;; q -= 6) { ..; if (q <= corners) break; }` gave `jbe exit` + `jmp back`) 586 -> 523 -> 490; the uv pointer `q + kFeStripPoints` (508 points: the game folds the 0xFE0 distance into one lea, `q + (g_2dUVs - g_2dCorners)` computed it at run time) 490 -> 404; `float h = spr->size.y` read once for y0 and inv (the game keeps it in a register) -> 382; the vertical arm's cols by statements (cols[0] = Lerp; cols[3] = Lerp; cols[1] = cols[0]; cols[2] = cols[3]) 586 -> 524; left: homes (game spr=EDI tail=ESI, ours spr=ESI tail=EDI; count=EBX now agrees), frame 0x104 vs 0x114, slots) | w45b 631 -> 586: the glow step in FeTextDrawB's w45b form (`glow.v = spr->colour.v`, `glowK = (float)zero * K; glow.w = glowK * colour.w`, `scale = scale * spr->size`, `off = scale * g_feGlowOffsets[i]`: the game's movaps colour copy, constant-first product and size-first operand loads); earlier esc455 1001 -> 688: the gradient in operator form (k = colour * (1/255), byte colours into CVec4s then `c0 = c0 * k`, each corner colour the inline Lerp asm copied into a cols[] initialiser: 1001 -> 721) and the glow step as `scale = size * scale; scale = scale * 0.06f; scale.x *= invWidth`, off = g_feGlowOffsets[i] * scale (721 -> 688); left: slots/scheduling, 17 more insns; untested: the flat arm laid out first; earlier: p567 harness build (was an MVP draft, mvploop8); esc181: 1075 -> 1030, the head in the render2d_005 form: g_graphicsManager.m_font read into a local before BuildFeTextStrip (the game loads it first and keeps it in a slot), scale through Vec2 (product copied out of a temp), shadow zeroed with one movaps, the shadow/outline offsets as DrawStripRef reference temporaries (`scale * 2.5f`, `off = scale * 1.2f`, Vec2(nx, ny) with ny hoisted and nx stored back after the call); the head blocks now differ only in slots. Left: the flat-colour (flags & 8) draw is laid out after the gradient in ours, and the gradient/glow tail)
// g_2dUVs (0x4A0AB0) follows g_2dCorners (0x49FAD0) by 508 points: the game folds the distance (+0xFE0) into one lea.
// Draw callback of the front-end text sprites (ctx = the text tail at +0x20). Flag bits (+0x13):
// 2 = drop shadow, 1 = outline (four diagonal copies), 8 = flat colour, else a two-colour gradient
// (bytes +0x10 / +0x14), vertical or, with 4, horizontal; +0x17 = additive glow (8 copies).
void FeTextDrawA(CFeSprite *spr, void *ctx)
{
    // h9p: c0 / c1 are declared at function level (they do not share shadow's slot in the game), off serves both
    // shadow passes, the strip pointer q is set before the direction test.
    CVec4 c0, c1;
    const CFont *font = g_graphicsManager.m_font;
    CVec2 zero(0.0f, 0.0f);
    const CVec2 &size = spr->size;
    float alpha2 = spr->colour.w * spr->colour.w;
    const SFeTextTail *tail = (const SFeTextTail *)ctx;
    CVec2 scale = Vec2(tail->invX * size.x, size.y * tail->invY);
    CVec4 shadow;
    shadow.v = _mm_setzero_ps();
    int count;
    count = BuildFeTextStrip(spr, (SFeTextTail *)tail);
    CVec2 off;
    Set2DTexture((C2DTexture *)font->texture);
    if (tail->flags & 2) {
        shadow.w = alpha2 * 0.75f;
        off = scale * 2.5f;
        DrawStripRef(&shadow, off, count);
    }
    if (tail->flags & 1) {
        shadow.w = alpha2;
        off = scale * 1.2f;
        float ny = 0.0f - off.y;
        for (int i = 2; i != 0; i--) {
            DrawStripRef(&shadow, off, count);
            float nx = 0.0f - off.x;
            DrawStripRef(&shadow, Vec2(nx, ny), count);
            off.x = nx;
        }
    }
    if (tail->flags & 8) {
        Draw2DTexturedStrip(&spr->colour, &zero, g_2dCorners, count, g_2dUVs);
    } else {
        // esc455: operator form (k = colour * (1/255) through operator*(float), the byte colours built in
        // CVec4s then `c0 = c0 * k`, each vertex colour the inline Lerp asm stored into cols[]).
        CVec4 k = spr->colour * (1.0f / 255.0f);
        c0.x = (float)tail->colour[0];
        c0.y = (float)tail->colour[1];
        c0.z = (float)tail->colour[2];
        c0.w = 255.0f;
        c1.x = (float)tail->colour2[0];
        c1.y = (float)tail->colour2[1];
        c1.z = (float)tail->colour2[2];
        c1.w = 255.0f;
        c0 = c0 * k;
        c1 = c1 * k;
        CVec2 *q = g_2dCorners + count + 2;
        if (tail->flags & 4) {
            float x0 = g_2dCorners[2].x;
            float span = g_2dCorners[count - 3].x - x0;
            x0 -= span * 0.005f;
            float inv = 0.990099f / span;
            do {
                q -= 6;
                CVec4 cols[4];
                cols[0] = Lerp(c0, c1, (q[0].x - x0) * inv);
                cols[1] = Lerp(c0, c1, (q[1].x - x0) * inv);
                cols[2] = Lerp(c0, c1, (q[2].x - x0) * inv);
                cols[3] = Lerp(c0, c1, (q[3].x - x0) * inv);
                Draw2DColouredVerts(&zero, q, 4, q + kFeStripPoints, cols);
            } while (q > g_2dCorners);
        } else {
            float h = spr->size.y;
            float y0 = spr->pos.y - h * 0.005f;
            do {
                q -= 6;
                CVec4 cols[4];
                cols[0] = Lerp(c0, c1, (q[0].y - y0) * (0.990099f / h));    // h9c: written at each use, not as a local (4 -> 0)
                cols[2] = Lerp(c0, c1, (q[2].y - y0) * (0.990099f / h));
                cols[1].v = cols[0].v;
                cols[3].v = cols[2].v;
                Draw2DColouredVerts(&zero, q, 4, q + kFeStripPoints, cols);
            } while (q > g_2dCorners);
        }
    }
    if (tail->zero) {
        CVec4 glow;
        glow.v = spr->colour.v;                  // the game copies the colour with one movaps
        glow.w = (float)tail->zero * (0.2f / 255.0f);
        glow.w *= spr->colour.w;
        // esc455: operator form, the glow step reusing scale (the game writes it back into scale's slot).
        // w45b: scale * size and scale * offset load the size / offset operand first, as the game does.
        scale = scale * spr->size;
        scale = scale * 0.06f;
        scale.x *= tail->invWidth;
        Set2DMode(1);
        for (int i = 0; i < 8; i++)
            DrawStripRef(&glow, scale * g_feGlowOffsets[i], count);
        Set2DMode(0);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
SVec2Init g_feGlowOffsetsData[8] = {                     // 0x00408FE0
    { 0.0f, -1.0f }, { 0.8f, -0.8f }, { 1.0f, 0.0f }, { 0.8f, 0.8f }, { 0.0f, 1.0f }, { -0.8f, 0.8f }, { -1.0f, 0.0f },
    { -0.8f, 0.8f },
};
// ==== end of data ====

// ---- render_005.cpp before the merge (tools/filemerge.py) ----
const float krTitleShear            = 0.2f;                             // the letters lean by a fifth of their height
const float krTitleShadowWidth      = 0.07f;                            // the shadow's size, a share of the letters' height
const float krTitleFaceLeft         = -0.005f;                          // the red face's shift at the top and at the bottom
const float krTitleFaceBottomLeft   = -0.05f;
const float krTitleFullScale        = 1.0f;                             // no reader is known
const float krTitleKerning          = -0.2f;                            // the italic text's letters stand closer
const float krTitleTopRed           = 0.85f;                            // the face's colours
const float krTitleTopGreen         = 0.14f;
const float krTitleTopBlue          = 0.12f;
const float krTitleBottomRed        = 0.5f;
const float krTitleBottomGreen      = 0.02f;
const float krTitleBottomBlue       = 0.06f;
const float krTitleLightTopRed      = 1.0f;                             // the lighter copy's
const float krTitleLightTopGreen    = 1.0f;
const float krTitleLightTopBlue     = 1.0f;
const float krTitleLightBottomRed   = 0.8f;
const float krTitleLightBottomGreen = 0.21f;
const float krTitleLightBottomBlue  = 0.25f;

// `extern` is needed for the match of DrawTextSpriteCb: with an internal constant the product dims * (k, k) starts from the other factor.
extern const float krTextEdgeSize = krTitleShadowWidth * 0.45f;         // 0x00572528 0.0315
const float krTextGlowLeft = krTitleShadowWidth * 0.32f;                // 0x0057254C 0.0224
const float krTitleGlowDown = krTitleShadowWidth * 0.16f;               // 0x00572530 0.0112
const CVec4F kTitleTop(krTitleTopRed, krTitleTopGreen, krTitleTopBlue, 1.0f); // 0x004090C0
const CVec4F kTitleBottom(krTitleBottomRed, krTitleBottomGreen, krTitleBottomBlue, 1.0f); // 0x004090D0
const CVec4F kTitleLightTop(krTitleLightTopRed, krTitleLightTopGreen, krTitleLightTopBlue, 1.0f); // 0x004090E0
const CVec4F kTitleLightBottom(krTitleLightBottomRed, krTitleLightBottomGreen, krTitleLightBottomBlue, 1.0f); // 0x004090F0
const CVec4F kTitleGlowTop(krTitleLightTopRed - krTitleTopRed, krTitleLightTopGreen - krTitleTopGreen, krTitleLightTopBlue - krTitleTopBlue, 1.0f); // 0x00409100 added on top: what the face lacks to the lighter colours
const CVec4F kTitleGlowBottom(krTitleLightBottomRed - krTitleBottomRed, krTitleLightBottomGreen - krTitleBottomGreen, krTitleLightBottomBlue - krTitleBottomBlue, 1.0f); // 0x00409110

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants333(float r) { return r * krTitleFullScale; }
void DrawTextSpriteCb(CTextSprite *spr, void *ctx);     // 0xF8B90

// FUNCTION: 0x000f8480 (esc301 MATCH: the texSize copy as a CVec2 temporary (esc75: not W, so the game's own `and esp,-8`) and `result = 0.0f` declared after the loop (declared first, its xorps is hoisted to the entry and the first Find loop's padding moves: 36); earlier, esc259 26 -> 25 with ddc's body; earlier: only the frame differs: ours is AE `sub esp,8` with ts at [ebp-8], the game has `and esp,-8; sub esp,0xc` with ts at [esp+0x10]; the loop body now = game (sum before Find, 63->26); tried: ALIGN-free driver, named CVec2 copy, local order, CVec2 in an inline helper, caller reaching it via an inline wrapper (no change); suspect: the caller 0xF8590 (and esp,-16) is treated as aligning for it in ours but not in the game; best score 26)
float MeasureFontText(const wchar_t *text)
{
    CFont *font = g_graphicsManager.m_font;
    const CFontGlyph *g = font->Find(' ');
    float kern = krTitleKerning * g->advance;
    g = font->Find(*text);
    bool first = g->uv.x >= 0.0f;
    float sum = 0.0f - g->offset.x;
    bool visible = first;
    text++;
    for (; *text; ++text) {
        sum = sum + kern + g->advance;
        g = font->Find(*text);
        visible = visible || (0.0f <= g->uv.x);
    }
    // The texture size is copied into a temporary CVec2 (not a named local): a temporary is not W
    // (R7b), so the caller does not align for it and this function realigns itself (esc301).
    float result = 0.0f;
    if (visible) {
        result = CVec2(font->texSize).x * (g->offset.x + g->uvSize.x + sum);
    }
    return result;
}

// FUNCTION: 0x000f8590
void __stdcall SetupTextSprite(CTextSprite *spr, const CVec2 *pos, const CVec2 *pivot, float h,
                               const wchar_t *text, float maxWidth)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    float w = MeasureFontText(text);
    float width;
    float uScale = 0.0f;
    TextSpriteDrawFn fn;
    if (w > 0.0f)
    {
        width = w * h;
        uScale = 1.0f / w;
        fn = DrawTextSpriteCb;
    }
    else
    {
        width = h;
        fn = (TextSpriteDrawFn)NullFunction;
    }
    float shrink = 1.0f;
    if (width > maxWidth)
    {
        shrink = maxWidth / width;
        width = maxWidth;
    }
    CVec2 size(width, h);
    spr->pos = *pos - *pivot * size;
    spr->size = size;
    spr->colour = white;
    spr->draw = fn;
    spr->text = text;
    spr->uScale = uScale;
    spr->shrink = shrink;
}

// g_2dUVs (0x4A0AB0) follows g_2dCorners (0x49FAD0) by 508 points: the game folds the distance (+0xFE0) into one lea
// (as FeTextDrawA, render_004.cpp).
static const int kTextStripPoints = 508;

// The text tail at sprite +0x20 (the draw callback's ctx).
struct STextSpriteTail
{
    const wchar_t *text;                // +0x00
    float          uScale;              // +0x04
    float          shrink;              // +0x08
};

// The glyph lookup with the character as an int (as render_004's FeFindGlyphInt: one movzx, then a 16-bit compare).
static __forceinline const CFontGlyph *FindGlyphInt(const CFont *font, int c)
{
    const CFontGlyph *g = font->buckets[c & 0x7F];
    while (g->code != (unsigned short)c && g != font->last)
        g++;
    return g;
}

// FUNCTION: 0x000f86a0 BuildTextSpriteStrip (MATCH since h10d, 271 -> 0: pts / uvs are walked and set right after the first
// lookup (-> 122), scale.x scaled in place by the product uScale * shrink (-> 32), the text pointer in its stack slot
// (-> 20), `scale = ts * size` with size a reference (-> 0). Older notes: h9p 410 -> 282. w60c 410 unchanged (insns 311 of 324), analysis only: both builds strength-reduce eight pointers (pts / uvs at +1 / +2 / +3 and -1, the +0 pair in ESI / EDI) but the game keeps `count` in [ebp-4] and uvs[-1] in the dead param slot [ebp+8] where ours has them the other way round, and the four write pointers are ESI = pts+0, EDI = uvs+0, ECX = pts+1, EDX = uvs+1 in the game (ours ECX / ESI / EDX / EDI): a pure home permutation, the 13 missing insns are the game's per-IV `add` rows between the copies; w51b no change (410; same loop as BuildFeTextStrip 0xF7710, whose store/IV variants gave nothing: see its note; the game re-reads tail and font from [ebp+8]/[ebp+0xc] and holds neither in a register across the first glyph lookup, ours keeps tail in ESI); esc453 814 -> 415: CVec2-operator form as BuildFeTextStrip
// (render_004) 814 -> 492, CONV_STACK(tail/font) (the game reads both from [ebp+8]/[ebp+0xc]; ours had font in
// EDX) -> 415 (DrawTextSpriteCb 706 -> 699 with it); left: the shear product is evaluated size.x/size.y*uScale
// (game uScale/size.y*size.x; the compiler picks the order whichever way it is written), IV registers and
// copy-out scheduling; was an MVP draft from the disassembly, mvploop10; esc525 415 -> 410: `shear = uScale;
// shear /= size.y; shear *= size.x;` gives the game's operand order (one expression is reassociated); left: tail
// and font are re-read from [ebp+8]/[ebp+0xc] in the game, ours keeps tail in ESI)
// spr=EAX, tail and font on the stack. Returns the number of strip points.
int BuildTextSpriteStrip(CTextSprite *spr, STextSpriteTail *tail, CFont *font)
{
    CONV_STACK(tail);
    CONV_STACK(font);
    const wchar_t *text = tail->text;
    CONV_EXPOSE(text);                  // the game keeps it in a stack slot ([ebp-0x54])
    int ch = *text;
    const CFontGlyph *g = FindGlyphInt(font, ch);
    CVec2 *pts = g_2dCorners;
    CVec2 *uvs = g_2dUVs;
    float shear = tail->uScale / spr->size.y * spr->size.x * krTitleShear;
    int count = 0;
    float baseline = spr->pos.y + font->baseline * spr->size.y;
    CVec2 ts = font->texSize;
    CVec2 scale;
    const CVec2 &size = spr->size;
    scale = ts * size;
    float squeeze = tail->uScale * tail->shrink;
    scale.x *= squeeze;
    CVec2 pos = spr->pos;
    pos.x = pos.x - g->offset.x * scale.x;
    float kern = font->Find(' ')->advance;
    kern *= scale.x;
    kern *= krTitleKerning;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if ((unsigned int)count > 0x1F7)    // unsigned here (ja), signed in the join test
                return count;
            CVec2 off = g->offset * scale;
            CVec2 tl = pos + off;
            CVec2 br = scale * g->uvSize + tl;
            float sTop = (baseline - tl.y) * shear;
            float sBot = (baseline - br.y) * shear;
            CVec2 c1 = CVec2(br.x + sTop, tl.y);
            CVec2 c2(tl.x + sBot, br.y);
            tl.x += sTop;
            br.x += sBot;
            CVec2 uv0 = g->uv;
            CVec2 uv1 = g->uvSize + uv0;
            CVec2 u1(uv1.x, uv0.y);
            CVec2 u2(uv0.x, uv1.y);
            if (count > 0) {
                pts[0] = pts[-1];
                uvs[0] = uvs[-1];
                pts[1] = tl;
                uvs[1] = uv0;
                pts += 2;
                uvs += 2;
                count += 2;
            }
            pts[0] = tl;
            uvs[0] = uv0;
            pts[1] = c1;
            uvs[1] = u1;
            pts[2] = c2;
            uvs[2] = u2;
            pts[3] = br;
            uvs[3] = uv1;
            pts += 4;
            uvs += 4;
            count += 4;
        }
        text++;
        ch = *text;
        if (!(unsigned short)ch)
            return count;
        pos.x = g->advance * scale.x + pos.x;
        pos.x += kern;
        g = FindGlyphInt(font, ch);
    }
}

// FUNCTION: 0x000f8b90 DrawTextSpriteCb (h9p MATCH, 296 -> 0: the drawn size is one CVec2 (its slot in the game), the
// slant is built in two steps before offs[0] (else VC reuses size.x * k for it), the opposites are `CVec2(0, 0) - offs[i]`,
// the vertical range comes before the horizontal one with size.y read once, a is set before b.
// Older notes: w60c 504 -> 378 (insns 299 -> 304 of 308): the third arm is `else if (pass == 2)` (the game compares eax with 2: VC does not drop the test for a `pass < 3` loop; the explicit test also turns a / b into the game's memory phi through [esp+0x10..0x1c] instead of XMM registers, 504 -> 462), the uv pointer is `q + 508` (kTextStripPoints, as FeTextDrawA: the game folds g_2dUVs - g_2dCorners into `lea ecx,[ebx+0xfe0]`, ours computed sub/sar/shl at run time, 462 -> 400; font now in ESI as the game), each arm sets c0 / c1 before a / b (the game loads the two gradient rows before the scalar stores, 400 -> 378); tried, no gain: a / b / c0 / c1 / cols hoisted to function level (504 = same code), CVec2 ab[2] array (460-482), tex read before the BuildTextSpriteStrip call (512), `CVec2 sh = CVec2(w, h) * k` for (kx, ky) (the game does copy it through a [esp+0x18] CVec2 temp and a slot, but the rest of the offs block then schedules 404-411), `a.Set(glowX, glowY)` in arm 2 (385), offs / black in a block scope (frame stays 0x144), declaration order of a/b and c0/c1 (no change); left: the frame (ours 0x144, the game 0x114: the game's offs[4] / black slots 0x50 / 0x70 are the two Lerp result temps' slots later, ours keep offs at 0xD8 and the temps at 0x100 / 0x30), a / b at [esp+0x28] / [esp+0x18] (the game [esp+0x18] / [esp+0x10], bounce temp shared with a), the early zero in XMM4 and the offs block rows; older: w50i tried: the strip origin `d * t + a` as an expression temporary through a const CVec2 & wrapper (computed at the call, after the ty / Lerp rows): 586, reverted; w49u 508 -> 504: a/b set per arm with CVec2::Set, d = b - a, the colour products after d (the game multiplies c0/c1 after the a/b scaling and d); the game keeps a and b in memory slots through the arms (scalar stores to [esp+0x18/0x1c/0x10/0x14], b written back after b.x *= w), ours keeps b in XMM and has 299 insns vs 308. MVP draft from the disassembly (mvploop10); the function runs to 0xF916A:
// tu_split's render_006 0xF8F30-0xF9170 is its tail; w28a 689 -> 508: black = _mm_setzero_ps, the per-vertex colours
// are the header Lerp (game: inline asm copy, pa/pb spilled), c0/c1 loaded per pass arm then multiplied in place by
// the sprite colour, strip walk `q = corners + count + 2; do { q -= 6; .. } while (q > corners)`, origin = d * t + a
// with the CVec2 operators, cols[0]/[2] = Lerp then cols[1]/[3].v copies; tried worse: {top, top, low, low} aggregate
// init 605, chained cols[1] = cols[0] = Lerp 582, a/b/c0/c1 hoisted out of the pass loop 621, d = b - a 514; left: the
// game keeps a/b in memory slots (scalar stores in arms 0/1), d through a CVec2 temp, the Lerp result as a separate
// temp dword-copied into cols[0]/[2], a larger frame in ours)
// Four black copies at small offsets (scaled by krTextEdgeSize), then three gradient passes per glyph,
// last glyph first: a vertical gradient (kTitleTop ..), shifted along x by a - (b - a) * t; the third
// pass is additive (Set2DMode(2)).
void DrawTextSpriteCb(CTextSprite *spr, void *ctx)
{
    STextSpriteTail *tail = (STextSpriteTail *)ctx;
    CVec2 dims(spr->size.x * tail->uScale, spr->size.y);
    CFont *font = g_graphicsManager.m_fontTitle;
    CVec4 black;
    black.v = _mm_setzero_ps();
    CVec2 offs[4];
    int count = BuildTextSpriteStrip(spr, tail, font);
    float k = krTextEdgeSize;
    float slant = k * krTitleKerning;
    slant *= dims.x;
    C2DTexture *tex = (C2DTexture *)font->texture;
    offs[0] = dims * CVec2(k, k);
    offs[1].y = offs[0].y;
    offs[1].x = slant - offs[0].x;
    offs[0].x += slant;
    offs[2] = CVec2(0.0f, 0.0f) - offs[0];      // the points mirrored through the origin
    offs[3] = CVec2(0.0f, 0.0f) - offs[1];
    float edge = dims.x * -0.005f;
    offs[1].x = edge + offs[1].x;
    offs[2].x = edge + offs[1].x;
    Set2DTexture(tex);
    black.w = spr->colour.w;
    for (int i = 0; i < 4; i++)
        Draw2DTexturedStrip(&black, &offs[i], g_2dCorners, count, g_2dUVs);

    float height = spr->size.y;
    float y0 = spr->pos.y - height * 0.005f;
    float invH = 0.990099f / height;
    float span = g_2dCorners[count - 4].x - g_2dCorners[0].x;
    float x0 = g_2dCorners[0].x - span * 0.005f;
    float invW = 0.990099f / span;
    for (int pass = 0; pass < 3; pass++) {
        CVec2 b, a;
        CVec4 c0, c1;
        if (pass == 0) {
            c0.v = kTitleTop.v;
            c1.v = kTitleBottom.v;
            a.Set(krTitleFaceLeft, 0.0f);
            b.Set(krTitleFaceBottomLeft, 0.0f);
        } else if (pass == 1) {
            c0.v = kTitleLightTop.v;
            c1.v = kTitleLightBottom.v;
            a.Set(0.0f, 0.0f);
            b.Set(0.0f, 0.0f);
        } else if (pass == 2) {
            c0.v = kTitleGlowTop.v;
            c1.v = kTitleGlowBottom.v;
            Set2DMode(2);
            a.Set(krTextGlowLeft, krTitleGlowDown);
            b = a;
        }
        a.x *= dims.x; a.y *= dims.y;
        b.x *= dims.x; b.y *= dims.y;
        CVec2 *q = g_2dCorners + count + 2;
        c0.v = _mm_mul_ps(c0.v, spr->colour.v);
        c1.v = _mm_mul_ps(c1.v, spr->colour.v);
        CVec2 d;
        d = b - a;
        do {
            q -= 6;
            float t = (q[0].x - x0) * invW;
            CVec2 origin = a + d * t;
            CVec4 cols[4];
            cols[0] = Lerp(c0, c1, (q[0].y - y0) * invH);
            cols[2] = Lerp(c0, c1, (q[2].y - y0) * invH);
            cols[1].v = cols[0].v;
            cols[3].v = cols[2].v;
            Draw2DColouredVerts(&origin, q, 4, q + kTextStripPoints, cols);
        } while (q > g_2dCorners);
    }
    Set2DMode(0);
}
