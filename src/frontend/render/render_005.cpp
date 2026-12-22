// render_005 (config/tu_split.csv tu 338, 0xF8480-0xF8F30): front-end text measuring / text sprite set-up.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/textsprite.h"
#include "core/conv.h"

void NullFunction();
void DrawTextSpriteCb(CTextSprite *spr, void *ctx);     // 0xF8B90

// FUNCTION: 0x000f8480 (esc301 MATCH: the texSize copy as a CVec2 temporary (esc75: not W, so the game's own `and esp,-8`) and `result = 0.0f` declared after the loop (declared first, its xorps is hoisted to the entry and the first Find loop's padding moves: 36); earlier, esc259 26 -> 25 with ddc's body; earlier: only the frame differs: ours is AE `sub esp,8` with ts at [ebp-8], the game has `and esp,-8; sub esp,0xc` with ts at [esp+0x10]; the loop body now = game (sum before Find, 63->26); tried: ALIGN-free driver, named CVec2 copy, local order, CVec2 in an inline helper, caller reaching it via an inline wrapper (no change); suspect: the caller 0xF8590 (and esp,-16) is treated as aligning for it in ours but not in the game; best score 26)
float MeasureFontText(const wchar_t *text)
{
    CFont *font = g_font;
    const CFontGlyph *g = font->Find(' ');
    float kern = -0.2f * g->advance;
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

// DrawTextSpriteCb (0xF8B90) and its strip builder (0xF86A0): the red gradient titles (DRIVER DETAILS, ...)
// in the title font g_graphicsManager+0x14. Like FeTextDrawA (render_004.cpp), the glyphs go into the 2D
// library's scratch strip (g_2dCorners / g_2dUVs): 4 points per glyph, joined by 2 degenerate points.
#include "cg1/twod.h"
#include "frontend/feicons.h"

extern CFont *g_fontTitle;              // 0x004D6184 (g_graphicsManager+0x14)
extern float g_textShadowScale;         // 0x00572528 (0.0 in the image)
extern float g_textGlowShiftX;          // 0x0057254C
extern float g_textGlowShiftY;          // 0x00572530
extern CVec4 g_titleGradient[6];        // 0x004090C0: three passes of (top, bottom)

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

// FUNCTION: 0x000f86a0 BuildTextSpriteStrip (NONMATCHING w60c 410 unchanged (insns 311 of 324), analysis only: both builds strength-reduce eight pointers (pts / uvs at +1 / +2 / +3 and -1, the +0 pair in ESI / EDI) but the game keeps `count` in [ebp-4] and uvs[-1] in the dead param slot [ebp+8] where ours has them the other way round, and the four write pointers are ESI = pts+0, EDI = uvs+0, ECX = pts+1, EDX = uvs+1 in the game (ours ECX / ESI / EDX / EDI): a pure home permutation, the 13 missing insns are the game's per-IV `add` rows between the copies; w51b no change (410; same loop as BuildFeTextStrip 0xF7710, whose store/IV variants gave nothing: see its note; the game re-reads tail and font from [ebp+8]/[ebp+0xc] and holds neither in a register across the first glyph lookup, ours keeps tail in ESI); esc453 814 -> 415: CVec2-operator form as BuildFeTextStrip
// (render_004) 814 -> 492, CONV_STACK(tail/font) (the game reads both from [ebp+8]/[ebp+0xc]; ours had font in
// EDX) -> 415 (DrawTextSpriteCb 706 -> 699 with it); left: the shear product is evaluated size.x/size.y*uScale
// (game uScale/size.y*size.x; the compiler picks the order whichever way it is written), IV registers and
// copy-out scheduling; was an MVP draft from the disassembly, mvploop10; esc525 415 -> 410: `shear = uScale;
// shear /= size.y; shear *= size.x;` gives the game's operand order (one expression is reassociated); left: tail
// and font are re-read from [ebp+8]/[ebp+0xc] in the game, ours keeps tail in ESI)
// spr=EAX, tail and font on the stack. Returns the number of strip points.
int BuildTextSpriteStrip(CTextSprite *spr, STextSpriteTail *tail, CFont *font)
{
    // esc453: CVec2-operator form as BuildFeTextStrip (render_004): ts copy, scale = size * ts, pos copy updated
    // in place, off/tl/ext/br temporaries, the corner and uv pairs as named CVec2s
    CONV_STACK(tail);
    CONV_STACK(font);
    const wchar_t *text = tail->text;
    const CFontGlyph *g = font->Find(*text);
    float shear = tail->uScale;
    shear /= spr->size.y;
    shear *= spr->size.x;
    float baseline = *(float *)((char *)font + 0x10) * spr->size.y + spr->pos.y;
    shear = shear * 0.2f;
    CVec2 ts = font->texSize;
    CVec2 scale = spr->size * ts;
    float w = tail->shrink * tail->uScale * scale.x;
    CVec2 pos = spr->pos;
    pos.x -= g->offset.x * w;
    float kern = font->Find(' ')->advance * w * -0.2f;
    CVec2 *pts = g_2dCorners;
    CVec2 *uvs = g_2dUVs;
    int count = 0;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if ((unsigned int)count > 0x1F7)    // unsigned here (ja), signed in the join test
                return count;
            CVec2 off = g->offset * CVec2(w, scale.y);
            CVec2 tl = off + CVec2(pos.x, pos.y);
            CVec2 ext = CVec2(w, scale.y) * g->uvSize;
            CVec2 br = ext + tl;
            float sBot = (baseline - br.y) * shear;
            float sTop = (baseline - tl.y) * shear;
            CVec2 c1(br.x + sTop, tl.y);
            CVec2 c2(tl.x + sBot, br.y);
            tl.x += sTop;
            br.x += sBot;
            CVec2 uv0 = g->uv;
            CVec2 uv1 = g->uvSize + uv0;
            CVec2 u1(uv1.x, uv0.y);
            CVec2 u2(uv0.x, uv1.y);
            if (count > 0) {
                pts[count] = pts[count - 1];
                uvs[count] = uvs[count - 1];
                pts[count + 1] = tl;
                uvs[count + 1] = uv0;
                count += 2;
            }
            pts[count + 0] = tl;
            uvs[count + 0] = uv0;
            pts[count + 1] = c1;
            uvs[count + 1] = u1;
            pts[count + 2] = c2;
            uvs[count + 2] = u2;
            pts[count + 3] = br;
            uvs[count + 3] = uv1;
            count += 4;
        }
        text++;
        if (!*text)
            return count;
        pos.x = g->advance * w + pos.x + kern;
        g = font->Find(*text);
    }
}

// The point mirrored through the origin (inlined; the game subtracts each coordinate from 0).
static inline CVec2 Opposite(const CVec2 &v)
{
    CVec2 r;
    r.x = 0.0f - v.x;
    r.y = 0.0f - v.y;
    return r;
}

// FUNCTION: 0x000f8b90 DrawTextSpriteCb (NONMATCHING h8p 389 -> 296: the four shadow offsets built in place (offs[0] =
// size * k through the operator's temporary, offs[2] / offs[3] = the opposites of offs[0] / offs[1], then the two edge
// steps), b set before `a = b` in the glow arm, the Lerp parameters written in the calls. Left: frame 0x114 vs 0x134, the
// span / invW / y0 block's XMM order (the game loads size.y first), c1 in XMM1. 1,500 climbed forms.
// Older notes: w60c 504 -> 378 (insns 299 -> 304 of 308): the third arm is `else if (pass == 2)` (the game compares eax with 2: VC does not drop the test for a `pass < 3` loop; the explicit test also turns a / b into the game's memory phi through [esp+0x10..0x1c] instead of XMM registers, 504 -> 462), the uv pointer is `q + 508` (kTextStripPoints, as FeTextDrawA: the game folds g_2dUVs - g_2dCorners into `lea ecx,[ebx+0xfe0]`, ours computed sub/sar/shl at run time, 462 -> 400; font now in ESI as the game), each arm sets c0 / c1 before a / b (the game loads the two gradient rows before the scalar stores, 400 -> 378); tried, no gain: a / b / c0 / c1 / cols hoisted to function level (504 = same code), CVec2 ab[2] array (460-482), tex read before the BuildTextSpriteStrip call (512), `CVec2 sh = CVec2(w, h) * k` for (kx, ky) (the game does copy it through a [esp+0x18] CVec2 temp and a slot, but the rest of the offs block then schedules 404-411), `a.Set(glowX, glowY)` in arm 2 (385), offs / black in a block scope (frame stays 0x144), declaration order of a/b and c0/c1 (no change); left: the frame (ours 0x144, the game 0x114: the game's offs[4] / black slots 0x50 / 0x70 are the two Lerp result temps' slots later, ours keep offs at 0xD8 and the temps at 0x100 / 0x30), a / b at [esp+0x28] / [esp+0x18] (the game [esp+0x18] / [esp+0x10], bounce temp shared with a), the early zero in XMM4 and the offs block rows; older: w50i tried: the strip origin `d * t + a` as an expression temporary through a const CVec2 & wrapper (computed at the call, after the ty / Lerp rows): 586, reverted; w49u 508 -> 504: a/b set per arm with CVec2::Set, d = b - a, the colour products after d (the game multiplies c0/c1 after the a/b scaling and d); the game keeps a and b in memory slots through the arms (scalar stores to [esp+0x18/0x1c/0x10/0x14], b written back after b.x *= w), ours keeps b in XMM and has 299 insns vs 308. MVP draft from the disassembly (mvploop10); the function runs to 0xF916A:
// tu_split's render_006 0xF8F30-0xF9170 is its tail; w28a 689 -> 508: black = _mm_setzero_ps, the per-vertex colours
// are the header Lerp (game: inline asm copy, pa/pb spilled), c0/c1 loaded per pass arm then multiplied in place by
// the sprite colour, strip walk `q = corners + count + 2; do { q -= 6; .. } while (q > corners)`, origin = d * t + a
// with the CVec2 operators, cols[0]/[2] = Lerp then cols[1]/[3].v copies; tried worse: {top, top, low, low} aggregate
// init 605, chained cols[1] = cols[0] = Lerp 582, a/b/c0/c1 hoisted out of the pass loop 621, d = b - a 514; left: the
// game keeps a/b in memory slots (scalar stores in arms 0/1), d through a CVec2 temp, the Lerp result as a separate
// temp dword-copied into cols[0]/[2], a larger frame in ours)
// Four black copies at small offsets (scaled by g_textShadowScale), then three gradient passes per glyph,
// last glyph first: a vertical gradient (g_titleGradient), shifted along x by a - (b - a) * t; the third
// pass is additive (Set2DMode(2)).
void DrawTextSpriteCb(CTextSprite *spr, void *ctx)
{
    STextSpriteTail *tail = (STextSpriteTail *)ctx;
    CFont *font = g_fontTitle;
    float w = spr->size.x * tail->uScale;
    float h = spr->size.y;
    CVec4 black;
    black.v = _mm_setzero_ps();
    int count = BuildTextSpriteStrip(spr, tail, font);
    C2DTexture *tex = (C2DTexture *)font->texture;
    float k = g_textShadowScale;
    CVec2 offs[4];
    offs[0] = CVec2(w, h) * k;
    float slant = k * -0.2f * w;
    offs[1].x = slant - offs[0].x;
    offs[1].y = offs[0].y;
    offs[0].x += slant;
    offs[2] = Opposite(offs[0]);
    offs[3] = Opposite(offs[1]);
    float edge = w * -0.005f;
    offs[1].x = edge + offs[1].x;
    offs[2].x = edge + offs[1].x;
    Set2DTexture(tex);
    black.w = spr->colour.w;
    for (int i = 0; i < 4; i++)
        Draw2DTexturedStrip(&black, &offs[i], g_2dCorners, count, g_2dUVs);

    float span = g_2dCorners[count - 4].x - g_2dCorners[0].x;
    float invW = 0.990099f / span;
    float x0 = g_2dCorners[0].x - span * 0.005f;
    float y0 = spr->pos.y - spr->size.y * 0.005f;
    float invH = 0.990099f / spr->size.y;
    for (int pass = 0; pass < 3; pass++) {
        CVec2 b, a;
        CVec4 c0, c1;
        if (pass == 0) {
            c0.v = g_titleGradient[0].v;
            c1.v = g_titleGradient[1].v;
            a.Set(-0.005f, 0.0f);
            b.Set(-0.05f, 0.0f);
        } else if (pass == 1) {
            c0.v = g_titleGradient[2].v;
            c1.v = g_titleGradient[3].v;
            a.Set(0.0f, 0.0f);
            b.Set(0.0f, 0.0f);
        } else if (pass == 2) {
            c0.v = g_titleGradient[4].v;
            c1.v = g_titleGradient[5].v;
            Set2DMode(2);
            b.Set(g_textGlowShiftX, g_textGlowShiftY);
            a = b;
        }
        a.x *= w; a.y *= h;
        b.x *= w; b.y *= h;
        CVec2 d = b - a;
        c0.v = _mm_mul_ps(c0.v, spr->colour.v);
        c1.v = _mm_mul_ps(c1.v, spr->colour.v);
        CVec2 *q = g_2dCorners + count + 2;
        do {
            q -= 6;
            float t = (q[0].x - x0) * invW;
            CVec2 origin;
            origin = d * t + a;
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
