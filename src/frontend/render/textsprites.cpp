// Text drawn as a sprite. First the front end's and the HUD's text (CFeSprite::SetText, upright or italic), then the
// big slanted title text (SetupTextSprite). Both build the glyphs into the 2D library's scratch arrays and draw them
// several times: shadow, outline, gradient, glow.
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
#include "frontend/scrollbar.h"
#include "core/maths.h"
#include "core/conv.h"
#include "vehicle/collisionhull.h"          // Vec4Min
#include "render/graphicsmgr.h"

// FeTextDrawA (0xF7C20) and its strip builder (0xF7710): the italic front-end text. The glyphs go into the 2D
// library's scratch strip (g_2dCorners / g_2dUVs): 4 points per glyph, joined by 2 degenerate points.
#include "frontend/textsprite.h"
#include "core/vec4init.h"
#include "cg1/twod.h"
float MeasureFeText(const unsigned short *text, unsigned char flags);

void FeTextDrawA(CFeSprite *spr, void *ctx);            // 0xF7C20 (with FETEXT_ITALIC)
void FeTextDrawB(CFeSprite *spr, void *ctx);            // 0xF6DC0
void NullFunction();                                    // 0x20CD0

// Componentwise min for SetText. Not collisionhull.h's Vec4Min: the asm must name the reference parameters themselves,
// else SetText takes its parameters in other registers.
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
        fn = (flags & FETEXT_ITALIC) ? FeTextDrawA : FeTextDrawB;
    } else {
        sx = height;
        fn = (PFN_FeSpriteFn)NullFunction;
    }
    CVec4 c;
    if (flags & FETEXT_ONE_COLOUR) {
        c = *colour;
    } else {
        c.x = 1.0f;
        c.y = 1.0f;
        c.z = 1.0f;
        c.w = colour->w;
    }
    Place(*pos, *pivot, CVec2(sx, height), c, fn);
    SFeTextTail *t = (SFeTextTail *)context;
    t->text = text;
    float *inv = &t->invX;              // the (1 / width, 1 / height) pair; must be stored through one pointer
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
    t->glow = 0;
}

// CFont::Find with the character as an int. BuildFeTextRects must use this one.
static __forceinline const CFontGlyph *FeFindGlyphInt(const CFont *font, int c)
{
    const CFontGlyph *glyph = font->buckets[c & 0x7F];
    while (glyph->code != (unsigned short)c && glyph != font->last)
        glyph++;
    return glyph;
}

// FUNCTION: 0x000f6b40 BuildFeTextRects
// The upright text's layout: one axis-aligned rectangle per visible glyph, g_2dCorners[2i] / [2i+1] = min / max corner
// and g_2dUVs the same for the uvs. Returns the glyph count. The order of the declarations must stay.
int BuildFeTextRects(CFeSprite *spr, SFeTextTail *tail)
{
    CONV_STACK(spr);
    CONV_EXPOSE(tail);
    const unsigned short *text = tail->text;
    int ch = *text;
    const CFontGlyph *glyph = FeFindGlyphInt(g_graphicsManager.m_font, ch);
    CVec2 *corner = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    int n = 0;
    CVec2 pos;
    CVec2 ts = g_graphicsManager.m_font->texSize;
    CVec2 scale = spr->size * ts;
    scale.x *= tail->invWidth;
    pos = spr->pos;
    if (!(tail->flags & FETEXT_KEEP_OFFSET))
        pos.x -= glyph->offset.x * scale.x;
    float kern = 0.0f;
    if (tail->flags & FETEXT_NARROW)
        kern = g_graphicsManager.m_font->Find(' ')->advance * scale.x * -0.2f;
    for (;;) {
        if (glyph->uv.x >= 0.0f) {
            CVec2 off = glyph->offset * scale;
            CVec2 tl = pos + off;
            *corner++ = tl;
            *uv++ = glyph->uv;
            CVec2 ext = glyph->uvSize * scale;
            *corner++ = tl + ext;
            *uv++ = glyph->uv + glyph->uvSize;
            n++;
        }
        text++;
        ch = *text;
        if (!(unsigned short)ch)
            return n;
        pos.x = glyph->advance * scale.x + pos.x;
        pos.x += kern;
        glyph = FeFindGlyphInt(g_graphicsManager.m_font, ch);
    }
}
extern CVec2 g_feGlowOffsets[];          // 0x00408FE0 (unit offsets of the glow passes)

// CVec2's component product. ONLY-MATCHING: the volatile read makes the glow loop below load a.x first.
static __forceinline CVec2 MulLeftFirst(const CVec2 &a, const CVec2 &b)
{
    CVec2 r;
    r.x = *(MATCH_VOLATILE const float *)&a.x * b.x;
    r.y = a.y * b.y;
    return r;
}

// FUNCTION: 0x000f6dc0 FeTextDrawB
// Draw callback of the upright text sprites (SetText without FETEXT_ITALIC: the HUD's text). The same
// passes as FeTextDrawA (shadow, outline, letters, glow), drawn as glyph rectangles (Draw2DRects 0x1C7430) instead of
// a slanted strip; the gradient draws each glyph as a 4-point coloured strip (0x1C7960), last glyph first.
void FeTextDrawB(CFeSprite *spr, void *ctx)
{
    // c0 / c1 (the two colours of the gradient) must keep these names here and in the two functions below: longer ones change
    // the code. They must be declared at function level, pts / uv / cols shared by the two gradient arms.
    CVec2 zero(0.0f, 0.0f);
    const CFont *font = g_graphicsManager.m_font;
    SFeTextTail *tail = (SFeTextTail *)ctx;
    float alpha2 = spr->colour.w * spr->colour.w;
    const CVec2 &size = spr->size;
    CVec2 scale = Vec2(*(MATCH_VOLATILE const float *)&size.x * tail->invX, size.y * tail->invY);   // ONLY-MATCHING: size.x read first
    CVec4 c0, c1;
    int count;
    count = BuildFeTextRects(spr, tail);
    Set2DTexture((C2DTexture *)font->texture);
    if (tail->flags & FETEXT_SHADOW) {
        // Must be a CVec4, not a C2DColour: Draw2DRects needs the colour 16-byte aligned (it crashes otherwise).
        CVec4 shadow;
        shadow.y = shadow.x = 0.0f; shadow.z = 0.0f;
        shadow.w = alpha2 * 0.75f;
        DrawRectsRef(&shadow, scale * 2.5f, count);
    }
    if (tail->flags & FETEXT_OUTLINE) {     // four black copies, one per diagonal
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
    // the letters: in one colour, or glyph by glyph with the two colours
    if (tail->flags & FETEXT_ONE_COLOUR) {
        Draw2DRects((const C2DColour *)&spr->colour, &zero, g_2dCorners, count, g_2dUVs);
    } else {
        CVec4 cols[4];
        CVec4 tint = spr->colour * (1.0f / 255.0f);
        c0.x = (float)tail->colour[0];
        c0.y = (float)tail->colour[1];
        c0.z = (float)tail->colour[2];
        c0.w = 255.0f;
        c1.x = (float)tail->colour2[0];
        c1.y = (float)tail->colour2[1];
        c1.z = (float)tail->colour2[2];
        c1.w = 255.0f;
        c0 = c0 * tint;
        c1 = c1 * tint;
        const CVec2 *corner = &g_2dCorners[count * 2];
        const CVec2 *cornerUV = &g_2dUVs[count * 2];
        CVec2 pts[4], uv[4];                    // the glyph's corners: 0 and 3 read back, 1 and 2 mixed from them
        if (tail->flags & FETEXT_ACROSS) {
            float x0 = g_2dCorners[0].x;
            float span = g_2dCorners[2 * count - 1].x - x0;
            x0 -= span * 0.005f;
            float inv = 0.990099f / span;
            do {
                pts[3] = *--corner;
                uv[3] = *--cornerUV;
                pts[0] = *--corner;
                uv[0] = *--cornerUV;
                pts[2].x = pts[3].x;
                pts[2].y = pts[0].y;
                pts[1].x = pts[0].x;
                pts[1].y = pts[3].y;
                uv[2].x = uv[3].x;
                uv[2].y = uv[0].y;
                uv[1].x = uv[0].x;
                uv[1].y = uv[3].y;
                // The points are top left, bottom left, top right, bottom right, but the colours run left, right, left, right
                // (a quirk of the game: the bottom left point gets the right-hand colour, the top right one the left-hand);
                // the points and colours of the vertical arm below are bottom, bottom, top, top.
                cols[0] = Lerp(c0, c1, (pts[0].x - x0) * inv);
                cols[3] = Lerp(c0, c1, (pts[3].x - x0) * inv);
                cols[2].v = cols[0].v;
                cols[1].v = cols[3].v;
                Draw2DColouredVerts(&zero, pts, 4, uv, cols);
            } while (corner > g_2dCorners);
        } else {
            float h = spr->size.y;
            float y0 = spr->pos.y - h * 0.005f;
            float inv = 0.990099f / h;
            do {
                pts[0] = *--corner;
                uv[0] = *--cornerUV;
                pts[3] = *--corner;
                uv[3] = *--cornerUV;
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
            } while (corner > g_2dCorners);
        }
    }
    // the glow: eight faint copies around the letters, added to the picture
    if (tail->glow) {
        CVec4 glow;
        glow.v = spr->colour.v;
        glow.w = (float)tail->glow * (0.2f / 255.0f);
        glow.w *= spr->colour.w;
        // The statements and the order of the factors must stay.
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

// FUNCTION: 0x000f7710 BuildFeTextStrip
// The italic text's layout: one triangle strip through all visible glyphs, each leaning by `shear` around the baseline.
// Four points per glyph; two repeated points join it to the glyph before. Returns the number of points; a string
// longer than the scratch arrays is cut off. The order of the declarations must stay.
int BuildFeTextStrip(CFeSprite *spr, SFeTextTail *tail)
{
    CONV_STACK(tail);
    const unsigned short *text = tail->text;
    CONV_EXPOSE(text);
    const CFont *font = g_graphicsManager.m_font;
    int ch = *text;
    const CFontGlyph *glyph;
    glyph = font->Find(ch);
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
    if (!(flags & FETEXT_KEEP_OFFSET))
        pos.x -= glyph->offset.x * scale.x;
    float kern = 0.0f;
    if (flags & FETEXT_NARROW) {
        kern = font->Find(' ')->advance;
        kern *= scale.x;
        kern *= -0.2f;
    }
    for (;;) {
        if (glyph->uv.x >= 0.0f) {
            if ((unsigned int)count > 0x1F7)   // must be unsigned here, signed in the test below
                return count;
            CVec2 off = glyph->offset * scale;
            CVec2 tl = pos + off;
            CVec2 br = scale * glyph->uvSize + tl;
            float sTop = (baseline - tl.y) * shear;
            float sBot = (baseline - br.y) * shear;
            CVec2 tr = CVec2(br.x + sTop, tl.y);
            CVec2 bl = CVec2(tl.x + sBot, br.y);
            tl.x += sTop;
            br.x += sBot;
            CVec2 uv0 = glyph->uv;
            CVec2 uv1 = glyph->uvSize + uv0;
            CVec2 uvRight = CVec2(uv1.x, uv0.y);
            CVec2 uvBelow = CVec2(uv0.x, uv1.y);
            // the two repeated points that join this glyph to the one before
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
            pts[1] = tr;
            uvs[1] = uvRight;
            pts[2] = bl;
            uvs[2] = uvBelow;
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
        pos.x = glyph->advance * scale.x + pos.x;
        pos.x += kern;
        glyph = font->Find(ch);
    }
}


// Points in g_2dCorners (0x49FAD0). g_2dUVs (0x4A0AB0) follows it directly: a corner's uv is at `corner + 508`, and must be
// reached so.
static const int kFeStripPoints = 508;

// FUNCTION: 0x000f7c20 FeTextDrawA
// Draw callback of the italic text sprites (SetText with FETEXT_ITALIC; ctx = the text tail at +0x20): the shadow, the
// outline, the letters and the glow.
void FeTextDrawA(CFeSprite *spr, void *ctx)
{
    // c0 / c1 must be declared at function level, one `off` for both shadow passes.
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
    if (tail->flags & FETEXT_SHADOW) {
        shadow.w = alpha2 * 0.75f;
        off = scale * 2.5f;
        DrawStripRef(&shadow, off, count);
    }
    if (tail->flags & FETEXT_OUTLINE) {     // four black copies, one per diagonal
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
    // the letters: in one colour, or glyph by glyph with the two colours
    if (tail->flags & FETEXT_ONE_COLOUR) {
        Draw2DTexturedStrip(&spr->colour, &zero, g_2dCorners, count, g_2dUVs);
    } else {
        CVec4 tint = spr->colour * (1.0f / 255.0f);
        c0.x = (float)tail->colour[0];
        c0.y = (float)tail->colour[1];
        c0.z = (float)tail->colour[2];
        c0.w = 255.0f;
        c1.x = (float)tail->colour2[0];
        c1.y = (float)tail->colour2[1];
        c1.z = (float)tail->colour2[2];
        c1.w = 255.0f;
        c0 = c0 * tint;
        c1 = c1 * tint;
        CVec2 *corners = g_2dCorners + count + 2;
        if (tail->flags & FETEXT_ACROSS) {
            float x0 = g_2dCorners[2].x;
            float span = g_2dCorners[count - 3].x - x0;
            x0 -= span * 0.005f;
            float inv = 0.990099f / span;
            do {
                corners -= 6;
                CVec4 cols[4];
                cols[0] = Lerp(c0, c1, (corners[0].x - x0) * inv);
                cols[1] = Lerp(c0, c1, (corners[1].x - x0) * inv);
                cols[2] = Lerp(c0, c1, (corners[2].x - x0) * inv);
                cols[3] = Lerp(c0, c1, (corners[3].x - x0) * inv);
                Draw2DColouredVerts(&zero, corners, 4, corners + kFeStripPoints, cols);
            } while (corners > g_2dCorners);
        } else {
            float h = spr->size.y;
            float y0 = spr->pos.y - h * 0.005f;
            do {
                corners -= 6;
                CVec4 cols[4];
                cols[0] = Lerp(c0, c1, (corners[0].y - y0) * (0.990099f / h));    // the quotient must be written at each use
                cols[2] = Lerp(c0, c1, (corners[2].y - y0) * (0.990099f / h));
                cols[1].v = cols[0].v;
                cols[3].v = cols[2].v;
                Draw2DColouredVerts(&zero, corners, 4, corners + kFeStripPoints, cols);
            } while (corners > g_2dCorners);
        }
    }
    // the glow: eight faint copies around the letters, added to the picture
    if (tail->glow) {
        CVec4 glow;
        glow.v = spr->colour.v;
        glow.w = (float)tail->glow * (0.2f / 255.0f);
        glow.w *= spr->colour.w;
        // The statements and the order of the factors must stay.
        scale = scale * spr->size;
        scale = scale * 0.06f;
        scale.x *= tail->invWidth;
        Set2DMode(1);
        for (int i = 0; i < 8; i++)
            DrawStripRef(&glow, scale * g_feGlowOffsets[i], count);
        Set2DMode(0);
    }
}

// ==== data this file owns ====
// (none: g_feGlowOffsets (0x408FE0) belongs to textwidth.cpp)
// ==== end of data ====

// ---- The title text ----
const float krTitleShear            = 0.2f;                             // the letters lean by a fifth of their height
const float krTitleShadowWidth      = 0.07f;                            // the shadow's size, a share of the letters' height
const float krTitleFaceShiftFirst         = -0.005f;                          // the red face's shift at the first letter and at the last
const float krTitleFaceShiftLast   = -0.05f;
const float krTitleFullScale        = 1.0f;                             // no reader is known
const float krTitleKerning          = -0.2f;                            // the title's letters stand closer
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

// Must be `extern`: it decides the order of a product in DrawTextSpriteCb.
extern const float krTextEdgeSize = krTitleShadowWidth * 0.45f;         // 0x00572528 0.0315
const float krTextGlowLeft = krTitleShadowWidth * 0.32f;                // 0x0057254C 0.0224
const float krTitleGlowDown = krTitleShadowWidth * 0.16f;               // 0x00572530 0.0112
const CVec4F kTitleTop(krTitleTopRed, krTitleTopGreen, krTitleTopBlue, 1.0f); // 0x004090C0
const CVec4F kTitleBottom(krTitleBottomRed, krTitleBottomGreen, krTitleBottomBlue, 1.0f); // 0x004090D0
const CVec4F kTitleLightTop(krTitleLightTopRed, krTitleLightTopGreen, krTitleLightTopBlue, 1.0f); // 0x004090E0
const CVec4F kTitleLightBottom(krTitleLightBottomRed, krTitleLightBottomGreen, krTitleLightBottomBlue, 1.0f); // 0x004090F0
const CVec4F kTitleGlowTop(krTitleLightTopRed - krTitleTopRed, krTitleLightTopGreen - krTitleTopGreen, krTitleLightTopBlue - krTitleTopBlue, 1.0f); // 0x00409100 taken away in the last pass: the lighter colours less the face's
const CVec4F kTitleGlowBottom(krTitleLightBottomRed - krTitleBottomRed, krTitleLightBottomGreen - krTitleBottomGreen, krTitleLightBottomBlue - krTitleBottomBlue, 1.0f); // 0x00409110

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants333(float r) { return r * krTitleFullScale; }
void DrawTextSpriteCb(CTextSprite *spr, void *ctx);     // 0xF8B90

// FUNCTION: 0x000f8480
// The width of a title string at height 1 (0 when no glyph is visible). It measures with the ordinary font m_font (0xF848B),
// although DrawTextSpriteCb draws the title with m_fontTitle (0xF8BA1): the width comes out up to a tenth
// too large, in the game too. Only the name of the menu at the left of the heading is measured here.
float MeasureFontText(const wchar_t *text)
{
    CFont *font = g_graphicsManager.m_font;
    const CFontGlyph *glyph = font->Find(' ');
    float kern = krTitleKerning * glyph->advance;
    glyph = font->Find(*text);
    bool first = glyph->uv.x >= 0.0f;
    float sum = 0.0f - glyph->offset.x;
    bool visible = first;
    text++;
    for (; *text; ++text) {
        sum = sum + kern + glyph->advance;
        glyph = font->Find(*text);
        visible = visible || (0.0f <= glyph->uv.x);
    }
    // `result` must be declared here, and the texture size copied into a temporary, not a named local.
    float result = 0.0f;
    if (visible) {
        result = CVec2(font->texSize).x * (glyph->offset.x + glyph->uvSize.x + sum);
    }
    return result;
}

// FUNCTION: 0x000f8590
// Makes `spr` a title text of height `h`, placed at pos - pivot * size; a text wider than maxWidth is squeezed.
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

// As kFeStripPoints above.
static const int kTextStripPoints = 508;

// The text tail at sprite +0x20 (the draw callback's ctx).
struct STextSpriteTail
{
    const wchar_t *text;                // +0x00
    float          uScale;              // +0x04
    float          shrink;              // +0x08
};

// As FeFindGlyphInt above.
static __forceinline const CFontGlyph *FindGlyphInt(const CFont *font, int c)
{
    const CFontGlyph *glyph = font->buckets[c & 0x7F];
    while (glyph->code != (unsigned short)c && glyph != font->last)
        glyph++;
    return glyph;
}

// FUNCTION: 0x000f86a0 BuildTextSpriteStrip
// The title text's layout: as BuildFeTextStrip, with its own font and lean. Returns the number of strip points.
int BuildTextSpriteStrip(CTextSprite *spr, STextSpriteTail *tail, CFont *font)
{
    CONV_STACK(tail);
    CONV_STACK(font);
    const wchar_t *text = tail->text;
    CONV_EXPOSE(text);
    int ch = *text;
    const CFontGlyph *glyph = FindGlyphInt(font, ch);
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
    pos.x = pos.x - glyph->offset.x * scale.x;
    float kern = font->Find(' ')->advance;
    kern *= scale.x;
    kern *= krTitleKerning;
    for (;;) {
        if (glyph->uv.x >= 0.0f) {
            if ((unsigned int)count > 0x1F7)    // must be unsigned here, signed in the test below
                return count;
            CVec2 off = glyph->offset * scale;
            CVec2 tl = pos + off;
            CVec2 br = scale * glyph->uvSize + tl;
            float sTop = (baseline - tl.y) * shear;
            float sBot = (baseline - br.y) * shear;
            CVec2 tr = CVec2(br.x + sTop, tl.y);
            CVec2 bl(tl.x + sBot, br.y);
            tl.x += sTop;
            br.x += sBot;
            CVec2 uv0 = glyph->uv;
            CVec2 uv1 = glyph->uvSize + uv0;
            CVec2 uvRight(uv1.x, uv0.y);
            CVec2 uvBelow(uv0.x, uv1.y);
            // the two repeated points that join this glyph to the one before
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
            pts[1] = tr;
            uvs[1] = uvRight;
            pts[2] = bl;
            uvs[2] = uvBelow;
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
        pos.x = glyph->advance * scale.x + pos.x;
        pos.x += kern;
        glyph = FindGlyphInt(font, ch);
    }
}

// FUNCTION: 0x000f8b90 DrawTextSpriteCb
// Draw callback of the title text: four black copies at small offsets (scaled by krTextEdgeSize) as an outline, then
// three passes with a vertical gradient, each from the last glyph to the first: the red face (kTitleTop ..), its shift
// growing from `shiftFirst` at the first letter to `shiftLast` at the last; the lighter letters over it; and the difference of the two,
// shifted a little right and down and taken away from the picture (Set2DMode(2) subtracts), which leaves a light edge.
void DrawTextSpriteCb(CTextSprite *spr, void *ctx)
{
    STextSpriteTail *tail = (STextSpriteTail *)ctx;
    CVec2 dims(spr->size.x * tail->uScale, spr->size.y);
    CFont *font = g_graphicsManager.m_fontTitle;
    CVec4 black;
    black.v = _mm_setzero_ps();
    CVec2 offs[4];
    int count = BuildTextSpriteStrip(spr, tail, font);
    float edgeSize = krTextEdgeSize;
    float slant = edgeSize * krTitleKerning;           // must be two steps
    slant *= dims.x;
    C2DTexture *tex = (C2DTexture *)font->texture;
    offs[0] = dims * CVec2(edgeSize, edgeSize);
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
        CVec2 shiftLast, shiftFirst;
        CVec4 topColour, bottomColour;
        if (pass == 0) {
            topColour.v = kTitleTop.v;
            bottomColour.v = kTitleBottom.v;
            shiftFirst.Set(krTitleFaceShiftFirst, 0.0f);
            shiftLast.Set(krTitleFaceShiftLast, 0.0f);
        } else if (pass == 1) {
            topColour.v = kTitleLightTop.v;
            bottomColour.v = kTitleLightBottom.v;
            shiftFirst.Set(0.0f, 0.0f);
            shiftLast.Set(0.0f, 0.0f);
        } else if (pass == 2) {
            topColour.v = kTitleGlowTop.v;
            bottomColour.v = kTitleGlowBottom.v;
            Set2DMode(2);
            shiftFirst.Set(krTextGlowLeft, krTitleGlowDown);
            shiftLast = shiftFirst;
        }
        shiftFirst.x *= dims.x; shiftFirst.y *= dims.y;
        shiftLast.x *= dims.x; shiftLast.y *= dims.y;
        CVec2 *corners = g_2dCorners + count + 2;
        topColour.v = _mm_mul_ps(topColour.v, spr->colour.v);
        bottomColour.v = _mm_mul_ps(bottomColour.v, spr->colour.v);
        CVec2 shiftGrowth;
        shiftGrowth = shiftLast - shiftFirst;
        do {
            corners -= 6;
            float t = (corners[0].x - x0) * invW;
            CVec2 origin = shiftFirst + shiftGrowth * t;
            CVec4 cols[4];
            cols[0] = Lerp(topColour, bottomColour, (corners[0].y - y0) * invH);
            cols[2] = Lerp(topColour, bottomColour, (corners[2].y - y0) * invH);
            cols[1].v = cols[0].v;
            cols[3].v = cols[2].v;
            Draw2DColouredVerts(&origin, corners, 4, corners + kTextStripPoints, cols);
        } while (corners > g_2dCorners);
    }
    Set2DMode(0);
}
