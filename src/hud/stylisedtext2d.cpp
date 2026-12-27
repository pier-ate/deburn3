// The stylised texts of the HUD (race messages, prompts, the CRASHED! title): laying out the glyphs and drawing them with drop
// shadow, gradient, rotation, wobble or dissolve. PS2 name: CB3StylisedText2dObject. Also CEventRequest::Reset.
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
#include "hud/hudwidget.h"
#include "core/vec2.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "core/vec4.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
#include "core/vec4init.h"
const float krPromptScaleSmall     = 1.0f;
const float krPromptScaleMiddle    = 1.25f;
const float krPromptScaleLarge     = 1.5f;
const float krPromptShearShare     = 0.4f;
const float krPromptHalfA          = 0.5f;
const float krPromptSpaceShare     = -0.2f;
const float krPromptShadowDistance = 0.036f;
const float krPromptFarShadow      = 0.1f;
const float krPromptHalfB          = 0.5f;
const float krPromptGlyphScaleA    = 0.5f;
const float krPromptGlyphScaleB    = 0.625f;
const float krPromptGlyphScaleC    = 0.8f;
const float krPromptGlyphScaleD    = 1.0f;
const float krPromptGlyphRaiseA    = -0.175f;
const float krPromptGlyphRaiseB    = -0.175f;
const float krPromptGlyphRaiseC    = 0.0f;
const float krPromptGlyphRaiseD    = 0.0f;
const float krPromptHalfC          = 0.5f;
const float krGradientBand1        = 0.48f;
extern const float g_k389DD0       = 0.51f;                             // 0x00389DD0 (the copy all code reads)
#define krGradientBand2 g_k389DD0
const float krPromptSwellRadius    = 1.6f;
const float krPromptSwellScale     = 1.5f;
const float krPromptHalfD          = 0.5f;
const float krPromptQuarter        = 0.25f;
const float krStrikeSlideShare     = -0.5f;
const float krStrikeSlideTotal     = 2.0f;

extern const float krPromptSizeTable[3] = { krPromptScaleSmall, krPromptScaleMiddle, krPromptScaleLarge }; // 0x0054FE20 1 1.25 1.5
const float krStrikeSlideGrowthPixels = krStrikeSlideShare / 0.15f;     // 0x0054FE10 -3.33333
const CVec4F kInfoColourLeft(0.5f, 0.9f, 0.9f, 1.0f);                   // 0x003FFA60
const CVec4F kInfoColourRight(0.0f, 0.55f, 0.9f, 1.0f);                 // 0x003FFA70
const float krStrikeSlideStart = krStrikeSlideTotal - krStrikeSlideGrowthPixels; // 0x0054FE0C 5.33333

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants120(float r) { return r * krPromptShearShare + r * krPromptHalfA + r * krPromptSpaceShare + r * krPromptShadowDistance + r * krPromptFarShadow + r * krPromptHalfB + r * krPromptGlyphScaleA + r * krPromptGlyphScaleB + r * krPromptGlyphScaleC + r * krPromptGlyphScaleD + r * krPromptGlyphRaiseA + r * krPromptGlyphRaiseB + r * krPromptGlyphRaiseC + r * krPromptGlyphRaiseD + r * krPromptHalfC + r * krGradientBand1 + r * krPromptSwellRadius + r * krPromptSwellScale + r * krPromptHalfD + r * krPromptQuarter; }

// The text part of a sprite (CHudSprite +0x20, filled by SetPromptText; CHudSprite names those
// bytes u/v/textScale). Placeholder names.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          progress;                // +0x0C
    unsigned char  colourStyle;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  whiteness;                // +0x12
    unsigned char  ignoreSizeCodes;                // +0x13
    float          tableValue;          // +0x14 krPromptSizeTable[index]
};

// 0x5DFD0: lays the text out in g_2dCorners and returns the number of corners (0 for none). The text's width is read from the
// last of them.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);
// The three draw callbacks.
void PromptDrawA(CHudSprite *spr, void *ctx);       // 0x5AC20
void PromptDrawB(CHudSprite *spr, void *ctx);       // 0x5B670
void StrikeSpriteDraw(CHudSprite *spr, void *ctx);  // 0x5C380 (include/hud/strikeout.h)

// FUNCTION: 0x0005aa60 ?SetPromptText@CHudSprite@@
// Sets up a text sprite from a string: positions it by its pivot, shrinks it to fit maxWidth and
// picks the draw callback by `c`, the type. a = colour style, b = size (index of krPromptSizeTable).
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(c);                      // ONLY-MATCHING
    CPromptTextView *view = (CPromptTextView *)((char *)this + 0x20);
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->progress = 0.0f;
    view->colourStyle = (unsigned char)a;
    view->type = (char)c;
    view->whiteness = 0;
    view->ignoreSizeCodes = (unsigned char)d;
    view->tableValue = krPromptSizeTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;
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

// 0x1C7710: queue a textured polygon (hud/hudwidget.h's HudDrawPoly; cg1/twod.h declares the same function). The order of
// the parameters must stay.
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                const CVec2 *uvs);
#include "core/vec4init.h"
extern SVec4Init g_colourWhiteData;  // 0x003FFB40 (1, 1, 1, 1)
#define g_colourWhite ((CVec4 &)g_colourWhiteData)

// The text part's font (CFont of hud/hudwidget.h only names baseline): glyphs are bucketed by the low
// 7 bits of the character code (see render/eatrax.h's CFont, which this file cannot include).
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
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// One four-point strip drawn at an origin held by value (the origin is the helper's own stack local).
static __forceinline void StripAt(const CVec4 *colour, const CVec2 &origin, const CVec2 *quad, const CVec2 *uvs)
{
    CVec2 o = origin;
    Draw2DTexturedStrip(colour, &o, quad, 4, uvs);
}

// The three draw callbacks read krPromptShadowDistance (0x389D9C) and krPromptSwellScale by name; the other constants of the list
// that they use must stay literals: one more file-scope name used in this file changes the code of StrikeSpriteDraw.

// FUNCTION: 0x0005c380 StrikeSpriteDraw
// Draw callback of the text sprites that dissolve (prompt type 3): the glyph quads from MeasurePromptText are
// drawn six times (a drop-shadow ring in black, then the text in its fading colour pair), each
// quad skipped, or faded and slid down, by a random dissolve value.
// Do not add or remove a local here: the number of locals decides where all of them lie.
void StrikeSpriteDraw(CHudSprite *spr, void *ctx)
{
    CPromptTextView *view = (CPromptTextView *)ctx;
    float inv = 0.5f / spr->size.x;
    int count = MeasurePromptText(&spr->size, view);
    if (count == 0)
        return;
    if (view->progress >= 1.0f) {
        PromptDrawA(spr, ctx);
        return;
    }
    CVec4 mid, lo;                          // must stay two vectors, not a struct
    switch (view->colourStyle) {
    case 5:
        mid.v = kInfoColourLeft.v;
        lo.v = kInfoColourRight.v;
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
    mid = LerpCall(mid, g_colourWhite, (float)view->whiteness * 0.003921569f) * spr->colour;
    lo = LerpCall(lo, g_colourWhite, (float)view->whiteness * 0.003921569f) * spr->colour;

    const CVec2 &size = spr->size;
    CVec2 edge(view->scale * krPromptShadowDistance, krPromptShadowDistance);     // must stay a vector
    CVec2 s2(size.x * edge.x, size.y * edge.y);
    CVec2 e2 = s2 * 2.77777791f;            // 0x3B1FD0; probably 0.1 / 0.036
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
        float r = (float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f - (view->progress + view->progress);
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
                float slide = ff * krStrikeSlideStart;
                slide += fade * krStrikeSlideGrowthPixels;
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

// HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp, but with the operands named directly in the asm. The three copies
// here (LerpDirect, LerpSpillA, LerpAB) must stay different: each call site needs its own.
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

// 0x1C7960: strip with a uv and a colour per point.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs,
                         const CVec4 *colours);
// 0x003FFA80: styles 1 to 3 = gold, silver, bronze, four colour stops each (in the PS2 build twelve constants, kB3StylisedTextColourGoldA .. BronzeD; the white
// behind them is kB3StylisedTextColourWhite, g_strikeColours kB3StylisedTextInfoColourL and R).
extern SVec4Init g_promptPaletteData[];
#define g_promptPalette ((CVec4 (*)[4])g_promptPaletteData)

// HAND-ASM: Lerp with only `a` through a pointer local, for DrawGradientQuads' palette fade.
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

// HAND-ASM: core/vec4.h's Lerp (both addresses through pointer locals) with `pb` set before `pa`, for DrawGradientQuads.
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

// Vector helpers of DrawGradientQuads. ONLY-MATCHING: that function must not name axis.x or axis.y itself, and the reciprocal
// must be a local of the operator.
static __forceinline CVec2 &operator/=(CVec2 &a, float s)
{
    float inv = 1.0f / s;
    a.x *= inv;
    a.y *= inv;
    return a;
}

static __forceinline float Cross(const CVec2 &a, const CVec2 &b)
{
    return a.x * b.y - a.y * b.x;
}

// The y product must come first, the x product is added to it.
static __forceinline float Dot(const CVec2 &a, const CVec2 &b)
{
    float r = a.y * b.y;
    r += a.x * b.x;
    return r;
}

// Draw a run of quads (corner pairs, six corners apiece) whose colour follows a four-stop gradient along an axis (the gold,
// silver and bronze texts); a quad that crosses the stops at 0.48 or 0.51 is cut into up to four strips, each pair of points
// with its own colour. PS2 map: CB3StylisedText2dObject::_DispatchMetallic. ONLY-MATCHING: do not write axis.x or axis.y in
// this function and do not add an inlined call; see docs/research/ltcg-matching.md "o1x".
// FUNCTION: 0x0005ca10 DrawGradientQuads
void DrawGradientQuads(const CVec4 *base, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs, int count,
                       const CVec2 &dir, const CVec2 &span, int style, float fade)
{
    // Across dir, and as long as makes Dot(span, axis) 1: a point's place along the gradient is Dot(point, axis).
    CVec2 axis(-dir.y, dir.x);
    axis /= Cross(dir, span);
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
        // Draw2DColouredVerts takes one colour per point, so both points of a pair get the pair's colour.
        CVec4 cols[8];
        CVec2 tex[8];
        CVec2 pts[8];
        const CVec2 *c = corners;
        const CVec2 *uv = uvs;
        for (; count >= 4; count -= 6) {
            float t0 = MaxF(Dot(c[0], axis), 0.0f);
            float t1 = MinF(Dot(c[2], axis), 1.0f);
            int n;
            // each colour's place between two stops is (t - lo) / (hi - lo)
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
                    pts[2] = c[0] + (c[2] - c[0]) * f;
                    pts[3] = c[1] + (c[3] - c[1]) * f;
                    tex[2] = uv[0] + (uv[2] - uv[0]) * f;
                    tex[3] = uv[1] + (uv[3] - uv[1]) * f;
                    // GAME BUG (0x5D1BB..0x5D1DB): the second stop is compared with 0.48 again, not 0.51,
                    // so this arm is never taken and a quad ending between the stops gets all four strips.
                    if (t1 < 0.48f) {
                        cols[4] = LerpAB(s1, s2, (t1 - 0.48f) / (0.51f - 0.48f));
                        cols[5] = cols[4];
                        n = 6;
                    } else {
                        cols[4] = s2;
                        cols[5] = s2;
                        float g = (krGradientBand2 - t0) / (t1 - t0);
                        pts[4] = c[0] + (c[2] - c[0]) * g;
                        pts[5] = c[1] + (c[3] - c[1]) * g;
                        tex[4] = uv[0] + (uv[2] - uv[0]) * g;
                        tex[5] = uv[1] + (uv[3] - uv[1]) * g;
                        cols[6] = LerpAB(s2, s3, (t1 - krGradientBand2) / (1.0f - 0.51f));
                        cols[7] = cols[6];
                        n = 8;
                    }
                }
            } else if (t0 < krGradientBand2) {        // 0.51f; must be the named constant here
                cols[0] = LerpAB(s1, s2, (t0 - 0.48f) / (0.51f - 0.48f));
                cols[1] = cols[0];
                if (t1 < krGradientBand2) {
                    cols[2] = LerpAB(s1, s2, (t1 - 0.48f) / (0.51f - 0.48f));
                    cols[3] = cols[2];
                    n = 4;
                } else {
                    float f = (krGradientBand2 - t0) / (t1 - t0);
                    cols[2] = s2;
                    cols[3] = s2;
                    pts[2] = c[0] + (c[2] - c[0]) * f;
                    pts[3] = c[1] + (c[3] - c[1]) * f;
                    tex[2] = uv[0] + (uv[2] - uv[0]) * f;
                    tex[3] = uv[1] + (uv[3] - uv[1]) * f;
                    // GAME BUG (kept for matching): the end pair's colour (cols[4], cols[5]) is never
                    // set on this path (0x5D7B2..0x5DB2B), so it draws with whatever an earlier quad left there.
                    n = 6;
                }
            } else {
                cols[0] = LerpAB(s2, s3, (t0 - krGradientBand2) / (1.0f - 0.51f));
                cols[1] = cols[0];
                cols[2] = LerpAB(s2, s3, (t1 - krGradientBand2) / (1.0f - 0.51f));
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

// FUNCTION: 0x0005dd40 ?DrawFadeQuads@@YAXPBUCVec4@@00PBUCVec2@@11H11M@Z
// Draw a run of quads whose colour fades along an axis: each group of corners takes the colour
// between `from` and `to` (both faded towards white by `fade`, then tinted by `base`) given by
// where the quad's mid-point falls along the axis (dir, span).
void DrawFadeQuads(const CVec4 *base, const CVec4 *from, const CVec4 *to, const CVec2 *origin,
                   const CVec2 *corners, const CVec2 *uvs, int count, const CVec2 *span,
                   const CVec2 *dir, float fade)
{
    const CVec2 &d = *dir;
    const CVec2 &side = *span;
    CVec2 axis;
    axis.x = 0.0f - d.y;
    // Must stay: one variable for the cross term, the determinant and its reciprocal, first set before axis.y.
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
        // one pass per glyph quad: the strip has 6 vertices per quad less the last join's 2 (count = 6q - 2)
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

// The tables of MeasurePromptText (kScale at 0x7547B4, kOffset at 0x7547A4) are filled at run time in the game, as here: a const
// float is no constant expression, so the initialisers must stay named constants.
// ONLY-MATCHING: do not turn the function's named constants into literals or join kPromptUnit and kPromptFullLine, and do not
// add or remove a local.

// FUNCTION: 0x0005dfd0 MeasurePromptText
// Lays the text out as a triangle strip of glyph quads into g_2dCorners / g_2dUVs and returns the number of vertices.
// A backslash plus a digit (1 to 4) selects one of four glyph sizes, glyphs with uv.x < 0 only advance the pen, and the quads
// are sheared by 0.4 of the height.
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    static const float kPromptUnit = 1.0f;
    static const float kPromptZero = 0.0f;
    static const float kPromptFullLine = 1.0f;
    const unsigned short *text = (const unsigned short *)view->text;
    ((CPromptFont *)view->font)->Find(*text);
    CVec2 *c = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    int n = 0;
    float sy = scale->y;
    float spread = scale->x / scale->y;
    spread *= view->scale;
    spread *= krPromptShearShare;
    float half = scale->y * krPromptHalfA;
    static float kScale[4] = { krPromptGlyphScaleA, krPromptGlyphScaleB, krPromptGlyphScaleC, krPromptGlyphScaleD };
    static float kOffset[4] = { krPromptGlyphRaiseA, krPromptGlyphRaiseB, krPromptGlyphRaiseC, krPromptGlyphRaiseD };
    float spaceAdv = ((CPromptFont *)view->font)->Find(0x20)->advance * krPromptSpaceShare;
    CVec2 size;
    {
        CVec2 texSize = ((CPromptFont *)view->font)->texSize;
        size = texSize * *scale;
    }
    size.x = view->tableValue * size.x * view->scale;
    int idx = 3;
    float one = kPromptUnit;            // the pen's step below must stay a product of three factors
    if (*text == 0x5c && view->ignoreSizeCodes == 0) {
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
            adv *= krPromptHalfA;
        pen.x += (glyphScale.x * one) * adv;
        if (ch == 0x5c && view->ignoreSizeCodes == 0) {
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

// ONLY-MATCHING: PromptDrawA must call DrawGradientQuads through this wrapper.
static __forceinline void PromptGradientQuads(const CVec2 *dir, const CVec2 *span, const CVec2 *uvs,
                                              const CVec4 *base, const CVec2 *origin, const CVec2 *corners,
                                              int count, int style, float fade)
{
    DrawGradientQuads(base, origin, corners, uvs, count, *dir, *span, style, fade);
}

CVec4 SinCosVec(float angle);           // 0x00048680 (render/hudboostbar.cpp): (sin, cos, -, -)

// The vector operators with the components of the first operand read by value (core/byval.h). Must stay beside the ordinary
// ones: some call sites need these, others those.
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

// Two offsets of equal height in the frame of the two axes. ONLY-MATCHING: `one` is 1.0f, and the product must stay.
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

// FUNCTION: 0x0005ac20 PromptDrawA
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
    // one statement per product of shear must stay: the compiler regroups a longer expression
    CVec2 edge(view->scale * krPromptShadowDistance, krPromptShadowDistance);   // must stay a vector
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
    if (view->type == 1 && !(Abs(view->progress) <= 1.5258789e-05f)) {
        CVec4 sc;
        sc.v = SinCosVec(view->progress).v;
        float k = spr->size.x / spr->size.y;
        k *= view->scale;
        // v' = xAxis * v.x + yAxis * v.y
        CVec2 xAxis, yAxis;
        PromptAxes(sc, k, xAxis, yAxis);
        CVec2 *v = g_2dCorners;
        for (int i = 0; i < count; i++, v++)
            *v = xAxis * v->x + yAxis * v->y;
        float one = 1.0f;       // ONLY-MATCHING: the products with it must stay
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
    // each origin must stay in a block of its own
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
    unsigned char style = view->colourStyle;
    switch (style) {
    case 0:
        Draw2DTexturedStrip(&spr->colour, &pos, g_2dCorners, count, g_2dUVs);
        return;
    case 1:
    case 2:
    case 3:
        PromptGradientQuads(&dir, &span, g_2dUVs, &spr->colour, &pos, g_2dCorners, count, style,
                            (float)view->whiteness * 0.003921569f);
        return;
    case 4:
    case 5: {
        CVec4 from, to;
        if (style == 4) {
            from.v = g_hudManager.colourMid.v;
            to.v = g_hudManager.colourLo.v;
        } else {
            from.v = kInfoColourLeft.v;
            to.v = kInfoColourRight.v;
        }
        // dir and span the other way round than for DrawGradientQuads (0x5B63F): the fade runs along the text, not across it
        DrawFadeQuads(&spr->colour, &from, &to, &pos, g_2dCorners, g_2dUVs, count, &dir, &span, (float)view->whiteness * 0.003921569f);
        return;
    }
    }
}

// 2t - t^2, an ease-out. Must stay in steps, with t by reference.
static __forceinline float PromptEase(const float &t)
{
    float r = t;
    r *= 2.0f;
    r -= t * t;
    return r;
}

// The cosine of each component (radialblur.h's CosV, 0x45910, inlined).
static __forceinline CVec4 PromptCos4(const CVec4 &a)
{
    CVec4 r;
    r.x = Cos(a.x);
    r.y = Cos(a.y);
    r.z = Cos(a.z);
    r.w = Cos(a.w);
    return r;
}

// The glyph strip is quads of 4 vertices joined by 2 degenerate ones (count = 6 * quads - 2): after the
// quads moved, copy each junction's ends again (vertex 4 = 3, vertex 5 = 6, ...), last junction first.
static __forceinline void PromptFixStripJoins(int count)
{
    for (int k = count - 4; k > 0; k -= 6) {
        g_2dCorners[k - 1] = g_2dCorners[k];
        g_2dCorners[k - 2] = g_2dCorners[k - 3];
    }
}

// A corner over the text size (its texture coordinate); for y, `inv` must be read first.
static __forceinline CVec2 MulInv(const CVec2 &p, const CVec2 &inv)
{
    CVec2 r;
    r.x = p.x * inv.x;
    r.y = Get(inv.y) * p.y;
    return r;
}

// Half of a plus half of b. Must stay two products: in one expression the compiler factors the 0.5 out.
static __forceinline float HalfSum(float a, float b)
{
    a *= 0.5f;
    a += b * 0.5f;
    return a;
}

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

// ONLY-MATCHING: accessors for the components of a vector. PromptDrawB must reach the components of offB, inv and uv through
// these and not name them itself.
static __forceinline float XOf(const CVec2 &v) { return v.x; }
static __forceinline float YOf(const CVec2 &v) { return v.y; }
static __forceinline void AddX(CVec2 &v, float f) { v.x += f; }
static __forceinline void DivX(CVec2 &v, float f) { v.x /= f; }
static __forceinline void DivY(CVec2 &v, float f) { v.y /= f; }

// FUNCTION: 0x0005b670 PromptDrawB
// Draw callback of prompt type 2 (the CRASHED! title): while the sprite's animation value t (view +0x0C)
// is below 1, the glyphs appear left to right (1.5 t of them), a lens bulge sweeps along the text and
// every vertex wobbles by cosines of t and its position (amplitude 0.8 - t); the text is drawn with
// PromptDrawA's drop shadow, then a growing (1 + t) ghost copy fading out (alpha 1 - t) in 2D mode 1.
// The colours fade in from white (Lerp(white, c, t)). At t >= 1 it is PromptDrawA.
// ONLY-MATCHING: do not add or remove a local, a named constant or an inlined call; the code of the whole function hangs on them.
void PromptDrawB(CHudSprite *spr, void *ctx)
{
    CPromptTextView *view = (CPromptTextView *)ctx;
    int count = MeasurePromptText(&spr->size, view);
    if (count == 0)
        return;
    if (view->progress >= 1.0f) {
        PromptDrawA(spr, ctx);
        return;
    }
    CVec4 mid, lo;                          // must stay two vectors, as in StrikeSpriteDraw
    switch (view->colourStyle) {
    case 0:
        mid.v = g_colourWhite.v;
        lo.v = g_colourWhite.v;
        break;
    case 4:
        mid.v = g_hudManager.colourMid.v;
        lo.v = g_hudManager.colourLo.v;
        break;
    case 5:
        mid.v = kInfoColourLeft.v;
        lo.v = kInfoColourRight.v;
        break;
    }
    mid.v = LerpCall(g_colourWhite, mid, view->progress).v;
    lo.v = LerpCall(g_colourWhite, lo, view->progress).v;
    CVec2 offB(view->scale * krPromptShadowDistance, krPromptShadowDistance);
    offB *= spr->size;
    CVec2 far2 = offB * 2.777778f;          // 0.1f / krPromptShadowDistance; must stay the number
    float shear = view->scale / spr->size.y * spr->size.x;
    shear = shear * YOf(offB) * -krPromptShearShare;
    CVec2 offA(shear - XOf(offB), YOf(offB));
    AddX(offB, shear);
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * krPromptHalfC;
    float t15 = view->progress * krPromptSwellScale;
    float grow;
    grow = MinF(1.0f, t15);
    int quads = (int)((float)((count + 2) / 6) * grow + 0.9f);
    if (quads <= 0)
        return;
    CVec2 c(spr->size.x, 0.5f);             // c and inv must stay filled in place, one component after the other
    c.x *= t15;
    c.y *= spr->size.y;
    count = quads * 6 - 2;
    float amp = MaxF(0.8f - view->progress, 0.0f);
    CVec2 inv(1.0f / spr->size.x, 1.0f);
    DivX(inv, view->scale);
    DivY(inv, spr->size.y);
    CVec2 wh(view->scale * spr->size.x, spr->size.y);
    CVec2 *p = g_2dCorners;
    int j;      // the corner counter; the join fix-ups below also take it (4 after either loop)
    if (count > 0) {
        CVec2 a = wh * amp;
        for (int q = count; q > 0; q -= 6) {
            for (j = 0; j < 4; j++) {
                CVec2 d = *p - c;
                d.x *= inv.x;       // must stay by component, not through the operator
                d.y *= inv.y;
                float r2 = SquaredLength(d);
                if (r2 < 2.5600002f) {              // 1.6f * 1.6f and its reciprocal
                    float f = 1.0f - r2 * 0.390625f;
                    f = f * f * krPromptSwellScale + 1.0f;
                    CVec2 s = wh * f;
                    s *= d;
                    *p = s + c;
                }
                CVec2 uv = MulInv(*p, inv);
                CVec4 ang;
                ang.x = PromptEase(view->progress) * 23.0f + XOf(uv) * krPromptSwellScale;
                ang.y = view->progress * 9.0f + YOf(uv) * 4.0f;
                ang.z = view->progress * 7.0f + XOf(uv) * 2.5f;
                ang.w = PromptEase(view->progress) * 19.0f + YOf(uv);
                ang = PromptCos4(ang);  // must go back into the angles
                CVec2 avg(HalfSum(ang.y, ang.x), HalfSum(ang.w, ang.z));
                CVec2 wobble(Get(a.x) * avg.x, Get(a.y) * avg.y);
                p->Set(Get(p->x) + wobble.x, Get(wobble.y) + p->y);
                p++;
            }
            p += 2;
        }
    }
    // GAME BUG (0x5BD36, kept for matching): passes the corner counter (4), not count, so the joins are not updated
    PromptFixStripJoins(j);
    Set2DTexture(((CPromptFont *)view->font)->texture);
    // each origin must stay in a block of its own
    {
        CVec2 o1 = AddXY(spr->pos, far2);
        Draw2DTexturedStrip(&halfBlack, &o1, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 o2 = AddXY(spr->pos, offB);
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
    if (view->colourStyle != 0) {
        if (view->colourStyle > 3 && view->colourStyle <= 5) {
            CVec2 dir(spr->size.x, 0.0f);
            CVec2 span(0.0f, spr->size.y);
            float fade = (float)view->whiteness * 0.003921569f;
            // dir and span in this order, as in PromptDrawA (0x5BFCA)
            DrawFadeQuads(&spr->colour, &mid, &lo, &spr->pos, g_2dCorners, g_2dUVs, count, &dir, &span, fade);
        }
    } else {
        Draw2DTexturedStrip(&spr->colour, &spr->pos, g_2dCorners, count, g_2dUVs);
    }
    // the ghost: scaled by 1 + t about the (grown) text centre
    // must stay: the offset in one expression, with the scale written out in it
    CVec2 g = spr->size * grow * 0.5f * (1.0f - (view->progress + 1.0f));
    float k = view->progress + 1.0f;
    p = g_2dCorners;
    for (int q = 0; q < count; q += 6) {
        for (j = 0; j < 4; j++) {
            *p = g + *p * k;
            p++;
        }
        p += 2;
    }
    PromptFixStripJoins(j);     // GAME BUG (0x5C24E): as above
    CVec4 ghost;
    ghost.v = spr->colour.v;
    ghost.w = 1.0f - view->progress;
    Set2DMode(1);
    if (view->colourStyle != 0) {
        if (view->colourStyle > 3 && view->colourStyle <= 5) {
            CVec2 dir(spr->size.x, 0.0f);
            CVec2 span(0.0f, spr->size.y);
            float fade = (float)view->whiteness * 0.003921569f;
            // dir and span as above (0x5C334)
            DrawFadeQuads(&ghost, &mid, &lo, &spr->pos, g_2dCorners, g_2dUVs, count, &dir, &span, fade);
        }
    } else {
        Draw2DTexturedStrip(&ghost, &spr->pos, g_2dCorners, count, g_2dUVs);
    }
    Set2DMode(0);
}

#include "game/eventrequest.h"

// FUNCTION: 0x0005e6c0 ?Reset@CEventRequest@@QAE_NXZ
// Clears the event request to its defaults. Always returns true.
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
    m_leaveLobby = false;
    float one = 1.0f;
    *(float *)((char *)this + 0x164) = one;
    *(float *)((char *)this + 0x168) = one;
    *(float *)((char *)this + 0x16c) = one;
    return true;
}

// ==== data this file owns ====
#include "core/startvalue.h"
#include "core/vec4init.h"
SVec4Init g_promptPaletteData[12] = {                    // 0x003FFA80
    SVec4Init(0.9f, 0.85f, 0.0f, 1.0f), SVec4Init(0.9f, 0.85f, 0.8f, 1.0f), SVec4Init(0.58f, 0.48f, 0.08f, 1.0f),
    SVec4Init(0.9f, 0.85f, 0.2f, 1.0f), SVec4Init(0.7f, 0.7f, 0.7f, 1.0f), SVec4Init(0.95f, 0.95f, 0.95f, 1.0f),
    SVec4Init(0.5f, 0.5f, 0.5f, 1.0f), SVec4Init(0.9f, 0.9f, 0.9f, 1.0f), SVec4Init(0.9f, 0.4f, 0.1f, 1.0f),
    SVec4Init(1.0f, 0.9f, 0.8f, 1.0f), SVec4Init(0.5f, 0.3f, 0.0f, 1.0f), SVec4Init(1.0f, 0.9f, 0.8f, 1.0f),
};
SVec4Init g_colourWhiteData(1.0f, 1.0f, 1.0f, 1.0f);     // 0x003FFB40
// ==== end of data ====
