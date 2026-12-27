// PC port partial override of src/frontend/widgets/crashtallysprites.cpp (docs/research/pc-port.md "Port build": a partial
// override includes the src/ TU through PORT_ORIGINAL_TU and replaces single functions).
//
// DrawTallySprite 0xB6F90: the game formats the tally row's points into `UTF16 buf[4]`, but the points are 5000 /
// 10000 / 20000 (FeTallyPoints 0xB6E30), up to 6 UTF16 with the terminator. On the Xbox the overrun lands in the
// alignment padding of the function's `and esp,-16` frame (buf is at [esp+0xbc] of a 0xC4 frame), so it went
// unnoticed; the port's /GS check aborted at Crash mode's damage tally. Here the buffer is 12 UTF16; the rest is the
// src/ body as it is.
//
// The original is renamed with a function-like macro: `DrawTallySprite(` (its definition and fetally.h's declaration)
// becomes DrawTallySprite_Xbox, while CFeTallySprite::Setup's `draw = DrawTallySprite` (no parenthesis) keeps the name
// and so takes the body below. The parenthesised declarator is not a macro call.
struct CFeSpriteDef;
void (DrawTallySprite)(CFeSpriteDef *spr, void *ctx);
#define DrawTallySprite(spr, ctx) DrawTallySprite_Xbox(spr, ctx)
#include PORT_ORIGINAL_TU
#include "render/graphicsmgr.h"
#undef DrawTallySprite

void (DrawTallySprite)(CFeSpriteDef *spr, void *ctx)
{
    const STallyFx *fx = (const STallyFx *)ctx;
    float t = fx->t;
    unsigned char bits = fx->bits;
    bool ringOn = (fx->ring & 1) != 0;
    bool glowOn = false;
    bool textOn = false;
    CVec2 half(spr->size.x * 0.5f, spr->size.y * 0.5f);
    CVec2 ctr = half;
    CVec2 sc = half;
    CVec4 col1;
    col1 = spr->colour;
    CVec2 ringSz = half;
    CVec4 col2;
    col2 = spr->colour;
    CVec2 glowSz = half;
    CVec4 col3;
    col3 = spr->colour;
    CVec2 off = half;
    float lit = 1.0f;

    if ((bits & 1) && t < 0.5f) {
        float u = t * 2.0f;
        glowSz.x = glowSz.x * (u + 1.0f);
        glowSz.y = glowSz.y * (u + 1.0f);
        col3.w = (1.0f - u) * col3.w;
        glowOn = true;
    }
    float sx = sc.x;
    if ((bits & 2) && t < 0.75f) {
        float q = 1.0f - t * 1.3333334f;
        q = q * q;
        sx = sc.x * Cos(q * q * krTallyShakeRate);
    }
    float sy;
    if ((bits & 4) && t < 0.6f) {
        float d = 1.0f - t * 1.6666666f;
        float w = Cos(d * 9.424778f) * d * d * 0.8f + 1.0f;
        sx = sx * w;
        sy = sc.y * w;
        if (t < 0.2f)
            col1.w = t * 5.0f * col1.w;
    } else {
        sy = sc.y;
    }
    if ((bits & 8) && t < 0.5f) {
        float m = t * 4.0f - 1.0f;
        float k = (1.0f - m * m) * (1.0f - m * m) * 0.5f + 1.0f;
        sx = k * sx;
        sy = sy * k;
    }
    if ((bits & 0x10) && fx->number != 0 && t < 1.0f) {
        float t2 = t * t;
        float lit2 = 1.0f - t2;
        float y = (t2 * (0.3f - 1.3f) - 0.3f) * spr->size.y + off.y;   // folded 0xBF7FFFFF at 0x3B1FB0, not -1.0f
        textOn = true;
        lit = lit2;
        off.y = y;
    }
    if ((bits & 0x20) && t < 0.4f) {
        float t25 = t * 2.5f;
        float k = 4.0f - t25 * 3.0f;
        ringSz.x = ringSz.x * k;
        ringSz.y = ringSz.y * k;
        if (t < 0.3f)
            col2.w = t * 3.3333333f * col2.w;
    }
    if (bits & 0x40) {
        if (t < 1.0f) {
            float k = 1.0f - t;
            col2.w = col2.w * k;
            col1.w = col1.w * k;
        } else {
            ringOn = false;
            col1.w = 0.0f;
        }
    }

    CTexture *tex = fx->texture;
    SDrawRect rc;
    rc.lo = ctr - CVec2(sx, sy);
    rc.hi = ctr + CVec2(sx, sy);
    SDrawRect uv;
    uv.lo.x = 0.0f;
    uv.lo.y = 0.0f;
    uv.hi.x = 1.0f;
    uv.hi.y = 1.0f;
    Set2DTexture(tex);
    if (col1.w > 0.0f)
        Draw2DRects((const C2DColour *)&col1, &spr->pos, &rc.lo, 1, &uv.lo);
    if (glowOn) {
        rc.lo = ctr - glowSz;
        rc.hi = ctr + glowSz;
        Set2DMode(1);
        Draw2DRects((const C2DColour *)&col3, &spr->pos, &rc.lo, 1, &uv.lo);
        Set2DMode(0);
    }
    if (ringOn) {
        CTexture *strike = g_hudTextures->Find("HUD_Strikeout");
        rc.lo = ctr - ringSz;
        rc.hi = ctr + ringSz;
        Set2DTexture(strike);
        Draw2DRects((const C2DColour *)&col2, &spr->pos, &rc.lo, 1, &uv.lo);
    }
    if (!textOn)
        return;

    CVec2 *cp = g_2dCorners;
    CVec2 *up = g_2dUVs;
    UTF16 buf[12];                      // PORT: the game's buf[4] (see the top of the file)
    int number = fx->number;
    if (number == -1) {
        buf[0] = '1';
        buf[1] = '/';
        buf[2] = '2';
        buf[3] = 0;
    } else {
        TallyDigits(buf, number);
    }
    const SFontView *font = (const SFontView *)g_graphicsManager.m_font;
    CVec2 ts = font->texSize;
    CVec2 gl = ts * spr->size;
    gl = gl * 0.7f;
    float pen = 0.0f;
    int n = 0;
    const UTF16 *p = buf;
    unsigned c = buf[0];
    const SFontGlyph *g = font->Find((unsigned short)c);
    for (;;) {
        if (!(g->uv.x < 0.0f)) {
            CVec2 a = g->offset * gl;
            CVec2 pos(a.x + pen, a.y);
            *cp++ = pos;
            *up++ = g->uv;
            CVec2 b = g->uvSize * gl;
            *cp++ = b + pos;
            CVec2 uv1(g->uv.x + g->uvSize.x, g->uvSize.y + g->uv.y);
            *up++ = uv1;
            n++;
        }
        p++;
        c = *p;
        if (c == 0)
            break;
        pen = g->advance * gl.x + pen;
        g = font->Find((unsigned short)c);
    }
    float mid = (cp[-1].x + g_2dCorners[0].x) * 0.5f;
    float h35 = spr->size.y * 0.35f;
    float ox = off.x + spr->pos.x;
    float oy = spr->pos.y + off.y;
    off = CVec2(ox - mid, oy - h35);
    CVec4 &mainCol = col1;
    mainCol = spr->colour;
    mainCol.w = spr->colour.w * lit;
    CVec4 &shadow = col3;
    shadow.v = _mm_setzero_ps();
    shadow.w = mainCol.w * lit;
    ringSz = CVec2(spr->size.x * krRowShadowScale, spr->size.y * krRowShadowScale);
    Set2DTexture(((const SFontView *)g_graphicsManager.m_font)->texture);
    for (int i = 0; i < 4; i++) {
        CVec2 at(ringSz.x + off.x, ringSz.y + off.y);
        Draw2DRects((const C2DColour *)&shadow, &at, g_2dCorners, n, g_2dUVs);
        if (i & 1)
            ringSz.x = 0.0f - ringSz.x;
        else
            ringSz.y = 0.0f - ringSz.y;
    }
    Draw2DRects((const C2DColour *)&mainCol, &off, g_2dCorners, n, g_2dUVs);
}
