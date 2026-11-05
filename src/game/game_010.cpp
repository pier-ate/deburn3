// HUD popup text sprites (config/tu_split.csv, 0x5AA60-0x5E8C0; provisional TU). Only
// CHudSprite::SetPromptText is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/hudwidget.h"
#include "core/vec2.h"
#include "core/conv.h"
#include "core/vec4.h"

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

// FUNCTION: 0x0005aa60 ?SetPromptText@CHudSprite@@QAEXPAUCFont@@PBGPBUCVec2@@2PBUCVec4@@HHHMHM@Z
// (head stores written in the view's field-declaration order)
// Sets up a text sprite from a string: positions it by its pivot, shrinks it to fit maxWidth and
// picks the draw callback by `type` (this=EDI, font=EAX, text=ECX, the rest on the stack).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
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
extern CVec4 g_colourWhite;             // 0x003FFB40 (1, 1, 1, 1)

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
extern CVec4 g_strikeColours[2];        // 0x003FFA60 (placeholder; colour pair of prompt type 5)
extern float g_strikeSlide[2];          // 0x0054FE0C (placeholder)
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// FUNCTION: 0x0005c380 StrikeSpriteDraw (NONMATCHING esc451: 615 -> 430, frame now 0x154 as the game: the LerpCall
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
    CVec4 cols[2];
    switch (view->m_10) {
    case 5:
        cols[0].v = g_strikeColours[0].v;
        cols[1].v = g_strikeColours[1].v;
        break;
    case 4:
        cols[0].v = g_hudManager.colourMid.v;
        cols[1].v = g_hudManager.colourLo.v;
        break;
    case 0:
        cols[0].v = g_colourWhite.v;
        cols[1].v = cols[0].v;
        break;
    }
    cols[0] = LerpCall(cols[0], g_colourWhite, (float)view->m_12 * 0.003921569f) * spr->colour;
    cols[1] = LerpCall(cols[1], g_colourWhite, (float)view->m_12 * 0.003921569f) * spr->colour;

    float ey = spr->size.y * 0.036f;
    float ex = spr->size.x * (view->scale * 0.036f);
    CVec2 e2 = CVec2(ex, ey) * 2.77777791f; // 0x4031C71D at 0x3B1FD0 (esc208: 2.7777777f is 0x4031C71C)
    float ex2 = e2.x;
    float ey2 = e2.y;
    float shear = spr->size.x / spr->size.y * ey * view->scale * -0.4f;
    float sa = shear - ex;
    float sb = ex + shear;
    CVec2 s1(sa, ey);
    CVec2 s2(sb, ey);
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * 0.5f;

    C2DTexture *tex = ((CPromptFont *)view->font)->texture;
    if (tex != g_2dTexture) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (tex->palette)
            D3DDevice_SetPalette(0, tex->palette);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }

    CRandom rng;
    rng.a = -0x75bcd16;
    rng.b = 0x75bcd15;
    CVec2 *quad = g_2dCorners;
    int remaining = count;
    do {
        float r = (float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f - (view->m_0c + view->m_0c);
        float fade = ClampF(r, 0.0f, 1.0f);
        if (fade < 1.0f) {
            float t = ClampF((quad[3].x + quad[0].x) * inv, 0.0f, 1.0f);
            CVec4 col = Lerp(cols[0], cols[1], t);
            CVec4 shadowA;
            shadowA.v = halfBlack.v;
            CVec4 shadowB;
            shadowB.v = black.v;
            CVec2 pos = spr->pos;
            if (fade > 0.0f) {
                float f = 1.0f - fade * fade;
                col.w *= f;
                shadowA.w *= f;
                pos.y = (fade * fade * g_strikeSlide[0] + fade * g_strikeSlide[1]) * spr->size.y + pos.y;
                shadowB.w = shadowA.w * f;
            }
            const CVec2 *uvs = quad + 508;
            CVec2 o0 = e2 + pos;
            Draw2DTexturedStrip(&shadowA, &o0, quad, 4, uvs);
            CVec2 o1 = pos + s1;
            Draw2DTexturedStrip(&shadowB, &o1, quad, 4, uvs);
            CVec2 o2 = pos + s2;
            Draw2DTexturedStrip(&shadowB, &o2, quad, 4, uvs);
            CVec2 o3 = pos - s1;
            Draw2DTexturedStrip(&shadowB, &o3, quad, 4, uvs);
            CVec2 o4 = pos - s2;
            Draw2DTexturedStrip(&shadowB, &o4, quad, 4, uvs);
            Draw2DTexturedStrip(&col, &pos, quad, 4, uvs);
        }
        remaining -= 6;
        quad += 6;
    } while (remaining > 0);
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
extern CVec4 g_promptPalette[3][4];     // 0x003FFA80 (placeholder; three styles of four colour stops)

// Colour stop `t` (0..1) of a four-stop gradient: A->B up to 0.48, B->C up to 0.51, C->D after.
static __forceinline CVec4 GradientAt(const CVec4 *stop, float t)
{
    if (t < 0.48f)
        return LerpDirect(stop[0], stop[1], t * 2.0833335f);
    if (t < 0.51f)
        return LerpDirect(stop[1], stop[2], (t - 0.48f) * 33.333332f);
    return LerpDirect(stop[2], stop[3], (t - 0.51f) * 2.0408163f);
}

// FUNCTION: 0x0005ca10 DrawGradientQuads (NONMATCHING first build only, not compared line by line; the original is a 0xFFC-byte function with a 0x454 frame that builds the clipped strips through shared tails (0x5DC3A/0x5DC48/0x5DC55) and inlined Lerps; this is a straight-line rewrite of the same behaviour; tried: one build only)
// Draw a run of quads (corner pairs, six corners apiece) whose colour follows a four-stop gradient
// along an axis (dir=EAX, span=ECX, uvs=EDX, the rest on the stack); a quad that crosses the stops at
// 0.48 or 0.51 is cut into up to four strips, each pair of points with its own colour.
void DrawGradientQuads(const CVec2 *dir, const CVec2 *span, const CVec2 *uvs, const CVec4 *base,
                       const CVec2 *origin, const CVec2 *corners, int count, int style, float fade)
{
    float inv = 1.0f / (span->y * dir->x - span->x * dir->y);
    CVec2 axis(inv * (0.0f - dir->y), dir->x * inv);
    const CVec4 *src = g_promptPalette[0];
    if (style == 1)
        src = g_promptPalette[0];
    else if (style == 2)
        src = g_promptPalette[1];
    else if (style == 3)
        src = g_promptPalette[2];
    CVec4 stop[4];
    for (int i = 0; i < 4; i++)
        stop[i] = LerpDirect(src[i], g_colourWhite, fade) * *base;
    if (count < 4)
        return;
    int n = (count + 2) / 6;
    for (int q = 0; q < n; q++, corners += 6, uvs += 6) {
        float t0 = corners[0].y * axis.y + corners[0].x * axis.x;
        if (t0 <= 0.0f)
            t0 = 0.0f;
        float t1 = corners[2].y * axis.y + corners[2].x * axis.x;
        if (t1 >= 1.0f)
            t1 = 1.0f;
        // Draw2DColouredVerts takes one colour per point (DrawBoostGlow 0x4B4D0 passes 4 points and 4
        // colours), so both points of a pair get the pair's colour (mvploop44: with one colour per pair
        // the lower half of "GO" read past the stops and came out green).
        CVec2 pts[10], tex[10];
        CVec4 cols[10];
        int pairs = 0;
        pts[0] = corners[0]; pts[1] = corners[1];
        tex[0] = uvs[0]; tex[1] = uvs[1];
        cols[0] = GradientAt(stop, t0);
        cols[1] = cols[0];
        pairs++;
        static const float cuts[2] = { 0.48f, 0.51f };
        for (int k = 0; k < 2; k++) {
            if (t0 < cuts[k] && cuts[k] <= t1) {
                float f = (cuts[k] - t0) / (t1 - t0);
                pts[pairs * 2] = corners[0] + (corners[2] - corners[0]) * f;
                pts[pairs * 2 + 1] = corners[1] + (corners[3] - corners[1]) * f;
                tex[pairs * 2] = uvs[0] + (uvs[2] - uvs[0]) * f;
                tex[pairs * 2 + 1] = uvs[1] + (uvs[3] - uvs[1]) * f;
                cols[pairs * 2] = stop[k + 1];
                cols[pairs * 2 + 1] = stop[k + 1];
                pairs++;
            }
        }
        pts[pairs * 2] = corners[2]; pts[pairs * 2 + 1] = corners[3];
        tex[pairs * 2] = uvs[2]; tex[pairs * 2 + 1] = uvs[3];
        cols[pairs * 2] = GradientAt(stop, t1);
        cols[pairs * 2 + 1] = cols[pairs * 2];
        pairs++;
        Draw2DColouredVerts(origin, pts, pairs * 2, tex, cols);
    }
}

// FUNCTION: 0x0005dd40 ?DrawFadeQuads@@YAXPBUCVec4@@PBUCVec2@@100111HM@Z (NONMATCHING esc420 196 -> 194: dir->x in a local `dx` (the game loads it first and keeps it in XMM2 for axis.y; ours re-read [eax]); still left: the game loads span->x before dir->y (`span->x * dir->y` vs `dir->y * span->x`: same), stores axis.y before axis.x, frame 0xA4 vs 0x94.right shape, register params (dir=EAX, span=ECX) and frame size 0x94 vs 0xA4: the game keeps the loop Lerp result in its own slot [esp+0xA0] and the prologue/loop colours in different slots, and schedules the det loads differently; tried: LerpDirect hand-asm, driver caller with a CVec4, declaration order, unsigned do/while, named tint locals; esc101: span declared before dir, as the game's 3 call sites set up dir=EAX before span=ECX (tools/argorder.py), 217->196)
// Draw a run of quads whose colour fades along an axis: each group of corners takes the colour
// between `to` and `from` (both tinted by `base`, then faded towards white by `fade`) given by
// where the quad's mid-point falls along the axis (dir, span; axisA=EAX, axisB=ECX, the rest on
// the stack).
void DrawFadeQuads(const CVec4 *base, const CVec2 *span, const CVec2 *dir, const CVec4 *from,
                   const CVec4 *to, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs,
                   int count, float fade)
{
    float dx = dir->x;
    float inv = 1.0f / (span->y * dx - span->x * dir->y);
    CVec2 axis(inv * (0.0f - dir->y), dx * inv);
    CVec4 colourFrom = LerpDirect(*from, g_colourWhite, fade) * *base;
    CVec4 colourTo = LerpDirect(*to, g_colourWhite, fade) * *base;
    if (count >= 4) {
        const CVec2 *quad = corners;
        // one pass per glyph quad: the strip has 6 vertices per quad less the last join's 2 (count = 6q - 2;
        // 0x5DE35 `mul 0xAAAAAAAB; shr edx,2` is /6). The draft's /3 drew q more quads from stale
        // g_2dCorners past the strip: the yellow scribble under the CRASHED! bar (mvploop80).
        unsigned n = (unsigned)(count + 2) / 6;
        do {
            CVec2 sum = quad[0] + quad[3];
            CVec2 mid = sum * 0.5f;
            float s = ClampF(mid.y * axis.y + mid.x * axis.x, 0.0f, 1.0f);
            CVec4 colour = LerpDirect(colourFrom, colourTo, s);
            Draw2DTexturedStrip(&colour, origin, quad, 4, uvs);
            quad += 6;
            uvs += 6;
        } while (--n != 0);
    }
}

// FUNCTION: 0x0005dfd0 MeasurePromptText (NONMATCHING esc467: the game builds kScale (0x7547B4) and kOffset
// (0x7547A4) at run time under guard bits 1/2 of 0x75481C (a dynamic-initialised function static); a 4-float
// struct with a constructor reproduces the guards but cost SetPromptText 0x5AA60 its MATCH (score 18, convention
// of this function changed) for 1166 -> 1149, so reverted; first build only: the game keeps an EBP frame without `and esp` and builds every quad coordinate through CVec2 operator temporaries (store to stack, reload as ints), scale in EAX, loop pointers spilled to [ebp-N]; ours is plain float code with `and esp,-8`, pointers in registers, a hoisted constant per use; tried: one build only)
// Lays the text out as a triangle strip of glyph quads into g_2dCorners / g_2dUVs (scale=EAX, view on
// the stack) and returns the number of vertices. A backslash plus a digit selects a smaller size,
// glyphs with uv.x < 0 only advance the pen, and the quads are sheared by `scale`.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    static float kScale[4] = { 0.5f, 0.625f, 0.8f, 1.0f };
    static float kOffset[4] = { -0.175f, -0.175f, 0.0f, 0.0f };

    CPromptFont *font = (CPromptFont *)view->font;
    const unsigned short *text = (const unsigned short *)view->text;
    font->Find(*text);
    float sy = scale->y;
    float spread = scale->x / sy * view->scale * 0.4f;
    CVec2 *corners = g_2dCorners;
    CVec2 *uvs = g_2dUVs;
    int n = 0;
    float spaceAdv = font->Find(0x20)->advance * -0.2f;
    float ySize = font->texSize.y * sy;
    float xSize = view->tableValue * scale->x * font->texSize.x * view->scale;
    int idx = 3;
    if (*text == 0x5c && view->m_13 == 0) {
        idx = text[1] - 0x31;
        text += 2;
    }
    float w = kScale[idx] * xSize;
    float h = ySize * kScale[idx];
    float yb = ((1.0f - kScale[idx]) * font->baseline + kOffset[idx]) * sy;
    const CPromptGlyph *g = font->Find(*text);
    float pen = 0.0f - g->offset.x * w;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            float x0 = g->offset.x * w + pen;
            float y0 = g->offset.y * h + yb;
            float x1 = w * g->uvSize.x + x0;
            float y1 = g->uvSize.y * h + y0;
            float s1 = (sy * 0.5f - y1) * spread;
            float s0 = (sy * 0.5f - y0) * spread;
            float u = g->uv.x, v = g->uv.y;
            float uw = g->uvSize.x, vh = g->uvSize.y;
            if (n > 0) {
                corners[n] = corners[n - 1];
                uvs[n] = uvs[n - 1];
                corners[n + 1] = CVec2(x0 + s0, y0);
                uvs[n + 1] = CVec2(u, v);
                n += 2;
            }
            corners[n] = CVec2(x0 + s0, y0);
            uvs[n] = CVec2(u, v);
            corners[n + 1] = CVec2(x1 + s0, y0);
            uvs[n + 1] = CVec2(u + uw, v);
            corners[n + 2] = CVec2(x0 + s1, y1);
            uvs[n + 2] = CVec2(u, v + vh);
            corners[n + 3] = CVec2(x1 + s1, y1);
            uvs[n + 3] = CVec2(u + uw, v + vh);
            n += 4;
        }
        const unsigned short *next = text + 1;
        if (*next == 0)
            return n;
        float adv = g->advance + spaceAdv;
        if (g->uv.x < 0.0f && text[2] == 0x5c)
            adv *= 0.5f;
        pen = w * adv + pen;
        if (*next == 0x5c && view->m_13 == 0) {
            idx = text[2] - 0x31;
            w = kScale[idx] * xSize;
            h = ySize * kScale[idx];
            yb = ((1.0f - kScale[idx]) * font->baseline + kOffset[idx]) * sy;
            next += 2;
        }
        text = next;
        g = font->Find(*text);
        if (n > 0x1f6)
            return n;
    }
}

// MVP draft (mvploop44): the prompt text sprites of types 0/1 (race messages, HUD prompts)
CVec4 SinCosVec(float angle);           // 0x00048680 (render/C_vt_003AB368.cpp): (sin, cos, -, -)

// FUNCTION: 0x0005ac20 PromptDrawA (NONMATCHING draft from the disassembly; tried: SinCosVec result read through .v (retslot fix, 1479 -> 1461), view cast before/after MeasurePromptText call (1461 both); suspect: spr/ctx register homes swapped (game spr=EBX, ctx=EDI; ours the reverse) plus the unfinished body of the sheared-corner loop and the Draw2DTexturedStrip order; best score 1461)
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
    float ex = view->scale * 0.036f * spr->size.x;
    float ey = spr->size.y * 0.036f;
    CVec2 far2(ex * 2.777778f, ey * 2.777778f);
    float shear = ey / spr->size.y * spr->size.x * view->scale * -0.4f;
    CVec2 offA(shear - ex, ey);
    CVec2 offB(ex + shear, ey);
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = spr->colour.w;
    CVec4 halfBlack;
    halfBlack.x = 0.0f;
    halfBlack.y = 0.0f;
    halfBlack.z = 0.0f;
    halfBlack.w = black.w * 0.5f;
    CVec2 pos, dir, span;
    float m0c = view->m_0c;
    if (view->type != 1 || (m0c < 0.0f ? -m0c : m0c) <= 1.5258789e-05f) {
        pos = spr->pos;
        dir.x = spr->size.x;
        dir.y = 0.0f;
        span.x = 0.0f;
        span.y = spr->size.y;
    } else {
        CVec4 sc;
        sc.v = SinCosVec(m0c).v;
        float k = spr->size.x / spr->size.y * view->scale;
        float c = sc.y;
        float a = sc.x * k;
        float b = -1.0f / k * sc.x;
        CVec2 *p = g_2dCorners;
        for (int i = 0; i < count; i++) {
            float x = p[i].x;
            p[i].x = a * p[i].y + c * x;
            p[i].y = c * p[i].y + b * x;
        }
        float cx = spr->size.x * 0.5f;
        float cy = spr->size.y * 0.5f;
        pos.x = (cx + spr->pos.x) - (cy * a + c * cx);
        pos.y = (spr->pos.y + cy) - (cy * c + b * cx);
        dir.x = c * spr->size.x;
        dir.y = b * spr->size.x;
        span.x = spr->size.y * a;
        span.y = c * spr->size.y;
        float ay = ey * a;
        float cyy = c * ey;
        CVec2 ra(ay + c * offA.x, cyy + b * offA.x);
        CVec2 rb(ay + c * offB.x, cyy + b * offB.x);
        offA = ra;
        offB = rb;
    }
    Set2DTexture(((CPromptFont *)view->font)->texture);
    CVec2 o;
    o.x = far2.x + pos.x;
    o.y = far2.y + pos.y;
    Draw2DTexturedStrip(&halfBlack, &o, g_2dCorners, count, g_2dUVs);
    o.x = pos.x + offB.x;
    o.y = pos.y + offB.y;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    o.x = pos.x + offA.x;
    o.y = pos.y + offA.y;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    o.x = pos.x - offB.x;
    o.y = pos.y - offB.y;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    o.x = pos.x - offA.x;
    o.y = pos.y - offA.y;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    char style = (char)view->m_10;
    float fade = (float)view->m_12 * 0.003921569f;
    switch (style) {
    case 0:
        Draw2DTexturedStrip(&spr->colour, &pos, g_2dCorners, count, g_2dUVs);
        return;
    case 1:
    case 2:
    case 3:
        DrawGradientQuads(&dir, &span, g_2dUVs, &spr->colour, &pos, g_2dCorners, count, style, fade);
        return;
    case 4:
    case 5: {
        CVec4 from, to;
        if (style == 4) {
            from = g_hudManager.colourMid;
            to = g_hudManager.colourLo;
        } else {
            from = g_strikeColours[0];
            to = g_strikeColours[1];
        }
        DrawFadeQuads(&spr->colour, &span, &dir, &from, &to, &pos, g_2dCorners, g_2dUVs, count, fade);
        return;
    }
    }
}

// The glyph strip is quads of 4 vertices joined by 2 degenerate ones (count = 6 * quads - 2): after the
// quads moved, copy each junction's ends again (vertex 4 = 3, vertex 5 = 6, ...), last junction first.
static __forceinline void PromptFixStripJoins(int count)
{
    for (int k = count - 4; k > 0; k -= 6) {
        CVec2 *v = &g_2dCorners[k - 3];
        v[2] = v[3];
        v[1] = v[0];
    }
}

// FUNCTION: 0x0005b670 PromptDrawB (NONMATCHING harness-visible draft from the disassembly (mvploop72, p556); not tuned)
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
    CVec4 cols[2];
    switch ((char)view->m_10) {
    case 0:
        cols[0] = g_colourWhite;
        cols[1] = g_colourWhite;
        break;
    case 4:
        cols[0] = g_hudManager.colourMid;
        cols[1] = g_hudManager.colourLo;
        break;
    case 5:
        cols[0] = g_strikeColours[0];
        cols[1] = g_strikeColours[1];
        break;
    }
    cols[0] = LerpCall(g_colourWhite, cols[0], view->m_0c);
    cols[1] = LerpCall(g_colourWhite, cols[1], view->m_0c);
    float ex = view->scale * 0.036f * spr->size.x;
    float ey = spr->size.y * 0.036f;
    CVec2 far2(ex * 2.777778f, ey * 2.777778f);
    float shear = view->scale / spr->size.y * spr->size.x * ey * -0.4f;
    float offAx = shear - ex;
    float offBx = ex + shear;
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = spr->colour.w;
    CVec4 halfBlack;
    halfBlack.x = 0.0f;
    halfBlack.y = 0.0f;
    halfBlack.z = 0.0f;
    halfBlack.w = black.w * 0.5f;
    float t = view->m_0c;
    float t15 = t * 1.5f;
    float grow = 1.0f < t15 ? 1.0f : t15;
    int quads = (int)((float)((count + 2) / 6) * grow + 0.9f);
    if (quads <= 0)
        return;
    float cx = spr->size.x * t15;
    float cy = spr->size.y * 0.5f;
    float amp = 0.8f - t;
    if (amp <= 0.0f)
        amp = 0.0f;
    count = quads * 6 - 2;
    float invW = 1.0f / spr->size.x / view->scale;
    float invH = 1.0f / spr->size.y;
    float W = view->scale * spr->size.x;
    float H = spr->size.y;
    if (count > 0) {
        float ax = W * amp;
        float ay = H * amp;
        float s = t * 2.0f - t * t;
        for (int q = 0; q < quads; q++) {
            CVec2 *p = &g_2dCorners[q * 6];
            for (int k = 0; k < 4; k++, p++) {
                float nx = (p->x - cx) * invW;
                float ny = (p->y - cy) * invH;
                float r2 = ny * ny + nx * nx;
                if (r2 < 2.5600002f) {
                    float f = 1.0f - r2 * 0.390625f;
                    float g = f * f * 1.5f + 1.0f;
                    p->x = W * g * nx + cx;
                    p->y = H * g * ny + cy;
                }
                float u = p->x * invW;
                float v = invH * p->y;
                float c1 = cosf(t * 9.0f + v * 4.0f);
                float c2 = cosf(t * 7.0f + u * 2.5f);
                float c3 = cosf(s * 19.0f + v);
                float c0 = cosf(s * 23.0f + u * 1.5f);
                p->x = p->x + ax * (c1 * 0.5f + c0 * 0.5f);
                p->y = ay * (c3 * 0.5f + c2 * 0.5f) + p->y;
            }
        }
    }
    PromptFixStripJoins(count);
    Set2DTexture(((CPromptFont *)view->font)->texture);
    CVec2 o;
    o.x = far2.x + spr->pos.x;
    o.y = far2.y + spr->pos.y;
    Draw2DTexturedStrip(&halfBlack, &o, g_2dCorners, count, g_2dUVs);
    o.x = offBx + spr->pos.x;
    o.y = ey + spr->pos.y;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    o.x = offAx + spr->pos.x;
    o.y = ey + spr->pos.y;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    o.x = spr->pos.x - offBx;
    o.y = spr->pos.y - ey;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    o.x = spr->pos.x - offAx;
    o.y = spr->pos.y - ey;
    Draw2DTexturedStrip(&black, &o, g_2dCorners, count, g_2dUVs);
    unsigned char style = view->m_10;
    CVec2 dir(spr->size.x, 0.0f);
    CVec2 span(0.0f, spr->size.y);
    if (style == 0)
        Draw2DTexturedStrip(&spr->colour, &spr->pos, g_2dCorners, count, g_2dUVs);
    else if (style > 3 && style < 6)
        DrawFadeQuads(&spr->colour, &span, &dir, &cols[0], &cols[1], &spr->pos, g_2dCorners, g_2dUVs, count,
                      (float)view->m_12 * 0.003921569f);
    // the ghost: scaled by 1 + t about the (grown) text centre
    float k = t + 1.0f;
    float gx = grow * spr->size.x * 0.5f * (1.0f - k);
    float gy = spr->size.y * grow * 0.5f * (1.0f - k);
    for (int q = 0; q < quads; q++) {
        CVec2 *p = &g_2dCorners[q * 6];
        for (int j = 0; j < 4; j++) {
            p[j].x = p[j].x * k + gx;
            p[j].y = p[j].y * k + gy;
        }
    }
    PromptFixStripJoins(count);
    CVec4 ghost = spr->colour;
    ghost.w = 1.0f - t;
    Set2DMode(1);
    if (style == 0)
        Draw2DTexturedStrip(&ghost, &spr->pos, g_2dCorners, count, g_2dUVs);
    else if (style > 3 && style < 6)
        DrawFadeQuads(&ghost, &span, &dir, &cols[0], &cols[1], &spr->pos, g_2dCorners, g_2dUVs, count,
                      (float)view->m_12 * 0.003921569f);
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
