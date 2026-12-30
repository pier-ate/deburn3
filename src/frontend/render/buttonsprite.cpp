// The controller button pictures of the front-end (CB3Button2dObject in the PS2 version's symbols).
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
#include "frontend/feicons.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order.
const float krButton2dObjectL2ImageSizeX = 128.0f;                      // the glyph texture (the PS2 map's names)
const float krButton2dObjectL2ImageSizeY = 64.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants328(float r) { return r * krButton2dObjectL2ImageSizeX + r * krButton2dObjectL2ImageSizeY; }

// ONLY-MATCHING: a call the compiler drops (every caller passes false). InitFeGlyphUvs (0xF2010) must have a second caller
// besides 0x63050; the original probably had one that left no code, where is not known.
static __forceinline void RebuildGlyphUvs(bool rebuild) { if (rebuild) InitFeGlyphUvs(); }

// Written after CB3MenuImageUVs::_CalculateUV(float x 6, unsigned int) of the PS2 version's symbols, which do not say what
// the parameters are. The two flag tests must stay.
struct CMenuImageUVs : CFeUvRect
{
    __forceinline void CalculateUV(float x, float y, float w, float h, float imageW, float imageH, unsigned int mirror)
    {
        u0 = x / imageW;
        v0 = y / imageH;
        u1 = (x + w) / imageW;
        v1 = (y + h) / imageH;
        // mirroring is our reading of the unsigned parameter; every call here passes 0
        if (mirror & 1) { float t = u0; u0 = u1; u1 = t; }
        if (mirror & 2) { float t = v0; v0 = v1; v1 = t; }
    }
};

// FUNCTION: 0x000f2010 InitFeGlyphUvs
// Converts the glyph pixel rectangles (position + size, 128x64 texture) to UVs (PS2: CB3Button2dObject::Construct).
// ONLY-MATCHING: both `imageSize` and the dropped call in RebuildGlyphUvs must stay.
void InitFeGlyphUvs()
{
    // Must be plain numbers, not the two constants above.
    CVec2 imageSize(128.0f, 64.0f);
    for (int i = 0; i < 11; i++) {
        CMenuImageUVs a, b;
        a.CalculateUV(g_feGlyphPosA[i].x, g_feGlyphPosA[i].y, g_feGlyphSizeA[i].x, g_feGlyphSizeA[i].y, imageSize.x, imageSize.y, 0);
        g_feGlyphUvA[i] = a;
        b.CalculateUV(g_feGlyphPosB[i].x, g_feGlyphPosB[i].y, g_feGlyphSizeB[i].x, g_feGlyphSizeB[i].y, imageSize.x, imageSize.y, 0);
        g_feGlyphUvB[i] = b;
    }
}

// FUNCTION: 0x000f2140 ?SetupButton@CFeSpriteDef@@QAEXPBUCVec2@@0H@Z
// Makes this sprite the picture of button `id`, in its own size, with `pivot` (0..1) at `anchor`. The ids are the places along
// the bar of prompts (widgets/prompts.cpp), so several have the same picture: 0 = B, 1 = A, 2 = START, 3, 6, 7 and 10 = X, 4, 8
// and 9 = Y, 5 = the button that changes the voice output.
void CFeSpriteDef::SetupButton(const CVec2 *anchor, const CVec2 *pivot, int id)
{
    CVec2 glyph = g_feButtonSizes[id];
    // The bytes at +0x20 are the draw callback's context (DrawFeButtonSprite reads them as a CFeButtonCtx).
    // Both members must be written through this pointer, scale first.
    CFeButtonCtx *c = (CFeButtonCtx *)&invSize;
    c->scale = CVec2(1.0f / glyph.x, 1.0f / glyph.y);
    c->glyph = id;
    pos = *anchor - *pivot * glyph;
    size = glyph;
    colour = g_frontEndShared.m_white;
    draw = DrawFeButtonSprite;
    RebuildGlyphUvs(false);         // ONLY-MATCHING: see the helper
}

// FUNCTION: 0x000f2220 DrawFeButtonSprite
// Draws a button glyph: the full rect with UV set B in the prompts' colour, then, inset by half the difference of the two sets'
// sizes, set A in the sprite's own colour. The two sets are equal, so that the second covers the first.
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctxp)
{
    // ONLY-MATCHING: the macro in place of a local, the sprite's copies s / sA / sB and the chain of pointers to the corners.
#define ctx ((CFeButtonCtx *)ctxp)
    CVec4 colour;
    CFeSpriteDef *s = spr;
    colour.v = _mm_mul_ps(g_frontEndShared.m_promptColour.v, spr->colour.v);
    // must be one expression
    CVec2 inset = ((g_feGlyphSizeB[ctx->glyph] - g_feGlyphSizeA[ctx->glyph]) * (s->size * ctx->scale)) * 0.5f;
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feButtonTexture);
    {
        CVec2 corners[2];
        corners[0] = s->pos;
        {
            CVec2 *c2 = corners;
            CVec2 *c1 = c2;
            {
                CVec2 *c = c1;
                c[1] = s->pos + s->size;
            }
        }
        CFeSpriteDef *sA = s;
        Draw2DRects((const C2DColour *)&colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvB[ctx->glyph]);
        CFeSpriteDef *sB = s;
        corners[0] = inset + sB->pos;
        corners[1] = (sA->pos + s->size) - inset;
        Draw2DRects((const C2DColour *)&s->colour, &origin, corners, 1, (const CVec2 *)&g_feGlyphUvA[ctx->glyph]);
    }
#undef ctx
}

// ==== data this file owns ====
// The tables must be made with constructors.
CVec2 g_feButtonSizes[11] = {                            // 0x00408BA0
    CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(30.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(18.0f, 18.0f),
    CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f), CVec2(24.0f, 24.0f),
};
CVec2 g_feGlyphSizeA[11] = {                             // 0x00408BF8
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(43.0f, 31.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
};
CVec2 g_feGlyphPosA[11] = {                              // 0x00408C50
    CVec2(1.0f, 1.0f), CVec2(31.0f, 1.0f), CVec2(83.0f, 31.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(1.0f, 33.0f),
    CVec2(61.0f, 1.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(61.0f, 1.0f),
};
CVec2 g_feGlyphSizeB[11] = {                             // 0x00408CA8
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(43.0f, 31.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
    CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f), CVec2(28.0f, 28.0f),
};
CVec2 g_feGlyphPosB[11] = {                              // 0x00408D00
    CVec2(1.0f, 1.0f), CVec2(31.0f, 1.0f), CVec2(83.0f, 31.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(1.0f, 33.0f),
    CVec2(61.0f, 1.0f), CVec2(61.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(91.0f, 1.0f), CVec2(61.0f, 1.0f),
};
CFeUvRect g_feGlyphUvB[11];                              // 0x00572218
CFeUvRect g_feGlyphUvA[11];                              // 0x005722D8
// ==== end of data ====
