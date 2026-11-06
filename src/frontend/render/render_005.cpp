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

// The text tail at sprite +0x20 (the draw callback's ctx).
struct STextSpriteTail
{
    const wchar_t *text;                // +0x00
    float          uScale;              // +0x04
    float          shrink;              // +0x08
};

// FUNCTION: 0x000f86a0 BuildTextSpriteStrip (NONMATCHING esc453 814 -> 415: CVec2-operator form as BuildFeTextStrip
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

// FUNCTION: 0x000f8b90 DrawTextSpriteCb (NONMATCHING MVP draft from the disassembly (mvploop10); the function runs to 0xF916A:
// tu_split's render_006 0xF8F30-0xF9170 is its tail)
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
    black.x = 0.0f; black.y = 0.0f; black.z = 0.0f; black.w = 0.0f;
    int count = BuildTextSpriteStrip(spr, tail, font);
    C2DTexture *tex = (C2DTexture *)font->texture;
    float k = g_textShadowScale;
    float kx = w * k, ky = h * k;
    float slant = k * -0.2f * w;
    float left = slant - kx;
    CVec2 offs[4];
    offs[0] = CVec2(kx + slant, ky);
    offs[1] = CVec2(w * -0.005f + left, ky);
    offs[2] = CVec2(w * -0.005f + (w * -0.005f + left), 0.0f - ky);
    offs[3] = CVec2(0.0f - left, 0.0f - ky);
    Set2DTexture(tex);
    black.w = spr->colour.w;
    for (int i = 0; i < 4; i++)
        Draw2DTexturedStrip(&black, &offs[i], g_2dCorners, count, g_2dUVs);

    float y0 = spr->pos.y - spr->size.y * 0.005f;
    float invH = 0.990099f / spr->size.y;
    float span = g_2dCorners[count - 4].x - g_2dCorners[0].x;
    float x0 = g_2dCorners[0].x - span * 0.005f;
    float invW = 0.990099f / span;
    for (int pass = 0; pass < 3; pass++) {
        CVec2 a, b;
        if (pass == 0) {
            a = CVec2(-0.005f, 0.0f);
            b = CVec2(-0.05f, 0.0f);
        } else if (pass == 1) {
            a = CVec2(0.0f, 0.0f);
            b = CVec2(0.0f, 0.0f);
        } else {
            Set2DMode(2);
            a = CVec2(g_textGlowShiftX, g_textGlowShiftY);
            b = a;
        }
        const CVec4 &top = g_titleGradient[pass * 2];
        const CVec4 &bot = g_titleGradient[pass * 2 + 1];
        CVec4 c0, c1;
        c0.x = top.x * spr->colour.x; c0.y = top.y * spr->colour.y;
        c0.z = top.z * spr->colour.z; c0.w = top.w * spr->colour.w;
        c1.x = bot.x * spr->colour.x; c1.y = bot.y * spr->colour.y;
        c1.z = bot.z * spr->colour.z; c1.w = bot.w * spr->colour.w;
        a.x *= w; a.y *= h;
        b.x *= w; b.y *= h;
        CVec2 d(b.x - a.x, b.y - a.y);
        for (CVec2 *q = g_2dCorners + count - 4; ; q -= 6) {
            float t = (q[0].x - x0) * invW;
            CVec2 origin(d.x * t + a.x, d.y * t + a.y);
            CVec4 cols[4];
            float ty = (q[0].y - y0) * invH;
            cols[0].x = (c1.x - c0.x) * ty + c0.x; cols[0].y = (c1.y - c0.y) * ty + c0.y;
            cols[0].z = (c1.z - c0.z) * ty + c0.z; cols[0].w = (c1.w - c0.w) * ty + c0.w;
            ty = (q[2].y - y0) * invH;
            cols[2].x = (c1.x - c0.x) * ty + c0.x; cols[2].y = (c1.y - c0.y) * ty + c0.y;
            cols[2].z = (c1.z - c0.z) * ty + c0.z; cols[2].w = (c1.w - c0.w) * ty + c0.w;
            cols[1] = cols[0];
            cols[3] = cols[2];
            Draw2DColouredVerts(&origin, q, 4, q + (g_2dUVs - g_2dCorners), cols);
            if (q <= g_2dCorners)
                break;
        }
    }
    Set2DMode(0);
}
