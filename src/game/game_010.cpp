// HUD popup text sprites (config/tu_split.csv, 0x5AA60-0x5E8C0; provisional TU). Only
// CHudSprite::SetPromptText is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hudwidget.h"
#include "core/vec2.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "core/vec4.h"
#include "core/rdataconst.h"

// The text part of a sprite (CHudSprite +0x20, filled by SetPromptText; CHudSprite names those
// bytes u/v/textScale). Placeholder names.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          m_0c;                // +0x0C
    unsigned char  m_10;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  m_12;                // +0x12
    unsigned char  m_13;                // +0x13
    float          tableValue;          // +0x14 g_hudPromptTable[index]
};

struct CUiFadeEntry { float a, b; };
extern float g_hudPromptTable[];        // 0x0054FE20 (placeholder)
extern CUiFadeEntry g_uiFadeTable[];    // 0x0049FAC8 (placeholder; g_uiClock+0x30)

// 0x5DFD0 (scale=EAX, view on the stack): measures the text; returns an index into g_uiFadeTable
// (0 for none). The three draw callbacks: placeholders.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);
void PromptDrawA(CHudSprite *spr, void *ctx);       // 0x5AC20
void PromptDrawB(CHudSprite *spr, void *ctx);       // 0x5B670
void StrikeSpriteDraw(CHudSprite *spr, void *ctx);  // 0x5C380 (include/hud/strikeout.h)

// FUNCTION: 0x0005aa60 ?SetPromptText@CHudSprite@@
// (head stores written in the view's field-declaration order)
// Sets up a text sprite from a string: positions it by its pivot, shrinks it to fit maxWidth and
// picks the draw callback by `type` (this=EDI, font=EAX, text=ECX, the rest on the stack).
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(c);                      // the game keeps it on the stack (byte store first)
    CPromptTextView *view = (CPromptTextView *)((char *)this + 0x20);
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->m_10 = (unsigned char)a;
    view->type = (char)c;
    view->m_12 = 0;
    view->m_13 = (unsigned char)d;
    view->tableValue = g_hudPromptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_uiFadeTable[n].a - (0.5f - g_uiFadeTable[n].b) * 0.4f;
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    HudDrawFn fn;
    switch (c) {
    case 0:
    case 1: fn = PromptDrawA; break;
    case 2: fn = PromptDrawB; break;
    case 3: fn = StrikeSpriteDraw; break;
    }
    CVec2 offset = *pivot * size;
    this->pos = *pos - offset;
    this->size = size;
    this->colour = *colour;
    draw = fn;
}

// 0x1C7710 (corners=EAX, colour=ECX, the rest on the stack): queue a textured polygon (hud/hudwidget.h's
// HudDrawPoly; cg1/twod.h declares the same function). Declared in the game's order (esc99/esc100, R9:
// the callers set up the corners' EAX before a stack colour's ECX).
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                const CVec2 *uvs);
#include "core/vec4init.h"
extern SVec4Init g_colourWhiteData;  // 0x003FFB40 (1, 1, 1, 1)
#define g_colourWhite ((CVec4 &)g_colourWhiteData)

// The text part's font (CFont of hud/hudwidget.h only names baseline): glyphs are bucketed by the low
// 7 bits of the character code (see render/eatrax.h's CFont, which this TU cannot include).
struct CPromptGlyph
{
    CVec2          uv;                  // 0x00 (uv.x < 0: nothing to draw)
    CVec2          uvSize;              // 0x08
    CVec2          offset;              // 0x10
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
struct CPromptFont
{
    int            m_00;                // 0x00
    C2DTexture    *texture;             // 0x04
    CVec2          texSize;             // 0x08
    float          baseline;            // 0x10
    char           pad14[0x1C - 0x14];
    CPromptGlyph  *last;                // 0x1C
    CPromptGlyph  *buckets[128];        // 0x20

    const CPromptGlyph *Find(unsigned short c) const
    {
        const CPromptGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};

#include "core/random.h"
#include "core/maths.h"
extern SVec4Init g_strikeColoursData[];  // 0x003FFA60 (placeholder; colour pair of prompt type 5)
#define g_strikeColours ((CVec4 *)g_strikeColoursData)
extern float g_strikeSlide[2];          // 0x0054FE0C (placeholder)
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// One four-point strip drawn at an origin held by value (the origin is the helper's own stack local).
static __forceinline void StripAt(const CVec4 *colour, const CVec2 &origin, const CVec2 *quad, const CVec2 *uvs)
{
    CVec2 o = origin;
    Draw2DTexturedStrip(colour, &o, quad, 4, uvs);
}

// The two colours of a prompt's gradient. A struct, not `CVec4 cols[2]`: in the whole-program link a local array
// of vectors is constructed through the vector constructor iterator (0x11000), which the game does not call here.
struct SPromptColours
{
    CVec4 mid, lo;
};

// FUNCTION: 0x0005c380 StrikeSpriteDraw (m10h 122 -> MATCH: the two colours are two vectors, not one struct. Slots of locals with equal
// use counts per byte are ordered by an unstable sort, so one more or one fewer local in memory permutes all of them. History:
// m7c 122 unchanged, 43 forms: ours has two alignment holes of 8 bytes, the game puts
// {o0, s1} and {o1..o4} together; a third vector for the sheared point gives the game's frame (149, slots only). m5c 124 -> 122: the quad pointer set before the random seeds, b before a. Only
// stack slots are then left: with s2.x for s1.x in `sx` no other row differs and the frame is the game's 0x154, but the
// score is 143 (the slots of the temporaries; 26 forms, names do not matter). i2d 137 -> 124: the edge factors in a vector, as in PromptDrawA; the instructions agree now, left: 82 stack-slot rows (frame 0x164, game 0x154); 15 forms of the shadow colours, blocks and random generator: no change. h18d 180 -> 137: the edge offset as one vector that is scaled, copied and then sheared in place (~90 forms). h15d 180, whole-program link 240 -> 185: the two colours in a struct. h13d 188 -> 180: the edge size from a helper that takes the size by reference,
// the black before the offsets, uvs written at each call (~560 forms climbed). h7d 232 -> 193, harness only: SetPalette's stand-in is opaque (it was a leaf,
// so XMM values stayed live across the flush path), as in the whole-program link. No gain from ~1,500 forms of the offsets, shadow
// colours, loop and strip helper. Left: ours' frame is 4 slots smaller, ex keeps two loads folded into mulss. h2k 338 -> 232 (351 -> 338 came with Draw2DTexturedStrip's unpinned convention): ex/ey are scalars (no `w` vector: its copy-out was four extra movs), shear one statement per product, s2 built before s1, `ff = fade * fade` with the slide sum in two statements and shadowB.w stored before pos.y (VC factored the one-expression form), and `count` itself counts down (the game has one slot, [esp+0x3c]; ours copied it to `remaining`); left: cols and everything above them 0x10 lower than the game's, s2.x low at [esp+0x30] in the game, 1.0/0.0/halfBlack in XMM3/XMM4/XMM5 (ours XMM4/XMM5/XMM3) with halfBlack reloaded at the loop head, one 0.036 constant register for both products; no gain: declaration orders of col/shadowA/shadowB, uvs first, s1/s2 field by field or built from each other, black before shear (265), inv after the set-up (263); w60f 381 -> 351: (1) the five strip origins are by-reference arguments of the forceinline StripAt, which copies each into its own local before taking its address (the game ranks them as an inlined helper's locals: o1..o4 end up contiguous at 0xE8..0x100, o0 at 0xC8, next to the game's 0xF0..0x108 / 0xD0; a function-scope `CVec2 o[5]` ranked them low, 0x58..0x78); (2) `CVec2 w = CVec2(view->scale, spr->size.y) * 0.036f; ey = w.y; ex = spr->size.x * w.x` instead of two scalar products: the game loads 0.036 once into XMM3 for both products and the frame grows by 0x10 to 0x154 as the game's (the scalar form is 0x144: 363, 109 stack-slot rows; this form 60 stack-slot rows but 363 insns vs the game's 352: the CVec2 copy-out adds four movs); a leftover dead `CVec2 o[5]` after (1) scored 347 (dead: removed); left: the game's col/shadowA at 0xC0 / 0xD0 and shadowB at 0xE0 are 0x10 above ours, the fade>0 block and the copy-outs of w; w49i 384 -> 381 (the five strip origins in one function-scope CVec2 o[5], same as five scalars-in-one-statement locals); slotrefs: the game keeps o1..o4 contiguous at the TOP of the frame (0x100..0x11C, after the CVec4 cols/Lerp temps) and o0 at 0xE0, ours puts them low (0x28..0x3C) below cols (0x60 vs the game's 0x40) = 0x20 more bytes in front of cols, the Lerp hidden temps (0x7C vs 0x5C) and inv (0xDC vs 0xA0) follow; no declaration/scope form moved them; esc451: 615 -> 430, frame now 0x154 as the game: the LerpCall
// tints passed as unnamed expressions (a named `tint` local made ours convert with fild/fmul/fstp; the game
// pushes a slot and writes cvtsi2ss/mulss into it), e2 = CVec2(ex, ey) * 2.7777779f and the five shadow origins
// as CVec2 operators (o0 = e2 + pos, pos +- s1/s2 with s1 = (sa, ey), s2 = (sb, ey): every one goes through the
// game's int copy-out), shadowA/B assigned with .v (movaps, not the memberwise CVec4 copy); left: slot layout
// (cols at [esp+0x40] in the game) and the fade>0 block's register use. Older note: first build only, frame 0x114 vs 0x154: the out-of-line Lerp (0x340E0) is called with a/b/t on the stack in the game but the header inline's COMDAT copy gets b in ECX here; the game also builds the shadow colours/origins through CVec4/CVec2 temporaries (stack copies) that ours folds; tried: one build only, no stand-in Lerp possible (LNK2005 against the COMDAT copy))
// Draw callback of the faded text sprite (prompt type 3): the glyph quads from MeasurePromptText are
// drawn six times (a drop-shadow ring in black, then the text in its fading colour pair), each
// quad skipped or faded by a random dissolve value.
void StrikeSpriteDraw(CHudSprite *spr, void *ctx)
{
    CPromptTextView *view = (CPromptTextView *)ctx;
    float inv = 0.5f / spr->size.x;
    int count = MeasurePromptText(&spr->size, view);
    if (count == 0)
        return;
    if (view->m_0c >= 1.0f) {
        PromptDrawA(spr, ctx);
        return;
    }
    CVec4 mid, lo;                          // two vectors, not SPromptColours: the number of locals orders the slots
    switch (view->m_10) {
    case 5:
        mid.v = g_strikeColours[0].v;
        lo.v = g_strikeColours[1].v;
        break;
    case 4:
        mid.v = g_hudManager.colourMid.v;
        lo.v = g_hudManager.colourLo.v;
        break;
    case 0:
        mid.v = g_colourWhite.v;
        lo.v = mid.v;
        break;
    }
    mid = LerpCall(mid, g_colourWhite, (float)view->m_12 * 0.003921569f) * spr->colour;
    lo = LerpCall(lo, g_colourWhite, (float)view->m_12 * 0.003921569f) * spr->colour;

    const CVec2 &size = spr->size;
    CVec2 edge(view->scale * 0.036f, 0.036f);   // i2d: a vector, 137 -> 124
    CVec2 s2(size.x * edge.x, size.y * edge.y);
    CVec2 e2 = s2 * 2.77777791f;            // 0x4031C71D at 0x3B1FD0 (esc208: 2.7777777f is 0x4031C71C)
    float shear = spr->size.x / spr->size.y;
    shear *= s2.y;
    shear *= view->scale;
    shear *= -0.4f;
    CVec2 s1(shear - s2.x, s2.y);
    s2.x += shear;
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * 0.5f;

    CRandom rng;
    C2DTexture *tex = ((CPromptFont *)view->font)->texture;
    if (tex != g_2dTexture) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (tex->palette)
            D3DDevice_SetPalette(0, tex->palette);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }

    CVec2 *quad = g_2dCorners;
    rng.b = 0x75bcd15;
    rng.a = -0x75bcd16;
    do {
        float r = (float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f - (view->m_0c + view->m_0c);
        float fade = ClampF(r, 0.0f, 1.0f);
        if (fade < 1.0f) {
            float t = ClampF((quad[3].x + quad[0].x) * inv, 0.0f, 1.0f);
            CVec4 col = Lerp(mid, lo, t);
            CVec4 shadowA;
            shadowA.v = halfBlack.v;
            CVec4 shadowB;
            shadowB.v = black.v;
            CVec2 pos = spr->pos;
            if (fade > 0.0f) {
                float ff = fade * fade;
                float f = 1.0f - ff;
                col.w *= f;
                shadowA.w *= f;
                shadowB.w = shadowA.w * f;
                float slide = ff * g_strikeSlide[0];
                slide += fade * g_strikeSlide[1];
                pos.y += slide * spr->size.y;
            }
            StripAt(&shadowA, pos + e2, quad, quad + 508);
            StripAt(&shadowB, pos + s1, quad, quad + 508);
            StripAt(&shadowB, pos + s2, quad, quad + 508);
            StripAt(&shadowB, pos - s1, quad, quad + 508);
            StripAt(&shadowB, pos - s2, quad, quad + 508);
            Draw2DTexturedStrip(&col, &pos, quad, 4, quad + 508);
        }
        count -= 6;
        quad += 6;
    } while (count > 0);
}

// HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp, but with the operands named directly in
// the asm, which is how this function's copy comes out (no spill of the two addresses).
static __forceinline CVec4 LerpDirect(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// 0x1C7960 (points=EAX; origin, count, uvs, colours on the stack): strip with a uv and a colour per point.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs,
                         const CVec4 *colours);
extern SVec4Init g_promptPaletteData[];  // 0x003FFA80 (placeholder; three styles of four colour stops)
#define g_promptPalette ((CVec4 (*)[4])g_promptPaletteData)

// HAND-ASM: the asm Lerp with only `a` through a pointer local and `b` named directly in the asm
// (C_vt_003AB500's LerpSpillA, esc380): DrawGradientQuads' palette fade spills `a`
// (`mov [esp+0x1c],eax; mov esi,[esp+0x1c]`) and loads the constant white as `mov edi,imm`.
static __forceinline CVec4 LerpSpillA(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// HAND-ASM: core/vec4.h's Lerp (both addresses through pointer locals) with `pb` set before `pa`, as
// DrawGradientQuads does (h13d: `lea edx,b` comes first in the game).
static __forceinline CVec4 LerpAB(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// The point a fraction f of the way from a to b: the body of the HUD's Lerp(const CVec2 &, const CVec2 &, float)
// (0x485F0, render_026.cpp), which the game expands inline in DrawGradientQuads. Every cut point goes through it
// by reference (w14b: all twelve sites through the helper 863 -> 823; one component group only, 902-904; the
// same expression written inline, or as a pair helper taking the quad pointer, 863/869).
static __forceinline CVec2 CutPoint(const CVec2 &a, const CVec2 &b, float f)
{
    return a + (b - a) * f;
}

// m53x: START HERE. Every statement is right: with only TWO operand orders forced inside the compiler the score is 0 (`tools/opsort.py game/game_010
// DrawGradientQuads --va 0x5ca10 --force 2b:27a:11,5f:278:3e3`). Both are a load through a loop pointer against a named component, and hang on numbers:
// (A) axis.y * c[0].y: the pointer's temporary must be 0 mod 4 (now 0x785, 1 mod 4); (B) band 2, pts[2].x: the pointer of c[0].x must be 2 mod 4 (now
// 0xA0B, 3) and the component's number 0x401 or more (now 0x3E3), tex[5].x's at most 0x400 (now 0x3B2). `start = axis.y * c[0].y; start += ..` puts
// both pointers right, but three others (0x954 of c[2].y, 0x948 and 0x936 of uv) are then one too low mod 4 (116): wanted is a form that lowers only the
// first two. Same classes as now: order of c / uv, n outside, loop forms, CVec2 operators through the constructor. s2x's 576 dead locals (29) only
// lifted the components over the loads' keys: not missing symbols.
// m57x (60 builds, 60 unchanged): the distances mod 4 between the pointers c[0].y > uv[1].x > c[2].y > c[0].x must be (2, 2, 2). Now (1, 2, 3); (3, 2, 3)
// with one dot product in place; (0, 0, 0) with a DotProduct(const CVec2 &, const CVec2 &) helper (169). ltcg-matching.md "m57x" point 4 and the m57x report.
// m64x (10 builds, 60 unchanged): the plain dot products (`MaxF(c[0].x * axis.x + c[0].y * axis.y, 0.0f)`, 61) have the same classes, but forced only 6, not 0; the
// tail's copies through a by-reference, pointer or index helper change nothing. With all pointers one lower (`float dt = t1 - t0` in the first cut) exactly this
// is missing: one number more between the pointers of uv[0].y and uv[1].x, one fewer between c[2].y and c[0].x.
// n7x (no harness build, about 1,600 forms compiled without /GL; 60 unchanged): the only classes mod 4 that give every order of the game are c[0].y 0, uv[1].y 1,
// c[1].y 2, uv[0].y 2, uv[1].x 2, uv[0].x 0, c[2].y 0, c[1].x 0, c[2].x 2, c[0].x 2, with the components 1Eh to 4Eh higher (one band's cut statements written out do
// that). Three distances vary: c[0].y to uv[1].y, uv[0].x to c[2].y, c[2].y to c[1].x. With the tail's second copy through a reference (`const CVec2 &q = c[1];
// pts[1] = q;`) only the last is wrong (5 numbers, 4 or 8 wanted). ltcg-matching.md "n7x" point 5.
// PS2 map: CB3StylisedText2dObject::_DispatchMetallic.
// FUNCTION: 0x0005ca10 DrawGradientQuads (NONMATCHING 60; m29r 61 -> 60, masked rows 18 -> 15: the second dot product is the game's. Left: the first
// one (the game copies axis.y, then multiplies by c[0].y in memory; `axis.y` direct or `(start * one)` gives that, but then the second turns, 85 / 109)
// and the third band's pts[2]. m18r 73 -> 61: `inv` holds the cross term, the determinant and the reciprocal, first set before axis.y = d.x (0x5DD40's match): the 15 rows in front of the loop agree. Left: the loop's first dot product (game copies axis.y and multiplies by c[0].y in memory, y term as the sum's target, both sums), one CutPoint in the third band; m10h unchanged, 33 forms: `* one` inside axis * inv 73, the loop's dot product 136-189, the third band's cut 153-239, the axis from scalars or helpers 73-271; m8h unchanged, 29 forms: axis, inv or the dot products through `* one` / `+ zero` 73-523; m6c unchanged, 12 forms of the axis scaling and the dot product 73-259; m5c 136 -> 133 -> 73: the third band's cut factor before the two
// stops are copied; 0.51f is the const object at 0x389DD0 (m3b), all seven reads or it costs. Left, 14 rows besides slots:
// `axis.y *= inv` in place in XMM3 (equal arms on it 138), the y term as the sum's left operand in the loop (its operand
// orders 73, equal arms 609-643), one load and one copy in the third band. History: 136; i9p unchanged, ~1,000 forms: 134 at best, but 0x5C380 then
// goes 124 -> 127 (not kept); first difference: `axis.y *= inv` in the other operand order. i2d 139 -> 136: axis stored member by member (its scaling in 6 forms, the dot product in 10: no gain). h18d 204 -> 139: parameter order as in DrawFadeQuads, the third band's test against 0.48 (was 0.51), the axis scaled in place (~300 forms). Left: operand roles of the loop's dot product, a few temporaries' slots. h13d 230 -> 204: LerpAB sets b's pointer first, axis.y before axis.x (~370 forms climbed). h10d 823 -> 230: the walk is a counted loop (the compiler makes the
// (count + 2) / 6 trip count itself: -> 416, 261 without a hand-written count), uvs declared right before count (count then stays on the stack
// and uvs in EDX: the whole loop set-up agrees), the axis from references. Left: the first 15 instructions (the game loads dir->x first). w48i 823 unchanged: a count-up loop with the /6 in the loop condition (`do {..} while (++q < (unsigned)(count + 2) / 6)`) scored 947 (reverted); the preheader order is not settled by where q is written; the game's two pointer set-ups before the `mul` and count in ESI (`add esi,2; mul esi`) are one allocation decision, ours loads count into EAX; the by-value LerpAB temps are real in the game (seven result temps), so the w48i by-reference rule of 0x18A170 does not apply here; w47b 823, no change: conv lines read first (SAME, no stand-in issue: PromptDrawA/CallGradient are the only callers, Draw2DColouredVerts and LerpCall are the real bodies); the register difference is the whole preheader: the game loads count into ESI (`mov esi,[ebp+0x14]; cmp esi,4`), forms corners-uvs (`mov eax,[ebp+0x10]; lea ecx,[eax+4]; sub eax,edx; mov [esp+0x1c],eax`) and `lea ebx,[edx+0xc]` BEFORE `add esi,2; mov eax,0xAAAAAAAB; mul esi`, so uvs (EDX) is dead before the mul clobbers EDX and keeps its register; ours loads count into EAX and does `lea edx,[eax+2]; mul edx` first, so uvs is demoted to the stack and corners takes ECX (this is the (R2) demotion of the notes below, now located exactly: it is the order of the count test / q computation against the two pointer set-ups, which the c/uv/q declaration order does not move); w14b 863 -> 823: the cut points through the by-reference CutPoint helper (see it); the frame is still 0x464 against the game's 0x454 and uvs is on the stack (ours dir=EAX span=EDX corners=ECX): the preheader's /6 (`mul`) clobbers EDX before uvs is used, so R2 demotes uvs and promotes corners, while the game does `add esi,2; mul esi` after `lea ebx,[edx+0xc]` with count in ESI (c/uv/q declaration order and q placement change nothing: all 823); w13a's `int k = 1` variable index at c[k]/uv[k] sites reaches 735 only in one particular mix (uniform at every lane-1 site 850, five sites 859: a numbering accident, not the re-read the diagnosis assumed); esc497 898 -> 885: convention now SAME (dir=EAX span=ECX uvs=EDX): PromptDrawA calls it through the esc44 forceinline wrapper PromptGradientQuads and the driver's CallGradient holds no CVec4; register params still differ (ours dir=EAX span=EDX corners=ECX, uvs on the stack; declaration/placement of c/uv/q, an index loop and c derived from uv changed nothing or cost); stack layout: game order low->high = hot set, 4-byte temps, the seven LerpAB result temps (0x2F0..0x35C), then cols/tex/pts contiguous at the top; our arrays always sit right above the hot set (0x80) whatever their scope, order or owner (inline helper); a struct { cols; tex; pts } lands after the 4-byte temps but still below the Lerp temps (901; reversed field order 838 by chance, not the game's layout); scratch build/agent_esc497/var1..6,13; esc477 2155 -> 898: rewritten from the disassembly: stops copied by `switch (style)` into four CVec4 locals, faded with the LerpSpillA asm form, the six t0/t1 cases as nested ifs with CVec2-operator split points, `cols[k] = LerpAB(..); cols[k+1] = cols[k];` (the game's dword copy + movaps copy), n = 4/6/8 and the shared end-pair tail; same control flow and frame 0x454 now; left: stack-slot layout (game puts cols/tex/pts at the top of the frame, 0x360/0x3E0/0x420, and the hot scalars low; ours puts the arrays at 0x80..0x180: neither block nor function scope moves them), ECX/EDX roles in the loop (game ECX = corner pointer, EDX = copy-out temp, corners-uvs spilled at [esp+0x1c]; ours keeps it in EDX), and the convention: game dir=EAX span=ECX uvs=EDX, ours dir on the stack = R11 from TWO callers' forced-alignment objects (PromptDrawA's CVec2 locals passed by address, the esc19 open question, and the driver's CVec4 in CallGradient): with both removed (build/agent_esc477 experiment) conv is SAME and the score 885; tried: arrays at function scope (935), a `float tt = t` copy in LerpSpillA (same))
// Draw a run of quads (corner pairs, six corners apiece) whose colour follows a four-stop gradient
// along an axis (dir=EAX, span=ECX, uvs=EDX, the rest on the stack); a quad that crosses the stops at
// 0.48 or 0.51 is cut into up to four strips, each pair of points with its own colour.
void DrawGradientQuads(const CVec4 *base, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs, int count,
                       const CVec2 *dir, const CVec2 *span, int style, float fade)
{
    const CVec2 &s = *span;
    const CVec2 &d = *dir;
    CVec2 axis;
    axis.x = 0.0f - d.y;
    float inv = s.x * d.y;      // m18r: as in DrawFadeQuads: cross term, determinant, reciprocal in one variable
    axis.y = d.x;
    inv = s.y * d.x - inv;
    inv = 1.0f / inv;
    axis.x *= inv;
    axis.y *= inv;
    // The four colour stops (A at 0, B at 0.48, C at 0.51, D at 1). Any other style leaves them unset.
    CVec4 s0, s1, s2, s3;
    switch (style) {
    case 1:
        s0 = g_promptPalette[0][0]; s1 = g_promptPalette[0][1];
        s2 = g_promptPalette[0][2]; s3 = g_promptPalette[0][3];
        break;
    case 2:
        s0 = g_promptPalette[1][0]; s1 = g_promptPalette[1][1];
        s2 = g_promptPalette[1][2]; s3 = g_promptPalette[1][3];
        break;
    case 3:
        s0 = g_promptPalette[2][0]; s1 = g_promptPalette[2][1];
        s2 = g_promptPalette[2][2]; s3 = g_promptPalette[2][3];
        break;
    }
    s0 = LerpSpillA(s0, g_colourWhite, fade) * *base;
    s1 = LerpSpillA(s1, g_colourWhite, fade) * *base;
    s2 = LerpSpillA(s2, g_colourWhite, fade) * *base;
    s3 = LerpSpillA(s3, g_colourWhite, fade) * *base;
    if (count >= 4) {
        // Draw2DColouredVerts takes one colour per point, so both points of a pair get the pair's
        // colour (mvploop44: with one colour per pair the lower half of "GO" came out green).
        CVec4 cols[8];
        CVec2 tex[8];
        CVec2 pts[8];
        const CVec2 *c = corners;
        const CVec2 *uv = uvs;
        for (; count >= 4; count -= 6) {
            float along = axis.y;           // m29r: each dot product summed in its own y factor (the second one in place)
            float start = along;
            start *= c[0].y;
            start += c[0].x * axis.x;
            float t0 = MaxF(start, 0.0f);
            along *= c[2].y;
            along += c[2].x * axis.x;
            float t1 = MinF(along, 1.0f);
            int n;
            // m57x: each colour's place between two stops, (t - lo) / (hi - lo). The game multiplies by 2.0833335, 33.333332 and 2.0408163: exactly the
            // reciprocals of the f32 widths 0.48f, 0.51f - 0.48f and 1.0f - 0.51f (the compiler folds the divisions, same code).
            if (t0 < 0.48f) {
                cols[0] = LerpAB(s0, s1, t0 / 0.48f);
                cols[1] = cols[0];
                if (t1 < 0.48f) {
                    cols[2] = LerpAB(s0, s1, t1 / 0.48f);
                    cols[3] = cols[2];
                    n = 4;
                } else {
                    cols[2] = s1;
                    cols[3] = s1;
                    float f = (0.48f - t0) / (t1 - t0);
                    pts[2] = CutPoint(c[0], c[2], f);
                    pts[3] = CutPoint(c[1], c[3], f);
                    tex[2] = CutPoint(uv[0], uv[2], f);
                    tex[3] = CutPoint(uv[1], uv[3], f);
                    // GAME BUG (h18d, 0x5D1BB..0x5D1DB): the second stop is compared with 0.48 again, not 0.51,
                    // so this arm is never taken and a quad ending between the stops gets all four strips.
                    if (t1 < 0.48f) {
                        cols[4] = LerpAB(s1, s2, (t1 - 0.48f) / (0.51f - 0.48f));
                        cols[5] = cols[4];
                        n = 6;
                    } else {
                        cols[4] = s2;
                        cols[5] = s2;
                        float g = (g_k389DD0 - t0) / (t1 - t0);
                        pts[4] = CutPoint(c[0], c[2], g);
                        pts[5] = CutPoint(c[1], c[3], g);
                        tex[4] = CutPoint(uv[0], uv[2], g);
                        tex[5] = CutPoint(uv[1], uv[3], g);
                        cols[6] = LerpAB(s2, s3, (t1 - g_k389DD0) / (1.0f - 0.51f));
                        cols[7] = cols[6];
                        n = 8;
                    }
                }
            } else if (t0 < g_k389DD0) {        // 0.51f; the const object, not the literal (m3b: 133 -> 73 at all seven)
                cols[0] = LerpAB(s1, s2, (t0 - 0.48f) / (0.51f - 0.48f));
                cols[1] = cols[0];
                if (t1 < g_k389DD0) {
                    cols[2] = LerpAB(s1, s2, (t1 - 0.48f) / (0.51f - 0.48f));
                    cols[3] = cols[2];
                    n = 4;
                } else {
                    float f = (g_k389DD0 - t0) / (t1 - t0);
                    cols[2] = s2;
                    cols[3] = s2;
                    pts[2] = CutPoint(c[0], c[2], f);
                    pts[3] = CutPoint(c[1], c[3], f);
                    tex[2] = CutPoint(uv[0], uv[2], f);
                    tex[3] = CutPoint(uv[1], uv[3], f);
                    // GAME BUG (kept for matching): the end pair's colour (cols[4], cols[5]) is never
                    // set on this path (0x5D7B2..0x5DB2B: n = 6 with no store to [esp+0x3a0]/[0x3b0]),
                    // so it draws with whatever an earlier quad left there.
                    n = 6;
                }
            } else {
                cols[0] = LerpAB(s2, s3, (t0 - g_k389DD0) / (1.0f - 0.51f));
                cols[1] = cols[0];
                cols[2] = LerpAB(s2, s3, (t1 - g_k389DD0) / (1.0f - 0.51f));
                cols[3] = cols[2];
                n = 4;
            }
            pts[0] = c[0];
            pts[1] = c[1];
            tex[0] = uv[0];
            tex[1] = uv[1];
            pts[n - 2] = c[2];
            pts[n - 1] = c[3];
            tex[n - 2] = uv[2];
            tex[n - 1] = uv[3];
            Draw2DColouredVerts(origin, pts, n, tex, cols);
            c += 6;
            uv += 6;
        }
    }
}

// FUNCTION: 0x0005dd40 ?DrawFadeQuads@@YAXPBUCVec4@@00PBUCVec2@@11H11M@Z (m18r 31 -> MATCH, 52 forms, plain C++: `inv` holds the cross term, then the determinant, then the reciprocal, first set BEFORE axis.y = d.x, and the determinant reads d.x, not axis.y. History: m15r 31 unchanged, 14 forms: the determinant, inv or axis.y in accumulators, fade read through volatile 37-131. m10h 31 unchanged, 33 forms: `* one` in the determinant, the scaling or the dot product 31-60, equal arms on inv, dot or the products 32-102; left: the game scales axis.y in place, ours a copy of inv. m9h 31 unchanged, 10 forms: axis.y scaled first 42; equal arms on the y product put dx / det in the game's registers but leave their compare and jump behind (108). m8h 31 unchanged, 37 forms: axis or inv through `* one` / `+ zero`, equal arms 31-134. k3c 40 -> 31: the axis is the turned direction (-d.y, d.x), scaled in place by 1 / det. Left: the game's second scale is `mulss d.x, inv` in place, ours goes through inv. h18d 40 unchanged, ~220 forms incl. DrawGradientQuads' axis scaled in place. h15d 40 unchanged, 137 hand forms of det / inv / axis + 239 climbed: dx stays in XMM1 (game XMM2) and the game stores axis.y first. h13d 52 -> 40: the two products and
// axis.y as locals, both colours declared before they are assigned (~300 forms climbed). h10d 99 -> 52: counted loop as in
// 0x5CA10 (-> 66) and span / dir declared between count and fade (count stays on the stack). Left: XMM order of the axis. h5h: 99 holds for all 89 positions of span / dir in
// this function's own parameter list and every callee's orders. Older: h2k 120 -> 99: `axis.x * mid.x + axis.y * mid.y` (107 -> 102 with this order) and `colour` declared, then assigned (-3): the loop now equals the game's apart from axis.x's register and the quad-colour slots agree; left, all before the loop: dx in XMM2 (ours XMM1), span->x loaded before dir->y, count loaded before base (count EDX, base EBX; ours the reverse), fade loaded after axis.y; no gain: about 130 forms of det/inv/axis (a Cross2 helper, named det, axis.y first 124-131, inlined InvAxis), tint/count/base copies or pins, for loops; w49ag 199 -> 120: the uvs walker is a LOCAL copy (`const CVec2 *uv = uvs; ... uv += 6`), not the parameter modified in place: the game keeps it in a stack slot [esp+0x1c] (`mov eax,[ebp+0x1c]; mov [esp+0x1c],eax` before the loop), ours incremented the parameter home [ebp+0x1c]; that moves the frame from 0x94 to the game's 0xA4 and the loop's slots/stores back. Left: the game loads `count` (EDX) before `base` (EBX) and ours the reverse; `span->x * dir->y` operand order (ours loads dir->y first); the game's axis.y = dx * inv is computed and stored before axis.x from xmm2 while ours schedules both from xmm3/xmm0 (separate `axis.y = ..; axis.x = ..` statements: 124, insns 149 = game); fade is loaded late (xmm2 at +55) in the game; the quad-colour slots [esp+0x20]/[esp+0x30] are swapped. esc420 196 -> 194: dir->x in a local `dx` (the game loads it first and keeps it in XMM2 for axis.y; ours re-read [eax]); still left: the game loads span->x before dir->y (`span->x * dir->y` vs `dir->y * span->x`: same), stores axis.y before axis.x, frame 0xA4 vs 0x94.right shape, register params (dir=EAX, span=ECX) and frame size 0x94 vs 0xA4: the game keeps the loop Lerp result in its own slot [esp+0xA0] and the prologue/loop colours in different slots, and schedules the det loads differently; tried: LerpDirect hand-asm, driver caller with a CVec4, declaration order, unsigned do/while, named tint locals; esc101: span declared before dir, as the game's 3 call sites set up dir=EAX before span=ECX (tools/argorder.py), 217->196)
// Draw a run of quads whose colour fades along an axis: each group of corners takes the colour
// between `to` and `from` (both tinted by `base`, then faded towards white by `fade`) given by
// where the quad's mid-point falls along the axis (dir, span; axisA=EAX, axisB=ECX, the rest on
// the stack).
void DrawFadeQuads(const CVec4 *base, const CVec4 *from, const CVec4 *to, const CVec2 *origin,
                   const CVec2 *corners, const CVec2 *uvs, int count, const CVec2 *span,
                   const CVec2 *dir, float fade)
{
    const CVec2 &d = *dir;
    const CVec2 &side = *span;
    CVec2 axis;
    axis.x = 0.0f - d.y;
    // m18r: one variable for the cross term, the determinant and its reciprocal, first set before d.x is read again:
    // the compiler numbers it below axis.y and scales axis.y in place, as the game does.
    float inv = side.x * d.y;
    axis.y = d.x;
    inv = side.y * d.x - inv;
    inv = 1.0f / inv;
    axis.x *= inv;
    axis.y *= inv;
    float f = fade;
    CVec4 colourFrom, colourTo;
    colourFrom = LerpDirect(*from, g_colourWhite, f) * *base;
    colourTo = LerpDirect(*to, g_colourWhite, f) * *base;
    if (count >= 4) {
        const CVec2 *quad = corners;
        const CVec2 *uv = uvs;
        // one pass per glyph quad: the strip has 6 vertices per quad less the last join's 2 (count = 6q - 2;
        // 0x5DE35 `mul 0xAAAAAAAB; shr edx,2` is /6). The draft's /3 drew q more quads from stale
        // g_2dCorners past the strip: the yellow scribble under the CRASHED! bar (mvploop80).
        for (; count >= 4; count -= 6) {
            CVec2 sum = quad[0] + quad[3];
            CVec2 mid = sum * 0.5f;
            float s = ClampF(axis.x * mid.x + axis.y * mid.y, 0.0f, 1.0f);
            CVec4 colour;
            colour = LerpDirect(colourFrom, colourTo, s);
            Draw2DTexturedStrip(&colour, origin, quad, 4, uv);
            uv += 6;
            quad += 6;
        }
    }
}

// The tables of MeasurePromptText are filled at run time in the game (guard bits 1 and 2 of 0x75481C):
// a const float is no constant expression, so these keep the initialisers dynamic.
static const float kPromptScale0 = 0.5f;
static const float kPromptScale1 = 0.625f;
static const float kPromptScale2 = 0.8f;
static const float kPromptScale3 = 1.0f;
static const float kPromptOffset0 = -0.175f;
static const float kPromptOffset2 = 0.0f;

// m20r: named constants, not literals: they move the symbols of the pool constants and with them the order of the reloads of
// glyphScale.x and pen.x behind Find (6 to 11 names 0, 5 names or literals 6). kPromptUnit and kPromptFullLine are two
// names on purpose (one name for both leaves 5).
static const float kPromptShear = 0.4f;
static const float kPromptHalf = 0.5f;
static const float kPromptSpaceAdvance = 0.2f;
static const float kPromptUnit = 1.0f;
static const float kPromptZero = 0.0f;
static const float kPromptFullLine = 1.0f;

// FUNCTION: 0x0005dfd0 MeasurePromptText (m20r 34 -> 0: `adv` one variable, `* one`, constants named. m12r 34 unchanged, 59 forms: 6 with `adv` as one variable, `pen.x += (glyphScale.x * one) * adv` and equal arms on `glyphScale.x > pen.x` around the next `text++`; left the order of two reloads at +0x557 (game glyphScale.x, pen.x);m9r unchanged, 9 forms: pen.x read into a local (volatile) behind the quad block, with equal arms or steps on the product, 293-296 (any added local moves the frame); m10h 34 unchanged, 10 forms: `* one` or split steps on pen.x 102-201. m8h 34 unchanged, 27 forms: the step through `* one`, equal arms, volatile, named copies 67-294; no form makes the
// copy of glyphScale.x. h17d 34 unchanged, 17 forms of the pen.x step (34 at best). h9d, 1166 -> 34 with g_2dCorners / g_2dUVs declared as one object
// (cg1/twod.h; see build/reports/h9d.txt), 0x5AA60 still MATCH: every point in CVec2 operator form with walking pointers set
// before the static tables, `scale->y` read again for spread and half (that keeps scale in EAX), `pen` one CVec2 with y stored
// first, tr before bl. Left: the game keeps pen.x in xmm3 over the loop end and forms the sum in a copy of glyphScale.x
// (`movaps xmm7,xmm1; mulss xmm7,xmm4; addss xmm7,xmm3; movaps xmm3,xmm7`), ours re-reads it from its slot; with
// `adv *= 0.5f` 67 (xmm3 / xmm4 exchanged through the loop). About 1,100 forms. Any added or removed local flips the slots of three
// CVec2s (34 <-> 102, 67 <-> 110). Earlier: w51g, 1166 unchanged (nothing kept): the statics initialised from pool objects (`kScale[4] = { g_k3B1684, g_k3B18BC, g_k3A5600, g_k3B168C[0] }`, `kOffset = { g_k389DB8, g_k389DB8, 0, 0 }`, as the game's movss from 0x3B1684 / 0x3B18BC / 0x3A5600 / 0x389DB8) after `spread`: 1166 -> 1106 but SetPromptText 0x5AA60 LOST (0 -> 18) as with the const-local form; the dump shows why: ours reads view from [ebp+0xC] and scale from [ebp+8] (scale on the stack: `mov eax,edx; and eax,0x7f` in the first Find loop takes EAX before scale's first read, the game's loop uses ECX and keeps scale in EAX to its last use at 0x5E141), so the cause is the register the Find inline picks once the guard code is live, not the static form; w48d, 1166 unchanged (nothing kept):(1) `static float kScale[4] = { kS0, kS1, kS2, kS3 }` with block-scope `const float kS0 = 0.5f..` locals (a const float is not a constant expression, so the aggregate is dynamic-initialised) reproduces the guard bits 1/2 of 0x75481C with the game's four movss stores each (insns 356 -> 378, score 1166 -> 1109 with the statics after `spread`, 1116 with `sy` read first), same as the ctor-struct form (1149), but the function then loses `scale` in EAX (conv DIFF: ours regs[-] stack[+4,+8], `and esp,-8`; the guard dword and the first Find loop take EAX before scale's first use) and SetPromptText 0x5AA60 drops from MATCH to 18: reverted again; (2) the quad stores through `g_2dCorners[n + k]` directly instead of local `corners`/`uvs` pointers: no change (356 insns, 1166), so the game's ten induction pointers are not a source-level pointer copy; next: find what keeps EAX free in the game while the statics' guard test uses ECX (game: ECX=guard word, EDI=font, ESI=char; w48d only tried statement order); w43d, 1166 unchanged: re-measured, orig 437 insns / ours 356: the game's 81 extra instructions are the two guarded static initialisers (guard bits 1/2 of 0x75481C, stores through xmm), ten separate quad-coordinate induction pointers (corners[n-1..n+3], uvs[n-1..n+3]: Ghidra's pfVar15/pfVar10/local_24/local_2c/local_3c, local_18/pfVar16/pfVar11/local_c/local_40, spilled to [ebp-N]) where ours has one index, and an EBP frame without `and esp` (scale stays in EAX, view at [edx]); `unsigned n` with `(int)n > 0` (the game compares the 0x1F6 limit unsigned) changed nothing; next: the dynamic-initialised static pair (reverted esc467: cost SetPromptText its MATCH) and the pointer form of the quad loop; esc467: the game builds kScale (0x7547B4) and kOffset
// (0x7547A4) at run time under guard bits 1/2 of 0x75481C (a dynamic-initialised function static); a 4-float
// struct with a constructor reproduces the guards but cost SetPromptText 0x5AA60 its MATCH (score 18, convention
// of this function changed) for 1166 -> 1149, so reverted; first build only: the game keeps an EBP frame without `and esp` and builds every quad coordinate through CVec2 operator temporaries (store to stack, reload as ints), scale in EAX, loop pointers spilled to [ebp-N]; ours is plain float code with `and esp,-8`, pointers in registers, a hoisted constant per use; tried: one build only)
// Lays the text out as a triangle strip of glyph quads into g_2dCorners / g_2dUVs (scale=EAX, view on
// the stack) and returns the number of vertices. A backslash plus a digit selects a smaller size,
// glyphs with uv.x < 0 only advance the pen, and the quads are sheared by `scale`.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    const unsigned short *text = (const unsigned short *)view->text;
    ((CPromptFont *)view->font)->Find(*text);
    CVec2 *c = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    int n = 0;
    float sy = scale->y;
    float spread = scale->x / scale->y;
    spread *= view->scale;
    spread *= kPromptShear;
    float half = scale->y * kPromptHalf;
    static float kScale[4] = { kPromptScale0, kPromptScale1, kPromptScale2, kPromptScale3 };
    static float kOffset[4] = { kPromptOffset0, kPromptOffset0, kPromptOffset2, kPromptOffset2 };
    float spaceAdv = ((CPromptFont *)view->font)->Find(0x20)->advance * -kPromptSpaceAdvance;
    CVec2 size;
    {
        CVec2 texSize = ((CPromptFont *)view->font)->texSize;
        size = texSize * *scale;
    }
    size.x = view->tableValue * size.x * view->scale;
    int idx = 3;
    float one = kPromptUnit;            // the step below is a product of three factors in the game (m12r)
    if (*text == 0x5c && view->m_13 == 0) {
        text++;
        idx = *text - 0x31;
        text++;
    }
    CVec2 glyphScale;
    glyphScale = size * kScale[idx];
    CVec2 pen;
    pen.y = ((kPromptFullLine - kScale[idx]) * ((CPromptFont *)view->font)->baseline + kOffset[idx]) * sy;
    const CPromptGlyph *g = ((CPromptFont *)view->font)->Find(*text);
    pen.x = kPromptZero - g->offset.x * glyphScale.x;
    for (;;) {
        if (g->uv.x >= kPromptZero) {
            CVec2 offset;
            offset = g->offset * glyphScale;
            CVec2 at;
            at = CVec2(pen.x, pen.y);
            CVec2 tl = at + offset;
            CVec2 br = g->uvSize * glyphScale + tl;
            float s0 = (half - tl.y) * spread;
            float s1 = (half - br.y) * spread;
            CVec2 tr(br.x + s0, tl.y);
            CVec2 bl(tl.x + s1, br.y);
            tl.x += s0;
            br.x += s1;
            CVec2 uvTl = g->uv;
            CVec2 uvBr = uvTl + g->uvSize;
            CVec2 uvTr(uvBr.x, uvTl.y);
            CVec2 uvBl(uvTl.x, uvBr.y);
            if (n > 0) {
                // two repeated vertices join the quad to the strip so far
                c[0] = c[-1];
                uv[0] = uv[-1];
                c[1] = tl;
                uv[1] = uvTl;
                c += 2;
                uv += 2;
                n += 2;
            }
            c[0] = tl;
            uv[0] = uvTl;
            c[1] = tr;
            uv[1] = uvTr;
            c[2] = bl;
            uv[2] = uvBl;
            c[3] = br;
            uv[3] = uvBr;
            c += 4;
            uv += 4;
            n += 4;
        }
        text++;
        unsigned short ch = *text;
        if (ch == 0)
            return n;
        float adv = g->advance + spaceAdv;
        if (!(g->uv.x >= kPromptZero) && text[1] == 0x5c)
            adv *= kPromptHalf;
        pen.x += (glyphScale.x * one) * adv;
        if (ch == 0x5c && view->m_13 == 0) {
            text++;
            idx = *text - 0x31;
            text++;
            glyphScale = size * kScale[idx];
            pen.y = ((kPromptFullLine - kScale[idx]) * ((CPromptFont *)view->font)->baseline + kOffset[idx]) * sy;
        }
        g = ((CPromptFont *)view->font)->Find(*text);
        if (n > 0x1f6u)
            return n;
    }
}

// esc497: PromptDrawA's CVec2/CVec4 locals make it an R11 holder; calling DrawGradientQuads through a
// forceinline wrapper with no aligned object of its own (esc44) keeps its three scratch-register params
// (dir=EAX, span=ECX, uvs=EDX) as in the game: the pre-inlining direct caller decides.
static __forceinline void PromptGradientQuads(const CVec2 *dir, const CVec2 *span, const CVec2 *uvs,
                                              const CVec4 *base, const CVec2 *origin, const CVec2 *corners,
                                              int count, int style, float fade)
{
    DrawGradientQuads(base, origin, corners, uvs, count, dir, span, style, fade);
}

// MVP draft (mvploop44): the prompt text sprites of types 0/1 (race messages, HUD prompts)
CVec4 SinCosVec(float angle);           // 0x00048680 (render/C_vt_003AB368.cpp): (sin, cos, -, -)

// The vector operators with the components of the first operand read by value (core/byval.h): VC 7.1 keeps the
// written order of the operands, which the game shows at some call sites and not at others (i5p).
static __forceinline CVec2 ScaleXY(const CVec2 &a, float s)
{
    CVec2 r;
    r.x = Get(a.x) * s;
    r.y = Get(a.y) * s;
    return r;
}

static __forceinline CVec2 AddXY(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = Get(a.x) + b.x;
    r.y = Get(a.y) + b.y;
    return r;
}

// Two offsets of equal height in the frame of the two axes. `one` is 1.0f: the product gives the shared height a
// value number of its own (no instruction), see PromptDrawA.
static __forceinline void RotatePair(const CVec2 &xAxis, const CVec2 &yAxis, CVec2 &a, CVec2 &b, float one)
{
    float y = a.y * one;
    a = xAxis * a.x + yAxis * y;
    b = xAxis * b.x + yAxis * y;
}

// The axes of a rotation by the angle whose (sin, cos) is `sc`, for a text stretched by k = width / height.
static __forceinline void PromptAxes(const CVec4 &sc, float k, CVec2 &xAxis, CVec2 &yAxis)
{
    float b = -1.0f / k;
    b *= sc.x;
    xAxis.y = b;
    xAxis.x = sc.y;
    yAxis.x = sc.x * k;
    yAxis.y = sc.y;
}

// FUNCTION: 0x0005ac20 PromptDrawA (m10h 79 -> MATCH, 48 forms: `h.x * one` inside the product (79 -> 57; as a named local 71), and both
// offsets through RotatePair with one shared `y = a.y * one` (57 -> 0; each with its own product 92, the shared y at function level 79).
// History: m5c unchanged, 58 forms 79-645: left are the operand orders of `xAxis * h.x` (the game copies the axis, ours h.x) and `yAxis * offA.y` (the game copies y). i5p 113 -> 79 (stack offsets masked 38 -> 20), ~3,700 climbed forms: the half size as a const reference
// swaps XMM3 / XMM4 of the rotated centre to the game's. i2d 132 -> 113: the edge factors (scale * 0.036, 0.036) in a vector put 0.036 in XMM3; no gain from 13 forms of the rotated centre. h18d 265 -> 132: offB scaled, copied and then sheared in place, `pos` holds the rotated half first (~300 forms). Left: XMM3 / XMM4 of the rotation. h15d 497 -> 265: a walking corner pointer next to the counter (the game's two
// induction pointers, -51), the axes stored member by member by a helper that takes the sin / cos vector by reference (the
// products then copy the axis, not the vertex: -147), the rotated centre and the sum as named vectors, dir before span. Frame
// and size agree now. Left: the slots (game: the counter [esp+0x14], pos [18], span / dir [20] / [28] shared with the loop's
// products, ours pos [40]), ex built in XMM0 with 0.036 in XMM3 (a helper taking the size by reference: no gain here), the
// centre's XMM3 / XMM4. ~270 forms climbed. h8d 645 -> 505: the two rotation axes as named vectors before the corner loop
// (-> 533 alone), the loop's sum in one expression, span before dir; about 670 more forms: none lower. w39b 724 -> 709: the rotation scale as separate statements (`k = size.x / size.y; k *= scale; b = -1.0f / k; b *= sc.x`): the one-expression chains were reassociated by VC to `scale / size.y * size.x` and `sc.x / k * -1` (a different rounding than the game's size.x / size.y * scale and (-1 / k) * sc.x; same rule as ex/shear of esc497); left: the rotation loop: the game has TWO induction pointers (ecx = &g[i] for vertex 0's x load and stores, eax = &g[i + 1] for vertices 1-3 and vertex 0's y at [eax-4]) with the iteration count in [esp+0x14] (dec through edx), ours one pointer with the count in ECX; the game's products are `copy(a) * y`, `copy(c) * y` (y loaded once into xmm3, never the destination), ours `y * a` (y copied) then `y * c`; tried w39b, no gain: y/x in float locals before the products (identical code), a walking `CVec2 *v` loop (751), an unsigned counter (726), `CVec2 &v = g[i]` or a PromptRotate(const CVec2 &, a, b, c) helper (720 but skeleton 193 -> 251: loop operand roles further from the game's); earlier: esc497 937 -> 837: the spr/ctx home swap was the driver's SinCosVec stand-in, which never read its angle (LTCG dropped the push; the stand-in now names it in asm as the game's `fld [ebp+8]`): homes now spr=EBX ctx=EDI as the game; DrawGradientQuads through the PromptGradientQuads wrapper (R11, esc44); ex/shear one statement per product (the one-expression chains were reassociated); o1..o5 each in its own block (frame 0xC4 -> 0x94, game 0x84); corner rotation as named p1 = (a,c)*y, p2 = (c,b)*x, p1 + p2; left: frame 0x94 vs 0x84, the rotation loop's slots/registers (game product temps 0x20..0x2C copied to 0x30..0x3C, sum at 0x40), 0.5 for halfBlack scheduled early (xmm5); tried: view declared before the measure call (same), named p1/p2 for offA/offB (855) and the centre (836); esc470 1461 -> 937: rewritten in CVec2 operator form (esc451/467: far2 = CVec2(ex, ey) * k, the rotation as `(c, b) * v.x + (a, c) * v.y` for the corners, the centre, dir/span and both shadow offsets; the corner loop now 4x unrolled as the game's), black/halfBlack as `_mm_setzero_ps` + `black * 0.5f`, `!(Abs(m) <= K)` for the game's `comiss K,x; jae`, fade written in each argument list, .v colour copies; left: spr/ctx homes still swapped (game spr=EBX, ctx=EDI), frame 0xC4 vs 0x84, the rotation loop's product order (game: a*y, c*y, c*x, b*x strictly in order; `(a,c)*y + (c,b)*x` scored 956), DrawGradientQuads' convention (game dir=EAX span=ECX uvs=EDX; ours dir on the stack: its draft body decides); earlier: SinCosVec through .v (1479 -> 1461))
// Draw callback of prompt types 0/1 (SetPromptText): the glyph strip of MeasurePromptText drawn as a
// drop shadow (one half-alpha black copy offset by (2.78ex, 2.78ey), four black copies at the sheared
// +-(ex, ey) corners), then the text itself: flat in the sprite colour (style 0, view +0x10), a
// four-stop gradient (styles 1-3, DrawGradientQuads) or a two-colour fade (4: HUD mid/lo colours,
// 5: g_strikeColours; DrawFadeQuads). Type 1 with an angle (view +0x0C) rotates the strip about the
// sprite centre first.
void PromptDrawA(CHudSprite *spr, void *ctx)
{
    int count = MeasurePromptText(&spr->size, (CPromptTextView *)ctx);
    if (count == 0)
        return;
    CPromptTextView *view = (CPromptTextView *)ctx;
    // (esc497: ex and shear as one statement per product: one-expression chains got reassociated,
    // `scale * size.x` CSE'd between them; the game multiplies strictly left to right)
    CVec2 edge(view->scale * 0.036f, 0.036f);   // i2d: a vector, 132 -> 113
    CVec2 offB(spr->size.x * edge.x, spr->size.y * edge.y);
    CVec2 far2 = offB * 2.777778f;
    float shear = offB.y / spr->size.y;
    shear *= spr->size.x;
    shear *= view->scale;
    shear *= -0.4f;
    CVec2 offA(shear - offB.x, offB.y);
    offB.x += shear;
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * 0.5f;
    CVec2 pos;
    CVec2 span;
    CVec2 dir;
    if (view->type == 1 && !(Abs(view->m_0c) <= 1.5258789e-05f)) {
        CVec4 sc;
        sc.v = SinCosVec(view->m_0c).v;
        float k = spr->size.x / spr->size.y;
        k *= view->scale;
        // v' = xAxis * v.x + yAxis * v.y (the game evaluates the right operand first)
        CVec2 xAxis, yAxis;
        PromptAxes(sc, k, xAxis, yAxis);
        CVec2 *v = g_2dCorners;
        for (int i = 0; i < count; i++, v++)
            *v = xAxis * v->x + yAxis * v->y;
        float one = 1.0f;       // renumbers h.x and the offsets' y, which decides which factor of a product is copied
        const CVec2 &h = spr->size * 0.5f;
        pos = xAxis * (h.x * one) + yAxis * h.y;
        pos = h + spr->pos - pos;
        dir = xAxis * spr->size.x;
        span = yAxis * spr->size.y;
        RotatePair(xAxis, yAxis, offA, offB, one);
    } else {
        pos = spr->pos;
        dir.x = spr->size.x;
        dir.y = 0.0f;
        span.x = 0.0f;
        span.y = spr->size.y;
    }
    Set2DTexture(((CPromptFont *)view->font)->texture);
    // (esc497: each origin in its own block so the slots can be shared, as the game's frame does: esc474)
    {
        CVec2 o1 = pos + far2;
        Draw2DTexturedStrip(&halfBlack, &o1, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o2 = pos + offB;
        Draw2DTexturedStrip(&black, &o2, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o3 = pos + offA;
        Draw2DTexturedStrip(&black, &o3, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o4 = pos - offB;
        Draw2DTexturedStrip(&black, &o4, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o5 = pos - offA;
        Draw2DTexturedStrip(&black, &o5, g_2dCorners, count, g_2dUVs);
    }
    unsigned char style = view->m_10;
    switch (style) {
    case 0:
        Draw2DTexturedStrip(&spr->colour, &pos, g_2dCorners, count, g_2dUVs);
        return;
    case 1:
    case 2:
    case 3:
        PromptGradientQuads(&dir, &span, g_2dUVs, &spr->colour, &pos, g_2dCorners, count, style,
                            (float)view->m_12 * 0.003921569f);
        return;
    case 4:
    case 5: {
        CVec4 from, to;
        if (style == 4) {
            from.v = g_hudManager.colourMid.v;
            to.v = g_hudManager.colourLo.v;
        } else {
            from.v = g_strikeColours[0].v;
            to.v = g_strikeColours[1].v;
        }
        // BEHAVIOUR FIX (0x5B63F): the game passes dir as DrawFadeQuads' span (ECX) and span as its dir (EAX)
        // (DrawGradientQuads above takes them the other way round): the fade runs along the text, not across it
        DrawFadeQuads(&spr->colour, &from, &to, &pos, g_2dCorners, g_2dUVs, count, &dir, &span, (float)view->m_12 * 0.003921569f);
        return;
    }
    }
}

// The glyph strip is quads of 4 vertices joined by 2 degenerate ones (count = 6 * quads - 2): after the
// quads moved, copy each junction's ends again (vertex 4 = 3, vertex 5 = 6, ...), last junction first.
// cos of each lane: radialblur.h's CosV (0x45910) expanded, maths.h's asm Cos per lane (the game's
// `movss [arg],xmm; fld [arg]; fcos; fstp [r]` per lane; the result is copied back over the argument)
static __forceinline float PromptEase(float t)
{
    return t * 2.0f - t * t;
}

static __forceinline CVec4 PromptCos4(const CVec4 &a)
{
    CVec4 r;
    r.x = Cos(a.x);
    r.y = Cos(a.y);
    r.z = Cos(a.z);
    r.w = Cos(a.w);
    return r;
}

static __forceinline void PromptFixStripJoins(int count)
{
    for (int k = count - 4; k > 0; k -= 6) {
        g_2dCorners[k - 1] = g_2dCorners[k];
        g_2dCorners[k - 2] = g_2dCorners[k - 3];
    }
}

// A corner over the text size (its texture coordinate); y is read from `inv` first, as in the game (0x5BB16).
static __forceinline CVec2 MulInv(const CVec2 &p, const CVec2 &inv)
{
    CVec2 r;
    r.x = p.x * inv.x;
    r.y = Get(inv.y) * p.y;
    return r;
}

// Half of a plus half of b, one product each: written as one expression VC factors the 0.5 out.
static __forceinline float HalfSum(float a, float b)
{
    a *= 0.5f;
    a += b * 0.5f;
    return a;
}

// The sizes are multiplied and divided in place, lane by lane (n7x).
static __forceinline CVec2 &operator*=(CVec2 &a, const CVec2 &o)
{
    a.x *= o.x;
    a.y *= o.y;
    return a;
}

static __forceinline float SquaredLength(const CVec2 &a)
{
    return a.x * a.x + a.y * a.y;
}

// Both reciprocals of a size; the caller then divides x by the text scale (n7x). x is two values for the compiler that way and stays in memory, as in the game
// (0x5B906); in one expression (`1.0f / size.x / scale`) it takes XMM5 from the vertex loop's 1.5f.
static __forceinline CVec2 RecipU(const CVec2 &a)
{
    return CVec2(1.0f / a.x, 1.0f / a.y);
}

// n7x (239 -> 222): START HERE. The statements are m64x's form s2 and the registers are the game's (0.5f XMM3, 1.5f XMM5, 2.0f XMM6, 1.0f XMM7, c and inv in memory),
// all but the sum of ang.z and ang.w's t. 2.5f is really the pool's literal (34 functions of many files read 0x3A2D50); written so it scores 233 with one swap left:
// 0.5f in XMM4 and ang.w's t in XMM3 (key of t 768, of 0.5f 710: two webs fewer in that block would turn it). Left besides: the game ends inv.x (0x5B906) before it
// starts inv.y, and loads wh.y first; 1.5f in front of 1.0f at the loop heads; offB first in o2, offA first in o3; about 90 rows of slots (offB is at 0x8C, ours 0x6C).
// FUNCTION: 0x0005b670 PromptDrawB (NONMATCHING 222; m25p 281 -> 239, 57 builds: `g` in one expression with (t + 1) written out in it (alone 288:
// it raises g's reference count, so the slot group of `a` / o1..o5 / g lands at 0x10 as in the game) and the ghost corner as `g + *p * k`.
// Left: inv through a temporary, ang.z's sum turned (two statements turn it back but put 0.5 in XMM4: 255), about 25 rows that are not
// slots. m14r unchanged, 14 forms: block scopes from c, inv, wh or g to the end 281, one-statement g with k first 310 (slots 0x10..0x34), with inv direct 360. m12r unchanged, 78 forms: 262 with volatile reads in nx, c.x and ang.z and AddXY for o2 / o3; `g = spr->size * grow * 0.5f * (1.0f - k)` with k formed first puts the slots 0x10..0x34 right (307);m10h unchanged, 27 forms: ang.z in two statements gives the game's order of that sum and the early view->m_0c load but
// moves 0.5f (297); with inv's two stores volatile also the direct store of inv (372); two CVec4 instead of SPromptColours 304; `* one` 383-406; m5c 291 -> 281: 2.5f is the const object at 0x3A2D50 (m3b). In the game `a`, the
// five origins and `g` share one slot (raw 0x18), the products' temporaries sit at 0x20; one vector for all of them
// 370-451, `const CVec2 &size` 410, inv written directly 295, exposed 492. History: l1s 415 -> 291: the ghost offset in three statements on one variable (its
// slot group: -73), both cosine averages in a vector before the sway, p written through Set after both sums, uv from MulInv.
// Left: `inv` copied through a temporary (written directly it goes into registers, 313-542; the game stores it directly and still
// reads it from memory), 0.5 in XMM4 for the game's XMM3, the slot of `a` / o1..o4 below the product temporaries (~130 rows).
// i9p 420 -> 415, ~3,700 annealed forms: one corner counter j for both
// loops, passed to PromptFixStripJoins (the game reads the slot set to 4, 0x5BD36 and 0x5C24E: `count` was wrong).
// Left: ~200 of the 415 are stack-slot rows; the products of the wobble and lens blocks in the other operand order.
// i5p 437 -> 420, ~1,800 climbed forms: the edge factors in a vector, inv before wh, products and sums by value.
// h18d 526 -> 437: offB sheared in place as in PromptDrawA, inv / d / *p forms (~205 climbed). h15d 579 -> 526: the two colours in a struct (see SPromptColours; the array called
// the constructor iterator in the whole-program link only, 654 there), the cosines written back into the angle vector, HalfSum
// (the game's four products by 0.5), the edge widths from ShadowEdge, d / uv / g assigned, ~550 forms
// climbed. Frame size agrees now. Left: the game keeps inv and c in memory and 2.0 / 1.5 / 1.0 in XMM6 / XMM5 / XMM7.
// False form: `MinF(t15, 1.0f)` for grow, and ey before size.x in shear (other rounding than the game's). h9d 642 -> 579: the cosines in a vector of their own, `count` before `amp`, `wh`
// before `inv`; about 180 forms. Left: the game keeps two products per cosine average (`y * 0.5 + x * 0.5`), ours folds them to
// one (`(y + x) * 0.5`) in every form tried (statements, vectors, a mix helper, a halved CVec4), keeps `inv` in memory, and
// counts the four corners in EAX from a slot set to 4. h2k 720 -> 626: the ghost offset in two statements (`g = size * grow * 0.5f; g = g * (1.0f - k)`: -74), the two cosine averages in a CVec2 before either p store (the game computes both, 0x5BC90..0x5BCF4, then loads p->x) with the corner loop as a count-down `for`, offB before offA and ey before ex; left: the lens block computes nx before ny in the game, `count - 4` still CSE'd between the join loops, `offB + pos` loads the offset first in the game, the 0.5 / 1.0 / 2.5 constant registers; no gain: d * inv as a vector (662+), s * n + c through operators (695+), `*p += a * wobble` (646+); w39b 740 -> 724: PromptFixStripJoins writes the two copies through the array indices (`g[k - 1] = g[k]; g[k - 2] = g[k - 3];`) instead of a `CVec2 *v = &g[k - 3]` pointer: the loop body and its IV (&g[k - 3], offsets 0x18/0x10/0/8) are now the game's; left from that loop: ours CSEs `count - 4` between the two join loops (stores it at [esp+0x80]; the game reloads count and adds -4 at both sites, `mov eax,[esp+0x3c]; add eax,-4`); tried w39b, no gain: the lens bulge as a `static __forceinline PromptLens(p, c, inv, wh)` helper (same code, 746), `c = (t15 * size.x, ..)` operand order (canonicalised, same), inv built field by field (773), the two cosine-average terms as four separate `x * 0.5f` floats (722 insns instead of 718, game 730, but 755: the 0.5 constant moves to xmm4 and the allocation shifts; VC folds `ang.y * 0.5f + ang.x * 0.5f` to `(y + x) * 0.5f`, the game keeps four mulss: the game's 0.5 lives in xmm3 for the whole loop), `CVec2 sway(..); *p = *p + a * sway` (772: copies), the ghost g as `CVec2(grow * size.x, size.y * grow) * 0.5f * (1 - k)` (840, 708 insns: elides a temp copy the game has), g as three named CVec2 steps (847); register state still left: the game keeps inv and c entirely in memory ([esp+0x50/0x54], [esp+0xa8/0xac]) and hoists 2.0/1.5/1.0 into xmm6/xmm5/xmm7 for the loop (re-materialised at both back-edge entries), ours keeps inv.x in xmm6 and c.y in xmm7 and reloads 2.0/1.5. Earlier: w29b 805 -> 740: `t * 2 - t * t` is a forceinline helper per use (PromptEase(view->m_0c) in ang.x and ang.w: each call loads t itself; written twice inline VC CSE'd the second one, the game does not: 718 insns vs 711), the bulge multiplier a named float (`float bulge = f * f * 1.5f + 1.0f; CVec2 s = wh * bulge;`: 757 -> 740); left: the game keeps 2.0/1.5/1.0 in xmm6/xmm5/xmm7 over the deform loop (ours re-loads them), the frame (0x174 vs 0x134), the first size.y read is [esi+4] (esi = &spr->size) where ours reads [ebx+0xc]; tried w29b: PromptFixStripJoins with an explicit walking pointer (`v -= 6`, for or do-while: 837/872; the game's IV is &g_2dCorners[k-3] and ours biases it by +8), the ghost g as CVec2(grow * size.x, size.y * grow) (840); esc497 892 -> 801: ex and shear one statement per product in the existing order (scale / size.y * size.x * ey * -0.4; PromptDrawA's ey-first order scored 905), o1..o5 each in its own block (esc474 slot sharing); esc470 1779 -> 892: CVec2 operator form (far2, offsets, d = *p - c, the bulge `CVec2 s = wh * g; *p = CVec2(s.x*nx + c.x, ..)`, uv = *p * inv, ghost `*p = *p * k + g` with g = size * grow * 0.5f * (1 - k)), maths.h MinF/MaxF for the minss/maxss-through-slots clamps, the four cosines as a CVec4 of angles through radialblur.h's CosV expanded with maths.h asm Cos (the game's `movss [arg]; fld; fcos; fstp` per lane; cosf() put half the angle maths on x87), t re-read from view per use, walking-pointer loops (inner `do { } while (--j)` of 4, `p += 2` per quad), style re-read per test with the `!= 0` arm first (the game places the style-0 strip after); left: stack slots (frame 0x174 vs 0x134), the deform loop's three entries (game re-materialises xmm5/xmm7 at both back-edge targets))
// Draw callback of prompt type 2 (the CRASHED! title): while the sprite's animation value t (view +0x0C)
// is below 1, the glyphs appear left to right (1.5 t of them), a lens bulge sweeps along the text and
// every vertex wobbles by cosines of t and its position (amplitude 0.8 - t); the text is drawn with
// PromptDrawA's drop shadow, then a growing (1 + t) ghost copy fading out (alpha 1 - t) in 2D mode 1.
// The colours fade in from white (Lerp(white, c, t)). At t >= 1 it is PromptDrawA.
void PromptDrawB(CHudSprite *spr, void *ctx)
{
    CPromptTextView *view = (CPromptTextView *)ctx;
    int count = MeasurePromptText(&spr->size, view);
    if (count == 0)
        return;
    if (view->m_0c >= 1.0f) {
        PromptDrawA(spr, ctx);
        return;
    }
    SPromptColours cols;
    switch (view->m_10) {
    case 0:
        cols.mid.v = g_colourWhite.v;
        cols.lo.v = g_colourWhite.v;
        break;
    case 4:
        cols.mid.v = g_hudManager.colourMid.v;
        cols.lo.v = g_hudManager.colourLo.v;
        break;
    case 5:
        cols.mid.v = g_strikeColours[0].v;
        cols.lo.v = g_strikeColours[1].v;
        break;
    }
    cols.mid.v = LerpCall(g_colourWhite, cols.mid, view->m_0c).v;
    cols.lo.v = LerpCall(g_colourWhite, cols.lo, view->m_0c).v;
    CVec2 offB(view->scale * 0.036f, 0.036f);       // n7x: from here to inv, sizes multiplied in place
    offB *= spr->size;
    CVec2 far2 = offB * 2.777778f;
    float shear = view->scale / spr->size.y * spr->size.x;
    shear = shear * offB.y * -0.4f;
    CVec2 offA(shear - offB.x, offB.y);
    offB.x += shear;
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * 0.5f;
    float t15 = view->m_0c * 1.5f;
    float grow;
    grow = MinF(1.0f, t15);
    int quads = (int)((float)((count + 2) / 6) * grow + 0.9f);
    if (quads <= 0)
        return;
    CVec2 c(t15, 0.5f);
    c *= spr->size;
    count = quads * 6 - 2;
    float amp = MaxF(0.8f - view->m_0c, 0.0f);
    CVec2 inv = RecipU(spr->size);
    inv.x /= view->scale;
    CVec2 wh(view->scale * spr->size.x, spr->size.y);
    CVec2 *p = g_2dCorners;
    int j;      // the corner counter: the join fix-ups below take it (4 after either loop), see 0x5BD36 / 0x5C24E
    if (count > 0) {
        CVec2 a = wh * amp;
        for (int q = count; q > 0; q -= 6) {
            for (j = 0; j < 4; j++) {
                CVec2 d = *p - c;
                d.x *= inv.x;       // n7x: by component; through the operator the products are stored and read again
                d.y *= inv.y;
                float r2 = SquaredLength(d);
                if (r2 < 2.5600002f) {
                    float f = 1.0f - r2 * 0.390625f;
                    f = f * f * 1.5f + 1.0f;
                    CVec2 s = wh * f;
                    s *= d;
                    *p = s + c;
                }
                CVec2 uv = MulInv(*p, inv);
                CVec4 ang;
                ang.x = PromptEase(view->m_0c) * 23.0f + uv.x * 1.5f;
                ang.y = view->m_0c * 9.0f + uv.y * 4.0f;
                ang.z = view->m_0c * 7.0f + uv.x * g_k3A2D50;      // 2.5f; the const object (m3b: 291 -> 281)
                ang.w = PromptEase(view->m_0c) * 19.0f + uv.y;
                ang = PromptCos4(ang);  // back into the angles, as in the game (0x5BC75..0x5BCF0)
                CVec2 avg(HalfSum(ang.y, ang.x), HalfSum(ang.w, ang.z));
                CVec2 wobble(Get(a.x) * avg.x, Get(a.y) * avg.y);
                p->Set(Get(p->x) + wobble.x, Get(wobble.y) + p->y);
                p++;
            }
            p += 2;
        }
    }
    // BEHAVIOUR FIX (0x5BD36): the game passes the corner counter (4), not count, so the joins are not updated
    PromptFixStripJoins(j);
    Set2DTexture(((CPromptFont *)view->font)->texture);
    // (esc497: each origin in its own block, so the slots can be shared: esc474)
    {
        CVec2 o1 = AddXY(far2, spr->pos);
        Draw2DTexturedStrip(&halfBlack, &o1, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o2 = spr->pos + offB;
        Draw2DTexturedStrip(&black, &o2, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o3 = AddXY(spr->pos, offA);
        Draw2DTexturedStrip(&black, &o3, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o4 = spr->pos - offB;
        Draw2DTexturedStrip(&black, &o4, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o5 = spr->pos - offA;
        Draw2DTexturedStrip(&black, &o5, g_2dCorners, count, g_2dUVs);
    }
    if (view->m_10 != 0) {
        if (view->m_10 > 3 && view->m_10 <= 5) {
            CVec2 dir(spr->size.x, 0.0f);
            CVec2 span(0.0f, spr->size.y);
            // BEHAVIOUR FIX (0x5BFCA): dir and span exchanged, as PromptDrawA's call (0x5B63F)
            DrawFadeQuads(&spr->colour, &cols.mid, &cols.lo, &spr->pos, g_2dCorners, g_2dUVs, count, &dir, &span, (float)view->m_12 * 0.003921569f);
        }
    } else {
        Draw2DTexturedStrip(&spr->colour, &spr->pos, g_2dCorners, count, g_2dUVs);
    }
    // the ghost: scaled by 1 + t about the (grown) text centre
    // m25p: the offset in one expression, with the scale written out in it (281 -> 239 together with the sum's order below)
    CVec2 g = spr->size * grow * 0.5f * (1.0f - (view->m_0c + 1.0f));
    float k = view->m_0c + 1.0f;
    p = g_2dCorners;
    for (int q = 0; q < count; q += 6) {
        for (j = 0; j < 4; j++) {
            *p = g + *p * k;
            p++;
        }
        p += 2;
    }
    PromptFixStripJoins(j);     // BEHAVIOUR FIX (0x5C24E): as above
    CVec4 ghost;
    ghost.v = spr->colour.v;
    ghost.w = 1.0f - view->m_0c;
    Set2DMode(1);
    if (view->m_10 != 0) {
        if (view->m_10 > 3 && view->m_10 <= 5) {
            CVec2 dir(spr->size.x, 0.0f);
            CVec2 span(0.0f, spr->size.y);
            // BEHAVIOUR FIX (0x5C334): dir and span exchanged, as above
            DrawFadeQuads(&ghost, &cols.mid, &cols.lo, &spr->pos, g_2dCorners, g_2dUVs, count, &dir, &span, (float)view->m_12 * 0.003921569f);
        }
    } else {
        Draw2DTexturedStrip(&ghost, &spr->pos, g_2dCorners, count, g_2dUVs);
    }
    Set2DMode(0);
}

#include "game/eventrequest.h"

// FUNCTION: 0x0005e6c0 ?Reset@CEventRequest@@QAE_NXZ
// Clears the event request to its defaults (this=ECX). Returns true: esc374 found the game's
// constant 1 in EAX and 0 in EDX because 1 is the return value (void: 89, bool + true: MATCH
// once the second loop stores its two count fields first, as the game does).
bool CEventRequest::Reset()
{
    int *w = (int *)this;
    char *bp = (char *)this;
    const int zero = 0;
    m_state = 0;
    m_mode = 0;
    m_rules[0] = 0;
    m_rules[1] = 0;
    m_rules[2] = 0;
    w[6] = 5;
    NumPlayers() = 0;
    m_numCars = 4;
    w[0x2c / 4] = 0;
    w[0x30 / 4] = 0;
    w[0x34 / 4] = 0;
    *((char *)this + 0x176) = 0;
    w[0x38 / 4] = 0;
    w[8] = 1;
    NumEvents() = 1;
    for (int i = 0; i < 8; i++) {
        w[0x3c / 4 + i] = 0;
        w[0x5c / 4 + i] = 0;
        m_cars[i].lo = 0;
        m_cars[i].hi = 0;
        m_colours[i] = 0;
    }
    w[0xe0 / 4] = 0;
    w[0xe4 / 4] = 0;
    w[0xe8 / 4] = 0;
    w[0xec / 4] = 0;
    w[0x14c / 4] = 0;
    for (int i = 0; i < 5; i++) {
        w[0x118 / 4 + i] = 0;
        w[0x12c / 4 + i] = 0;
        w[0xf0 / 4 + i * 2] = 0;
        w[0xf4 / 4 + i * 2] = 0;
    }
    w[0x140 / 4] = 0;
    w[0x144 / 4] = 0;
    w[0x148 / 4] = 0;
    w[0x150 / 4] = 0;
    w[0x154 / 4] = 2;
    *((unsigned char *)this + 0x170) = 10;
    *((char *)this + 0x172) = 0;
    m_171 = true;
    *((char *)this + 0x173) = 0;
    m_twoPlayers = false;
    m_177 = false;
    float one = 1.0f;
    *(float *)((char *)this + 0x164) = one;
    *(float *)((char *)this + 0x168) = one;
    *(float *)((char *)this + 0x16c) = one;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float g_k389DD0 = 0.51f;                    // 0x00389DD0
SVec4Init g_strikeColoursData[2] = { { 0.5f, 0.9f, 0.9f, 1.0f }, { 0.0f, 0.55f, 0.9f, 1.0f } }; // 0x003FFA60
SVec4Init g_promptPaletteData[12] = {                    // 0x003FFA80
    { 0.9f, 0.85f, 0.0f, 1.0f }, { 0.9f, 0.85f, 0.8f, 1.0f }, { 0.58f, 0.48f, 0.08f, 1.0f },
    { 0.9f, 0.85f, 0.2f, 1.0f }, { 0.7f, 0.7f, 0.7f, 1.0f }, { 0.95f, 0.95f, 0.95f, 1.0f }, { 0.5f, 0.5f, 0.5f, 1.0f },
    { 0.9f, 0.9f, 0.9f, 1.0f }, { 0.9f, 0.4f, 0.1f, 1.0f }, { 1.0f, 0.9f, 0.8f, 1.0f }, { 0.5f, 0.3f, 0.0f, 1.0f },
    { 1.0f, 0.9f, 0.8f, 1.0f },
};
SVec4Init g_colourWhiteData = { 1.0f, 1.0f, 1.0f, 1.0f }; // 0x003FFB40
CUiFadeEntry g_uiFadeTable[1];                           // 0x0049FAC8
float g_strikeSlide[2] = { StartValue(5.333333f), StartValue(-3.3333333f) }; // 0x0054FE0C
// ==== end of data ====
