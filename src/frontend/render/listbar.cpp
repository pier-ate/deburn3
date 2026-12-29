// Draw callbacks of two front-end sprites: a textured quad with a vertical fade, and the row bar of a list (a strip with
// two end caps).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krTabHeight     = 32.0f;
const float krTabLeftWidth  = 38.0f;                                    // the caps of the small bar: left, right (the large one's: krWideTab..)
const float krTabRightWidth = 17.0f;

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/inobject.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"        // FELISTBAR_
#include "cg1/twod.h"
#include "frontend/fefade.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krTabBorder           = 2.0f;
const float krTabTextureWidth     = 64.0f;
const float krWideTabTextureWidth = 128.0f;
const float krWideTabRightWidth   = 22.0f;
const float krWideTabLeftWidth    = 49.0f;
const float krWideTabStart        = 22.0f;
const float krWideTabMargin       = 22.0f;

const CVec2 kTabOrigin(0.0f, 0.0f);                                     // 0x004A35E0
const CVec2 kTabTexture(64.0f, 32.0f);                                  // 0x00409300
const CVec2 kTabCapTop(0.0f, 0.0f);                                     // 0x004A35E8
const float krTabHeightX = krTabBorder * 2.0f;                          // 0x00572618 4
const CVec2 kTabCapBottom(krTabLeftWidth / kTabTexture.x, 1.0f);        // 0x00409308 0.59375
const CVec2 kTabMiddleTop(krTabLeftWidth / kTabTexture.x, 0.0f);        // 0x004A35F0 0.59375
const CVec2 kTabMiddleBottom((krTabTextureWidth - krTabRightWidth - 1.0f) / kTabTexture.x, 1.0f); // 0x00409310 0.71875
const CVec2 kTabEndTop((krTabTextureWidth - krTabRightWidth) / kTabTexture.x, 0.0f); // 0x004A35F8 0.734375
const CVec2 kTabEndBottom(1.0f, 1.0f);                                  // 0x00409318
const CVec2 kWideTabTexture(128.0f, 64.0f);                             // 0x00409320
const CVec2 kWideTabCapTop(krWideTabStart / krWideTabTextureWidth, 0.0f); // 0x00409328
const CVec2 kWideTabCapBottom((krWideTabRightWidth + krWideTabLeftWidth) / kWideTabTexture.x, 1.0f); // 0x00409330 0.554688
const CVec2 kWideTabMiddleTop((krWideTabRightWidth + krWideTabLeftWidth) / kWideTabTexture.x, 0.0f); // 0x004A3600 0.554688
const CVec2 kWideTabMiddleBottom((krWideTabTextureWidth - krWideTabStart - krWideTabMargin) / kWideTabTexture.x, 1.0f); // 0x00409338 0.65625
const CVec2 kWideTabEndTop((krWideTabTextureWidth - krWideTabStart - krWideTabMargin) / kWideTabTexture.x, 0.0f); // 0x004A3608 0.65625
const CVec2 kWideTabEndBottom((krWideTabTextureWidth - krWideTabMargin) / krWideTabTextureWidth, 1.0f); // 0x00409340

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants336(float r) { return r * krTabHeight; }

// FUNCTION: 0x000f9650
// DrawFeQuad with the picture of the menus' background.
void DrawFeBackgroundQuad(CFeQuad *quad, void *ctx)
{
    Set2DTexture(g_feIconTextures[FEICON_BACKGROUND]);
    DrawFeQuad(quad, ctx);
}

// FUNCTION: 0x000f96a0
// DrawFeQuad with the picture of the grid.
void DrawFeGridQuad(CFeQuad *quad, void *ctx)
{
    Set2DTexture(g_feIconTextures[FEICON_GRID]);
    DrawFeQuad(quad, ctx);
}

// FUNCTION: 0x000f96f0
// The resolved rectangle (pos, size, colour at +0x10) as a 4-point strip with the uv rectangle of ctx
// (uv0, uv1) and a vertical alpha ramp: the top edge's alpha is scaled by ctx a0, the bottom's by a1.
// The corners must be CVec2 copies, not float scalars, and the two scale vectors must stay in their blocks.
void DrawFeQuad(CFeQuad *quad, void *ctx)
{
    // What the two arguments point to, as the comment above says.
    struct SQuad { CVec2 pos; CVec2 size; CVec4 colour; };
    struct SQuadUV { CVec2 uv0; CVec2 uv1; float a0, a1; };
    const SQuad *rect = (const SQuad *)quad;
    const SQuadUV *picture = (const SQuadUV *)ctx;
    CVec4 top, bottom;
    {
        CVec4 fade;
        fade.x = 1.0f; fade.y = 1.0f; fade.z = 1.0f; fade.w = picture->a0;
        top = rect->colour * fade;
    }
    {
        CVec4 fade;
        fade.x = 1.0f; fade.y = 1.0f; fade.z = 1.0f; fade.w = picture->a1;
        bottom = rect->colour * fade;
    }
    CVec2 pts[4];
    pts[0] = rect->pos;
    pts[3] = rect->size + rect->pos;
    pts[1].x = pts[0].x;
    pts[1].y = pts[3].y;
    pts[2].x = pts[3].x;
    pts[2].y = pts[0].y;
    CVec2 uvs[4];
    uvs[0] = picture->uv0;
    uvs[3] = picture->uv1;
    uvs[1].x = uvs[0].x;
    uvs[1].y = uvs[3].y;
    uvs[2].x = uvs[3].x;
    uvs[2].y = uvs[0].y;
    CVec4 colours[4];
    colours[0] = top;
    colours[2] = top;
    colours[1] = bottom;
    colours[3] = bottom;
    CVec2 origin(0.0f, 0.0f);
    Draw2DColouredVerts(&origin, pts, 4, uvs, colours);
}

// The bar's two textures. Its uv corners are the constants above, per size: left cap, middle, right cap.
#define g_feTabTexLarge IN_OBJECT(g_carSlots, 0x5b4, C2DTexture **)  // 0x004645CC (g_carSlots+0x5B4)
#define g_feTabTexSmall IN_OBJECT(g_carSlots, 0x6ac, C2DTexture **)  // 0x004646C4 (g_carSlots+0x6AC)
#include "core/vec2init.h"

// The uvs of the ten strip vertices (bottom, top per column): left cap, the two middle columns with one
// u, the right cap (or the middle's u again when the panel has no end cap).
static __forceinline void SetFeTabColumn(CVec2 *uv, float u, float bottom, float top)
{
    uv[0].x = u;
    uv[0].y = bottom;
    uv[1].x = u;
    uv[1].y = top;
}

static __forceinline void SetFeTabUVs(CVec2 *uv, const CVec2 &capTL, const CVec2 &capBR, const CVec2 &midB,
                                      const CVec2 &midT, const CVec2 &endB, const CVec2 &endT, unsigned int flags)
{
    SetFeTabColumn(&uv[0], capTL.x, capBR.y, capTL.y);
    SetFeTabColumn(&uv[2], capBR.x, capBR.y, capTL.y);
    SetFeTabColumn(&uv[4], midB.x, midB.y, midT.y);
    SetFeTabColumn(&uv[6], midB.x, midB.y, midT.y);
    if (flags & FELISTBAR_END)
        SetFeTabColumn(&uv[8], endB.x, endB.y, endT.y);
    else
        SetFeTabColumn(&uv[8], midB.x, midB.y, midT.y);
}

// FUNCTION: 0x000f9850
// The list widget's row bar (the sprite draw callback CB3TabbedDisplayComponent::Select 0xEAA10 and 0xC5E55 store at
// +0x3C) as one 10-vertex strip: a left cap, a middle stretched over two columns, a right cap.
// ctx = its FELISTBAR_ flags; the large size has caps 49 and 22 wide and its own texture.
// The middle's width must be written out in both sums.
void FeDrawListBar(CFeSpriteDef *spr, void *ctx)
{
    const CFeSpriteDef *bar = spr;
    unsigned int flags = *(const unsigned int *)ctx;
    // Both arms must set both colours.
    CVec4 edge, centre;
    if (flags & FELISTBAR_BRIGHT) {
        edge = g_frontEndShared.m_panelWide * bar->colour;
        centre = g_frontEndShared.m_panelA * bar->colour;
    } else {
        edge = g_frontEndShared.m_panelWide * bar->colour;
        centre = edge;
    }
    float left, right;
    if (flags & FELISTBAR_LARGE) {
        left = krWideTabLeftWidth;
        right = krWideTabRightWidth;
    } else {
        left = krTabLeftWidth;
        right = krTabRightWidth;
    }
    CVec2 pts[10];
    pts[1] = bar->pos;
    pts[0].x = pts[1].x;
    pts[0].y = bar->size.y + pts[1].y;
    pts[2].x = pts[0].x + left;
    pts[2].y = pts[0].y;
    pts[3].x = pts[2].x;
    pts[3].y = pts[1].y;
    pts[4].x = (bar->size.x - left - right) * 0.5f + pts[2].x;
    pts[4].y = pts[0].y;
    pts[5].x = pts[4].x;
    pts[5].y = pts[1].y;
    pts[6].x = (bar->size.x - left - right) * 0.5f;
    pts[6].x += pts[4].x;
    pts[6].y = pts[0].y;
    pts[7].x = pts[6].x;
    pts[7].y = pts[1].y;
    pts[8].x = pts[6].x + right;
    pts[8].y = pts[0].y;
    pts[9].x = pts[8].x;
    pts[9].y = pts[1].y;
    CVec2 uvs[10];
    if (flags & FELISTBAR_LARGE)
        SetFeTabUVs(uvs, kWideTabCapTop, kWideTabCapBottom, kWideTabMiddleBottom, kWideTabMiddleTop, kWideTabEndBottom, kWideTabEndTop,
                    flags);
    else
        SetFeTabUVs(uvs, kTabCapTop, kTabCapBottom, kTabMiddleBottom, kTabMiddleTop, kTabEndBottom, kTabEndTop,
                    flags);
    CVec4 colours[10];
    colours[0] = edge;
    colours[1] = edge;
    colours[2] = edge;
    colours[3] = centre;
    colours[4] = centre;
    colours[5] = centre;
    colours[6] = centre;
    colours[7] = edge;
    colours[8] = edge;
    colours[9] = edge;
    if (flags & FELISTBAR_LARGE)
        Set2DTexture(g_feTabTexLarge);
    else
        Set2DTexture(g_feTabTexSmall);
    Draw2DColouredVerts(&kTabOrigin, pts, 10, uvs, colours);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
// ==== end of data ====
