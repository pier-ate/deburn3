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
// A letter that leaves is moved by (krStrikeShiftFadePart * fade + krStrikeShiftByFadeSquaredPart * fade^2) of the line's height: first
// a little up, then down. At fade 1 it is krStrikeSlideTotal.
const float krStrikeShiftFadePart = krStrikeSlideShare / 0.15f;         // 0x0054FE10 -3.33333
const CVec4F kInfoColourLeft(0.5f, 0.9f, 0.9f, 1.0f);                   // 0x003FFA60
const CVec4F kInfoColourRight(0.0f, 0.55f, 0.9f, 1.0f);                 // 0x003FFA70
const float krStrikeShiftByFadeSquaredPart = krStrikeSlideTotal - krStrikeShiftFadePart; // 0x0054FE0C 5.33333

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants120(float r) { return r * krPromptShearShare + r * krPromptHalfA + r * krPromptSpaceShare + r * krPromptShadowDistance + r * krPromptFarShadow + r * krPromptHalfB + r * krPromptGlyphScaleA + r * krPromptGlyphScaleB + r * krPromptGlyphScaleC + r * krPromptGlyphScaleD + r * krPromptGlyphRaiseA + r * krPromptGlyphRaiseB + r * krPromptGlyphRaiseC + r * krPromptGlyphRaiseD + r * krPromptHalfC + r * krGradientBand1 + r * krPromptSwellRadius + r * krPromptSwellScale + r * krPromptHalfD + r * krPromptQuarter; }

#include "hud/prompttext.h"             // CPromptTextView, MeasurePromptText, PromptDrawPlain
// The other two draw callbacks.
void PromptDrawArriving(CHudSprite *spr, void *ctx);       // 0x5B670
void PromptDrawDissolving(CHudSprite *spr, void *ctx);  // 0x5C380 (include/hud/awardmessage.h)

// FUNCTION: 0x0005aa60 ?SetPromptText@CHudSprite@@
// Sets up a text sprite from a string: positions it by its pivot, makes the letters narrower if it is wider than maxWidth and
// picks the draw callback by the type (PROMPTTYPE_). style = PROMPTSTYLE_, sizeIndex = how wide the letters are (krPromptSizeTable;
// their height is `height` in any case).
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int style, int sizeIndex, int type, float height, const wchar_t *text, int ignoreSizeCodes, float maxWidth)
{
    CONV_STACK(type);                     // ONLY-MATCHING
    CPromptTextView *view = (CPromptTextView *)&u;
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->progress = 0.0f;
    view->colourStyle = (unsigned char)style;
    view->type = (char)type;
    view->whiteness = 0;
    view->ignoreSizeCodes = (unsigned char)ignoreSizeCodes;
    view->letterWidth = krPromptSizeTable[sizeIndex];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float widthFactor;                  // the text's width over its height
    if (n > 0) {
        widthFactor = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;
        if (widthFactor <= 0.0f)
            widthFactor = 1.0f;
    } else
        widthFactor = 1.0f;
    size.x = widthFactor * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->letterWidth *= ratio;
        widthFactor = ratio * widthFactor;
        size.x = maxWidth;
    }
    view->scale = 1.0f / widthFactor;
    HudDrawFn fn;
    switch (type) {
    case PROMPTTYPE_STILL:
    case PROMPTTYPE_TURNING:    fn = PromptDrawPlain; break;
    case PROMPTTYPE_ARRIVING:   fn = PromptDrawArriving; break;
    case PROMPTTYPE_DISSOLVING: fn = PromptDrawDissolving; break;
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
// that they use must stay literals: one more file-scope name used in this file changes the code of PromptDrawDissolving.

// FUNCTION: 0x0005c380 PromptDrawDissolving
// Draw callback of the text sprites that dissolve (prompt type 3): the glyph quads from MeasurePromptText are
// drawn six times (a drop-shadow ring in black, then the text in its fading colour pair). Each letter leaves at a random
// moment while `progress` falls from 1 to 0: it hops up a little, falls and fades, and is then no longer drawn.
// Do not add or remove a local here: the number of locals decides where all of them lie.
void PromptDrawDissolving(CHudSprite *spr, void *ctx)
{
    CPromptTextView *view = (CPromptTextView *)ctx;
    float inv = 0.5f / spr->size.x;
    int count = MeasurePromptText(&spr->size, view);
    if (count == 0)
        return;
    if (view->progress >= 1.0f) {
        PromptDrawPlain(spr, ctx);
        return;
    }
    CVec4 mid, lo;                          // must stay two vectors, not a struct
    switch (view->colourStyle) {
    case PROMPTSTYLE_INFO:
        mid.v = kInfoColourLeft.v;
        lo.v = kInfoColourRight.v;
        break;
    case PROMPTSTYLE_RED:
        mid.v = g_hudManager.red.v;
        lo.v = g_hudManager.yellow.v;
        break;
    case PROMPTSTYLE_PLAIN:
        mid.v = g_colourWhite.v;
        lo.v = mid.v;
        break;
    }
    mid = LerpCall(mid, g_colourWhite, (float)view->whiteness * 0.003921569f) * spr->colour;
    lo = LerpCall(lo, g_colourWhite, (float)view->whiteness * 0.003921569f) * spr->colour;

    const CVec2 &size = spr->size;
    CVec2 edge(view->scale * krPromptShadowDistance, krPromptShadowDistance);     // must stay a vector
    CVec2 edgeRight(size.x * edge.x, size.y * edge.y);       // to the lower right; edgeLeft: to the lower left
    CVec2 farShadow = edgeRight * 2.77777791f;        // 0x3B1FD0; probably 0.1 / 0.036
    float shear = spr->size.x / spr->size.y;
    shear *= edgeRight.y;
    shear *= view->scale;
    shear *= -0.4f;
    CVec2 edgeLeft(shear - edgeRight.x, edgeRight.y);
    edgeRight.x += shear;
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * 0.5f;

    CRandom rng;
    C2DTexture *tex = (C2DTexture *)view->font->texture;
    if (tex != g_2dTexture) {
        if (g_2dBatchCount > 0)
            Flush2D();
        if (tex->palette)
            D3DDevice_SetPalette(0, tex->palette);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }

    // Letter by letter; the fixed seed gives each its own moment to leave, the same in every frame.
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
                float fadeSquared = fade * fade;
                float alpha = 1.0f - fadeSquared;
                col.w *= alpha;
                shadowA.w *= alpha;
                shadowB.w = shadowA.w * alpha;
                float slide = fadeSquared * krStrikeShiftByFadeSquaredPart;
                slide += fade * krStrikeShiftFadePart;
                pos.y += slide * spr->size.y;
            }
            StripAt(&shadowA, pos + farShadow, quad, quad + 508);
            StripAt(&shadowB, pos + edgeLeft, quad, quad + 508);
            StripAt(&shadowB, pos + edgeRight, quad, quad + 508);
            StripAt(&shadowB, pos - edgeLeft, quad, quad + 508);
            StripAt(&shadowB, pos - edgeRight, quad, quad + 508);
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
// behind them is kB3StylisedTextColourWhite, kInfoColourLeft and Right are kB3StylisedTextInfoColourL and R).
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
// silver and bronze texts); a quad that crosses the stops at 0.48 or 0.51 is cut into up to three parts, each pair of points
// with its own colour. PS2 map: CB3StylisedText2dObject::_DispatchMetallic. ONLY-MATCHING: do not write axis.x or axis.y in
// this function and do not add an inlined call; see docs/research/ltcg-matching.md on
// vectors that only inlined functions touch.
// FUNCTION: 0x0005ca10 DrawGradientQuads
void DrawGradientQuads(const CVec4 *base, const CVec2 *origin, const CVec2 *corners, const CVec2 *uvs, int count,
                       const CVec2 &dir, const CVec2 &span, int style, float fade)
{
    // Across dir, and as long as makes Dot(span, axis) 1: a point's place along the gradient is Dot(point, axis).
    CVec2 axis(-dir.y, dir.x);
    axis /= Cross(dir, span);
    // The four colour stops (at 0, 0.48, 0.51 and 1). Any other style leaves them unset.
    CVec4 stopA, stopB, stopC, stopD;
    switch (style) {
    case PROMPTSTYLE_GOLD:
        stopA = g_promptPalette[0][0]; stopB = g_promptPalette[0][1];
        stopC = g_promptPalette[0][2]; stopD = g_promptPalette[0][3];
        break;
    case PROMPTSTYLE_SILVER:
        stopA = g_promptPalette[1][0]; stopB = g_promptPalette[1][1];
        stopC = g_promptPalette[1][2]; stopD = g_promptPalette[1][3];
        break;
    case PROMPTSTYLE_BRONZE:
        stopA = g_promptPalette[2][0]; stopB = g_promptPalette[2][1];
        stopC = g_promptPalette[2][2]; stopD = g_promptPalette[2][3];
        break;
    }
    stopA = LerpSpillA(stopA, g_colourWhite, fade) * *base;
    stopB = LerpSpillA(stopB, g_colourWhite, fade) * *base;
    stopC = LerpSpillA(stopC, g_colourWhite, fade) * *base;
    stopD = LerpSpillA(stopD, g_colourWhite, fade) * *base;
    if (count >= 4) {
        // Draw2DColouredVerts takes one colour per point, so both points of a pair get the pair's colour.
        CVec4 cols[8];
        CVec2 tex[8];
        CVec2 pts[8];
        const CVec2 *corner = corners;
        const CVec2 *uv = uvs;
        for (; count >= 4; count -= 6) {
            float start = MaxF(Dot(corner[0], axis), 0.0f);     // where the quad begins and ends along the gradient
            float end = MinF(Dot(corner[2], axis), 1.0f);
            int n;
            // each colour's place between two stops is (t - lo) / (hi - lo)
            if (start < 0.48f) {
                cols[0] = LerpAB(stopA, stopB, start / 0.48f);
                cols[1] = cols[0];
                if (end < 0.48f) {
                    cols[2] = LerpAB(stopA, stopB, end / 0.48f);
                    cols[3] = cols[2];
                    n = 4;
                } else {
                    cols[2] = stopB;
                    cols[3] = stopB;
                    float atB = (0.48f - start) / (end - start);
                    pts[2] = corner[0] + (corner[2] - corner[0]) * atB;
                    pts[3] = corner[1] + (corner[3] - corner[1]) * atB;
                    tex[2] = uv[0] + (uv[2] - uv[0]) * atB;
                    tex[3] = uv[1] + (uv[3] - uv[1]) * atB;
                    // GAME BUG (0x5D1BB..0x5D1DB): the second stop is compared with 0.48 again, not 0.51,
                    // so this arm is never taken and a quad ending between the stops gets all three parts.
                    if (end < 0.48f) {
                        cols[4] = LerpAB(stopB, stopC, (end - 0.48f) / (0.51f - 0.48f));
                        cols[5] = cols[4];
                        n = 6;
                    } else {
                        cols[4] = stopC;
                        cols[5] = stopC;
                        float atC = (krGradientBand2 - start) / (end - start);
                        pts[4] = corner[0] + (corner[2] - corner[0]) * atC;
                        pts[5] = corner[1] + (corner[3] - corner[1]) * atC;
                        tex[4] = uv[0] + (uv[2] - uv[0]) * atC;
                        tex[5] = uv[1] + (uv[3] - uv[1]) * atC;
                        cols[6] = LerpAB(stopC, stopD, (end - krGradientBand2) / (1.0f - 0.51f));
                        cols[7] = cols[6];
                        n = 8;
                    }
                }
            } else if (start < krGradientBand2) {        // 0.51f; must be the named constant here
                cols[0] = LerpAB(stopB, stopC, (start - 0.48f) / (0.51f - 0.48f));
                cols[1] = cols[0];
                if (end < krGradientBand2) {
                    cols[2] = LerpAB(stopB, stopC, (end - 0.48f) / (0.51f - 0.48f));
                    cols[3] = cols[2];
                    n = 4;
                } else {
                    float atC = (krGradientBand2 - start) / (end - start);
                    cols[2] = stopC;
                    cols[3] = stopC;
                    pts[2] = corner[0] + (corner[2] - corner[0]) * atC;
                    pts[3] = corner[1] + (corner[3] - corner[1]) * atC;
                    tex[2] = uv[0] + (uv[2] - uv[0]) * atC;
                    tex[3] = uv[1] + (uv[3] - uv[1]) * atC;
                    // GAME BUG (kept for matching): the end pair's colour (cols[4], cols[5]) is never
                    // set on this path (0x5D7B2..0x5DB2B), so it draws with whatever an earlier quad left there.
                    n = 6;
                }
            } else {
                cols[0] = LerpAB(stopC, stopD, (start - krGradientBand2) / (1.0f - 0.51f));
                cols[1] = cols[0];
                cols[2] = LerpAB(stopC, stopD, (end - krGradientBand2) / (1.0f - 0.51f));
                cols[3] = cols[2];
                n = 4;
            }
            pts[0] = corner[0];
            pts[1] = corner[1];
            tex[0] = uv[0];
            tex[1] = uv[1];
            pts[n - 2] = corner[2];
            pts[n - 1] = corner[3];
            tex[n - 2] = uv[2];
            tex[n - 1] = uv[3];
            Draw2DColouredVerts(origin, pts, n, tex, cols);
            corner += 6;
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
    view->font->Find(*text);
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
    float spaceAdv = view->font->Find(0x20)->advance * krPromptSpaceShare;
    CVec2 size;
    {
        CVec2 texSize = view->font->texSize;
        size = texSize * *scale;
    }
    size.x = view->letterWidth * size.x * view->scale;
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
    pen.y = ((kPromptFullLine - kScale[idx]) * view->font->baseline + kOffset[idx]) * sy;
    const CFontGlyph *g = view->font->Find(*text);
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
            pen.y = ((kPromptFullLine - kScale[idx]) * view->font->baseline + kOffset[idx]) * sy;
        }
        g = view->font->Find(*text);
        if (n > 0x1f6u)
            return n;
    }
}

// ONLY-MATCHING: PromptDrawPlain must call DrawGradientQuads through this wrapper.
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

// FUNCTION: 0x0005ac20 PromptDrawPlain
// Draw callback of prompt types 0/1 (SetPromptText): the glyph strip of MeasurePromptText drawn as a
// drop shadow (one half-alpha black copy offset by (2.78ex, 2.78ey), four black copies at the sheared
// +-(ex, ey) corners), then the text itself: flat in the sprite colour (style 0, view +0x10), a
// four-stop gradient (styles 1-3, DrawGradientQuads) or a two-colour fade (4: the HUD's red to yellow,
// 5: kInfoColourLeft/Right; DrawFadeQuads). Type 1 with an angle (view +0x0C) rotates the strip about the
// sprite centre first.
void PromptDrawPlain(CHudSprite *spr, void *ctx)
{
    int count = MeasurePromptText(&spr->size, (CPromptTextView *)ctx);
    if (count == 0)
        return;
    CPromptTextView *view = (CPromptTextView *)ctx;
    // one statement per product of shear must stay: the compiler regroups a longer expression
    CVec2 edge(view->scale * krPromptShadowDistance, krPromptShadowDistance);   // must stay a vector
    CVec2 edgeRight(spr->size.x * edge.x, spr->size.y * edge.y);
    CVec2 farShadow = edgeRight * 2.777778f;
    float shear = edgeRight.y / spr->size.y;
    shear *= spr->size.x;
    shear *= view->scale;
    shear *= -0.4f;
    CVec2 edgeLeft(shear - edgeRight.x, edgeRight.y);
    edgeRight.x += shear;
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * 0.5f;
    CVec2 pos;
    CVec2 span;
    CVec2 dir;
    // Where the text and its axes lie: turned about its centre, or straight.
    if (view->type == PROMPTTYPE_TURNING && !(Abs(view->progress) <= 1.5258789e-05f)) {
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
        RotatePair(xAxis, yAxis, edgeLeft, edgeRight, one);
    } else {
        pos = spr->pos;
        dir.x = spr->size.x;
        dir.y = 0.0f;
        span.x = 0.0f;
        span.y = spr->size.y;
    }
    // The shadows: a far one in half black, then a black edge from four sides.
    Set2DTexture((C2DTexture *)view->font->texture);
    // each origin must stay in a block of its own
    {
        CVec2 farOrigin = pos + farShadow;
        Draw2DTexturedStrip(&halfBlack, &farOrigin, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 lowerRight = pos + edgeRight;
        Draw2DTexturedStrip(&black, &lowerRight, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 lowerLeft = pos + edgeLeft;
        Draw2DTexturedStrip(&black, &lowerLeft, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 upperLeft = pos - edgeRight;
        Draw2DTexturedStrip(&black, &upperLeft, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 upperRight = pos - edgeLeft;
        Draw2DTexturedStrip(&black, &upperRight, g_2dCorners, count, g_2dUVs);
    }
    // The text itself, in the colours of its style.
    unsigned char style = view->colourStyle;
    switch (style) {
    case PROMPTSTYLE_PLAIN:
        Draw2DTexturedStrip(&spr->colour, &pos, g_2dCorners, count, g_2dUVs);
        return;
    case PROMPTSTYLE_GOLD:
    case PROMPTSTYLE_SILVER:
    case PROMPTSTYLE_BRONZE:
        PromptGradientQuads(&dir, &span, g_2dUVs, &spr->colour, &pos, g_2dCorners, count, style,
                            (float)view->whiteness * 0.003921569f);
        return;
    case PROMPTSTYLE_RED:
    case PROMPTSTYLE_INFO: {
        CVec4 from, to;
        if (style == PROMPTSTYLE_RED) {
            from.v = g_hudManager.red.v;
            to.v = g_hudManager.yellow.v;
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

// The cosine of each component (carmeshdraw.h's CosV, 0x45910, inlined).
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

// ONLY-MATCHING: accessors for the components of a vector. PromptDrawArriving must reach the components of edgeRight, inv and uv through
// these and not name them itself.
static __forceinline float XOf(const CVec2 &v) { return v.x; }
static __forceinline float YOf(const CVec2 &v) { return v.y; }
static __forceinline void AddX(CVec2 &v, float f) { v.x += f; }
static __forceinline void DivX(CVec2 &v, float f) { v.x /= f; }
static __forceinline void DivY(CVec2 &v, float f) { v.y /= f; }

// FUNCTION: 0x0005b670 PromptDrawArriving
// Draw callback of prompt type 2 (the title of a crash or of bad news, red to yellow; it has no code for gold, silver and
// bronze): while the sprite's animation value t (view +0x0C) is below 1, the glyphs appear left to right (1.5 t of them), a lens bulge sweeps along the text and
// every vertex wobbles by cosines of t and its position (amplitude 0.8 - t); the text is drawn with
// PromptDrawPlain's drop shadow, then a growing (1 + t) ghost copy fading out (alpha 1 - t) in 2D mode 1.
// The colours fade in from white (Lerp(white, c, t)). At t >= 1 it is PromptDrawPlain.
// ONLY-MATCHING: do not add or remove a local, a named constant or an inlined call; the code of the whole function hangs on them.
void PromptDrawArriving(CHudSprite *spr, void *ctx)
{
    CPromptTextView *view = (CPromptTextView *)ctx;
    int count = MeasurePromptText(&spr->size, view);
    if (count == 0)
        return;
    if (view->progress >= 1.0f) {
        PromptDrawPlain(spr, ctx);
        return;
    }
    CVec4 mid, lo;                          // must stay two vectors, as in PromptDrawDissolving
    switch (view->colourStyle) {
    case PROMPTSTYLE_PLAIN:
        mid.v = g_colourWhite.v;
        lo.v = g_colourWhite.v;
        break;
    case PROMPTSTYLE_RED:
        mid.v = g_hudManager.red.v;
        lo.v = g_hudManager.yellow.v;
        break;
    case PROMPTSTYLE_INFO:
        mid.v = kInfoColourLeft.v;
        lo.v = kInfoColourRight.v;
        break;
    }
    mid.v = LerpCall(g_colourWhite, mid, view->progress).v;
    lo.v = LerpCall(g_colourWhite, lo, view->progress).v;
    CVec2 edgeRight(view->scale * krPromptShadowDistance, krPromptShadowDistance);
    edgeRight *= spr->size;
    CVec2 farShadow = edgeRight * 2.777778f;          // 0.1f / krPromptShadowDistance; must stay the number
    float shear = view->scale / spr->size.y * spr->size.x;
    shear = shear * YOf(edgeRight) * -krPromptShearShare;
    CVec2 edgeLeft(shear - XOf(edgeRight), YOf(edgeRight));
    AddX(edgeRight, shear);
    CVec4 black;
    black.v = _mm_setzero_ps();
    black.w = spr->colour.w;
    CVec4 halfBlack = black * krPromptHalfC;
    // The part of the text that has appeared (above 1 once it is all there), and how many letters that is.
    float appeared = view->progress * krPromptSwellScale;
    float grow;
    grow = MinF(1.0f, appeared);
    int quads = (int)((float)((count + 2) / 6) * grow + 0.9f);
    if (quads <= 0)
        return;
    // Move their corners: the bulge about its centre, then the wobble.
    CVec2 centre(spr->size.x, 0.5f);             // centre and inv must stay filled in place, one component after the other
    centre.x *= appeared;
    centre.y *= spr->size.y;
    count = quads * 6 - 2;
    float amp = MaxF(0.8f - view->progress, 0.0f);
    CVec2 inv(1.0f / spr->size.x, 1.0f);
    DivX(inv, view->scale);
    DivY(inv, spr->size.y);
    CVec2 wh(view->scale * spr->size.x, spr->size.y);
    CVec2 *corner = g_2dCorners;
    int j;      // the corner counter; the join fix-ups below also take it (4 after either loop)
    if (count > 0) {
        CVec2 wobbleSize = wh * amp;
        for (int vertex = count; vertex > 0; vertex -= 6) {
            for (j = 0; j < 4; j++) {
                CVec2 fromCentre = *corner - centre;
                fromCentre.x *= inv.x;       // must stay by component, not through the operator
                fromCentre.y *= inv.y;
                float distSq = SquaredLength(fromCentre);
                if (distSq < 2.5600002f) {              // 1.6f * 1.6f and its reciprocal
                    float swell = 1.0f - distSq * 0.390625f;
                    swell = swell * swell * krPromptSwellScale + 1.0f;
                    CVec2 swollen = wh * swell;
                    swollen *= fromCentre;
                    *corner = swollen + centre;
                }
                CVec2 uv = MulInv(*corner, inv);
                CVec4 ang;
                ang.x = PromptEase(view->progress) * 23.0f + XOf(uv) * krPromptSwellScale;
                ang.y = view->progress * 9.0f + YOf(uv) * 4.0f;
                ang.z = view->progress * 7.0f + XOf(uv) * 2.5f;
                ang.w = PromptEase(view->progress) * 19.0f + YOf(uv);
                ang = PromptCos4(ang);  // must go back into the angles
                CVec2 avg(HalfSum(ang.y, ang.x), HalfSum(ang.w, ang.z));
                CVec2 wobble(Get(wobbleSize.x) * avg.x, Get(wobbleSize.y) * avg.y);
                corner->Set(Get(corner->x) + wobble.x, Get(wobble.y) + corner->y);
                corner++;
            }
            corner += 2;
        }
    }
    // GAME BUG (0x5BD36, kept for matching): passes the corner counter (4), not count, so the joins are not updated
    PromptFixStripJoins(j);
    Set2DTexture((C2DTexture *)view->font->texture);
    // each origin must stay in a block of its own
    {
        CVec2 farOrigin = AddXY(spr->pos, farShadow);
        Draw2DTexturedStrip(&halfBlack, &farOrigin, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 lowerRight = AddXY(spr->pos, edgeRight);
        Draw2DTexturedStrip(&black, &lowerRight, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 lowerLeft = AddXY(spr->pos, edgeLeft);
        Draw2DTexturedStrip(&black, &lowerLeft, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 upperLeft = spr->pos - edgeRight;
        Draw2DTexturedStrip(&black, &upperLeft, g_2dCorners, count, g_2dUVs);
    }
    {
        CVec2 upperRight = spr->pos - edgeLeft;
        Draw2DTexturedStrip(&black, &upperRight, g_2dCorners, count, g_2dUVs);
    }
    if (view->colourStyle != PROMPTSTYLE_PLAIN) {
        if (view->colourStyle > PROMPTSTYLE_BRONZE && view->colourStyle <= PROMPTSTYLE_INFO) {
            CVec2 dir(spr->size.x, 0.0f);
            CVec2 span(0.0f, spr->size.y);
            float fade = (float)view->whiteness * 0.003921569f;
            // dir and span in this order, as in PromptDrawPlain (0x5BFCA)
            DrawFadeQuads(&spr->colour, &mid, &lo, &spr->pos, g_2dCorners, g_2dUVs, count, &dir, &span, fade);
        }
    } else {
        Draw2DTexturedStrip(&spr->colour, &spr->pos, g_2dCorners, count, g_2dUVs);
    }
    // the ghost: scaled by 1 + t about the (grown) text centre
    // must stay: the offset in one expression, with the scale written out in it
    CVec2 ghostShift = spr->size * grow * 0.5f * (1.0f - (view->progress + 1.0f));
    float ghostScale = view->progress + 1.0f;
    corner = g_2dCorners;
    for (int vertex = 0; vertex < count; vertex += 6) {
        for (j = 0; j < 4; j++) {
            *corner = ghostShift + *corner * ghostScale;
            corner++;
        }
        corner += 2;
    }
    PromptFixStripJoins(j);     // GAME BUG (0x5C24E): as above
    CVec4 ghost;
    ghost.v = spr->colour.v;
    ghost.w = 1.0f - view->progress;
    Set2DMode(1);
    if (view->colourStyle != PROMPTSTYLE_PLAIN) {
        if (view->colourStyle > PROMPTSTYLE_BRONZE && view->colourStyle <= PROMPTSTYLE_INFO) {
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
    int *w = (int *)this;               // for the members that have no name, and the pairs of words that are one id
    m_state = 0;
    m_mode = 0;
    m_rules[0] = SINGLE_RACE;
    m_rules[1] = MULTI_RACE;
    m_rules[2] = MULTI_RACE;
    m_numOpponents = 5;
    m_numPlayers = 0;
    m_numCars = 4;
    m_pad2C = 0;
    m_slot = 0;
    m_pad34 = 0;
    m_languagePicked = false;
    m_startDamage = 0;
    m_pad20 = 1;
    m_numEvents = 1;
    for (int i = 0; i < kMaxEventCars; i++) {
        m_carClasses[i] = 0;
        m_pad5C[i] = 0;
        m_cars[i].lo = 0;
        m_cars[i].hi = 0;
        m_colours[i] = 0;
    }
    m_region = 0;
    m_padE4 = 0;
    w[0xe8 / 4] = 0;                    // m_track
    w[0xec / 4] = 0;
    m_trafficSet = 0;
    for (int i = 0; i < 5; i++) {
        w[0x118 / 4 + i] = 0;           // m_series and m_pad11C
        m_stages[i] = 0;
        w[0xf0 / 4 + i * 2] = 0;        // m_events[i]
        w[0xf4 / 4 + i * 2] = 0;
    }
    w[0x140 / 4] = 0;                   // m_firstEvent
    w[0x144 / 4] = 0;
    m_pad148 = 0;
    w[0x150 / 4] = 0;                   // these two have no name: no reader found
    w[0x154 / 4] = 2;
    m_takedownTarget = 10;
    m_pad172 = false;
    m_trafficOn = true;
    m_sameCar = false;
    m_twoPlayers = false;
    m_leaveLobby = false;
    float one = 1.0f;
    m_unread[0] = one;
    m_unread[1] = one;
    m_unread[2] = one;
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
