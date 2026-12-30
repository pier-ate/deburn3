// A sprite of the front end: two horizontal arrows that point at each other from both sides, with a gap for the text
// between them, and fade away towards the outer ends.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/inobject.h"
#include "frontend/barsprites.h"
#include "cg1/twod.h"
#include "frontend/scrollbar.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
#include "render/texrect.h"
CVec2 g_barTipSize(12.5f, 14.0f);       // 0x00409880
const float krBarTextureWidth = 32.0f;
const float krBarTextureHeight = 32.0f;

const CTexRect kBarUV(13.5f / krBarTextureWidth, 1.0f / krBarTextureHeight, 14.5f / krBarTextureWidth, (g_barHeight + 1.0f) / krBarTextureHeight); // 0x00572848 the last column of the arrow, for the body
const CTexRect kTipUV(1.0f / krBarTextureWidth, 1.0f / krBarTextureHeight, (g_barTipWidth + 1.0f) / krBarTextureWidth, (g_barHeight + 1.0f) / krBarTextureHeight); // 0x00572868 the arrow's tip

// FUNCTION: 0x000fb810 ?SetupBar@CFeSpriteSetup@@
// Sets up the pair of arrows, `width` wide in all: `a` = where the left arrow's tip ends, `b` = the gap between the tips.
void CFeSpriteSetup::SetupBar(const CVec2 *anchor, const CVec2 *pivot, float width, float a, float b, const CVec4 *colour)
{
    CVec2 size(width, g_barHeight);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    *(float *)&drawData = a;
    drawParam = b;
    pos = *anchor - *pivot * size;
    this->size = size;
    this->colour = *colour;
    draw = DrawFeBar;
}


// 0x001C7960 (render2d/batch2d): draws `count` vertices with per-vertex colours.
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *points, int count, const CVec2 *uvs,
                         const CVec4 *colours);

// Some drivers under harness/frontend include this file next to a DrawFeBar of their own; they define
// B3_NET005_DRAWFEBAR_STANDIN before the include. The game's build never does.
#ifndef B3_NET005_DRAWFEBAR_STANDIN
// The arrow tip's size on the screen; `s` is the size of one pixel in the sprite's present scale.
static __forceinline CVec2 ArrowSize(const CVec2 &s)
{
    CVec2 r;
    r.x = s.x * g_barTipWidth;              // must be the variable, not 12.5f

    r.y = s.y * g_barHeight;
    return r;
}

// FUNCTION: 0x000fb900 ?DrawFeBar@@YAXPAUCFeSpriteDef@@PAX@Z
// Draw callback of the bar sprite: the left arrow from the left edge (transparent there) to its tip, then the right
// one, whose tip points left, to the right edge. Which corners are set as a whole, which field by field and in which
// order must stay.
void DrawFeBar(CFeSpriteDef *spr, void *ctx)
{
    const float *c = (const float *)ctx;
    CVec2 barSize = spr->size * *(const CVec2 *)c;  // one pixel, not the bar: the size now times 1 / the size at the set-up
    const CVec2 &scaled = barSize;          // ONLY-MATCHING: must be read through a reference
    CVec2 arrow = ArrowSize(scaled);
    CVec2 head(c[2] * scaled.x, spr->size.y);
    CVec2 tail(c[3] * scaled.x, 0.0f);
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feSharedIconTextures[0]);
    CVec4 *colours = (CVec4 *)g_2dCorners;
    colours[0] = spr->colour;
    colours[1] = spr->colour;
    colours[2] = spr->colour;
    colours[3] = spr->colour;
    colours[4] = spr->colour;
    colours[4].w = 0.0f;
    colours[5] = colours[4];
    CVec2 *uvs = &g_2dCorners[18];
    uvs[0] = kTipUV.uv0;
    uvs[1].x = kTipUV.uv0.x;
    uvs[1].y = kTipUV.uv1.y;
    uvs[2].x = kTipUV.uv1.x;
    uvs[2].y = kTipUV.uv0.y;
    uvs[3] = kTipUV.uv1;
    uvs[4].x = kBarUV.uv1.x;
    uvs[4].y = kBarUV.uv0.y;
    uvs[5] = kBarUV.uv1;
    CVec2 *pts = &g_2dCorners[12];
    pts[4] = spr->pos;
    pts[1] = spr->pos + head;
    pts[0].x = pts[1].x;
    pts[0].y = pts[4].y;
    pts[5].Set(pts[4].x, pts[1].y);
    pts[2] = pts[1] - arrow;
    pts[3].x = pts[2].x;
    pts[3].y = pts[1].y;
    Draw2DColouredVerts(&origin, pts, 6, uvs, colours);
    pts[0] += tail;
    pts[1] += tail;
    pts[3] = arrow + pts[0];
    pts[2].Set(pts[3].x, pts[0].y);
    pts[5] = spr->size + spr->pos;
    pts[4].Set(pts[5].x, pts[0].y);
    Draw2DColouredVerts(&origin, pts, 6, uvs, colours);
}
#endif

