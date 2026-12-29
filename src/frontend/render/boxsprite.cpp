// The front-end's box sprite: a filled rectangle with bevelled edges and a drop shadow. The names call it a "text sprite".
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
const float krBoxBevelPixels = 2.0f;
const float krBoxBevelBlend  = 0.2f;

const float krBoxBevelThickness = krBoxBevelPixels * 0.5f;              // 0x005726C8 1

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// It stands in DrawFeTextSprite as a plain number (0.2f) and must stay so.
inline float UnplacedConstants338(float r) { return r * krBoxBevelBlend; }

// FUNCTION: 0x000f9c00
// Makes this sprite a box of `size` with `pivot` (0..1) at `anchor`. `flags` = FEBOX_, `shadow` = the shadow's offset in
// pixels (one is added).
void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int flags,
                             float shadow)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    drawData = flags;
    drawParam = shadow + 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_frontEndShared.m_white;
    draw = DrawFeTextSprite;
}

#include "cg1/twod.h"
#include "cg1/fenode.h"                 // Draw2DFlatRects

void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);   // 0x1C7EC0

#include "core/vec4init.h"
extern SVec4Init g_feBoxShadesData[];  // 0x004094A0 (per-corner alpha of the fill: .5 .96 .57 1)
#define g_feBoxShades ((CVec4 *)g_feBoxShadesData)
extern SVec4Init g_feBoxShadowData;  // 0x004094E0 (0 0 0 .35)
#define g_feBoxShadow ((CVec4 &)g_feBoxShadowData)

// The 2D library's scratch arrays, as this callback lays them out.
extern struct S2dScratch g_2dScratch;  // 0x0049FAD0
#define g_feBoxColours IN_OBJECT(g_2dScratch, 0, CVec4 (*)[8])  // 0x0049FAD0 (= g_2dCorners)
#define g_feBoxPts IN_OBJECT(g_2dScratch, 0x80, CVec2 (*)[8])  // 0x0049FB50
#define g_feBoxRect IN_OBJECT(g_2dScratch, 0xc0, CVec2 (*)[4])  // 0x0049FB90 (strip order: x0y0 x0y1 x1y0 x1y1)

// A corner from its components. DrawFeTextSprite must use it exactly where it does.
static __forceinline void SetXY(CVec2 &q, float x, float y)
{
    q.x = x;
    q.y = y;
}

// The text-sprite fields from +0x20 as this callback reads them through ctx.
struct SFeBoxTail
{
    CVec2    invSize;                   // +0x20
    unsigned flags;                     // +0x28
    float    shadow;                    // +0x2C the shadow's offset in pixels
};

// FUNCTION: 0x000f9ce0 DrawFeTextSprite
// Draws the box of a menu: its area, its shadow and its four edges, as the FEBOX_ flags say (ctx = spr+0x20).
// ONLY-MATCHING: the order of the statements and of the operands, and which values go through references, must stay.
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx)
{
    const SFeBoxTail *t = (const SFeBoxTail *)ctx;
    const CVec4 &panelA = g_frontEndShared.m_panelA;    // must be a reference
    CVec4 dark = g_frontEndShared.m_panelB * spr->colour;
    CVec4 bright = panelA * spr->colour;
    CVec4 nearDark = Lerp(dark, bright, 0.2f);
    CVec4 mid;
    mid = Vec4Add(dark, bright) * 0.5f;
    CVec2 ext;                          // one pixel, in the present scale of the sprite
    const CVec2 &size = spr->size;      // must be a reference, like `br` below
    ext = size * t->invSize;
    CVec2 b = ext * krBoxBevelThickness;
    const CVec2 &br = b;
    CVec2 nb = br * CVec2(1.0f, -1.0f);
    {   // ONLY-MATCHING: this block must stay
    CVec2 zero(0.0f, 0.0f);
    CVec2 *r = g_feBoxRect;
    r[0] = spr->pos;
    r[3] = spr->size + spr->pos;
    SetXY(r[1], r[0].x, r[3].y);
    SetXY(r[2], r[3].x, r[0].y);
    // the area: black, or the colour of boxes with a shade per corner
    if (t->flags & FEBOX_FILL) {
        if ((t->flags & (FEBOX_FILL | FEBOX_BLACK)) == (FEBOX_FILL | FEBOX_BLACK)) {
            CVec4 k = g_frontEndShared.m_black * spr->colour;
            g_feBoxColours[0] = k;
            g_feBoxColours[1] = k;
            g_feBoxColours[2] = k;
            g_feBoxColours[3] = k;
        } else {
            CVec4 k = g_frontEndShared.m_boxColour * spr->colour;
            g_feBoxColours[0] = k * g_feBoxShades[0];
            g_feBoxColours[1] = k * g_feBoxShades[1];
            g_feBoxColours[2] = k * g_feBoxShades[2];
            g_feBoxColours[3] = k * g_feBoxShades[3];
        }
        DrawFeColouredQuad(&zero, g_feBoxRect, 4, g_feBoxColours);
    }
    // the shadow: a strip along the right edge and one below
    if (t->flags & FEBOX_SHADOW) {
        CVec4 shadow = g_feBoxShadow * spr->colour;     // the constant must stand first
        CVec2 offset = ext * t->shadow;
        CVec2 topLeft = offset + r[0];
        CVec2 bottomRight = offset + r[3];
        SetXY(g_feBoxPts[0], r[2].x, topLeft.y);
        g_feBoxPts[1] = bottomRight;    // must be stored whole
        SetXY(g_feBoxPts[2], topLeft.x, r[3].y);
        SetXY(g_feBoxPts[3], r[2].x, bottomRight.y);
        Draw2DFlatRects(&shadow, &zero, g_feBoxPts, 2);
    }
    if (t->flags & FEBOX_FLAT_EDGES) {
        // ONLY-MATCHING: four equal products, through references, `dark` first.
        const CVec4 &flat = g_frontEndShared.m_panelA;
        const CVec4 &col = spr->colour;
        dark = flat * col;
        bright = flat * col;
        nearDark = flat * col;
        mid = flat * col;
    }
    if ((t->flags & FEBOX_BEVEL) || (t->flags & FEBOX_FLAT_EDGES)) {
        CVec2 *p = g_feBoxPts;
        // The left edge: a bar two pixels wide from the top-left to the bottom-left corner.
        p[0] = r[0] - b;
        p[1] = nb + r[0];
        p[2] = r[0] - nb;
        p[3] = r[0] + b;
        p[4] = r[1] - b;
        p[5] = nb + r[1];
        p[6] = r[1] - nb;
        p[7] = r[1] + b;
        for (int i = 0; i < 4; i++) {
            g_feBoxColours[i] = dark;
            g_feBoxColours[i + 4] = nearDark;
        }
        DrawFeColouredQuad(&zero, g_feBoxPts, 8, g_feBoxColours);
        // The right edge: the same bar, moved by the width.
        g_feBoxColours[0] = mid;                    // must be written out, no loop
        g_feBoxColours[4] = bright;
        g_feBoxColours[1] = mid;
        g_feBoxColours[5] = bright;
        g_feBoxColours[2] = mid;
        g_feBoxColours[6] = bright;
        g_feBoxColours[3] = mid;
        g_feBoxColours[7] = bright;
        CVec2 right(spr->size.x, 0.0f);
        DrawFeColouredQuad(&right, g_feBoxPts, 8, g_feBoxColours);
        // The top edge, between the bars.
        p[0] = p[1];
        p[1] = p[3];
        p[2] = r[2] - b;
        p[3] = r[2] - nb;
        g_feBoxColours[0] = dark;
        g_feBoxColours[1] = dark;
        g_feBoxColours[2] = mid;
        g_feBoxColours[3] = mid;
        DrawFeColouredQuad(&zero, g_feBoxPts, 4, g_feBoxColours);
        // The bottom edge: the top one moved down by the height.
        g_feBoxColours[0] = nearDark;
        g_feBoxColours[1] = nearDark;
        g_feBoxColours[2] = bright;
        g_feBoxColours[3] = bright;
        CVec2 down(0.0f, spr->size.y);
        DrawFeColouredQuad(&down, g_feBoxPts, 4, g_feBoxColours);
    }
    }
}

// ==== data this file owns ====
#include "core/vec4init.h"
SVec4Init g_feBoxShadesData[4] = {                       // 0x004094A0
    SVec4Init(1.0f, 1.0f, 1.0f, 0.49803922f), SVec4Init(1.0f, 1.0f, 1.0f, 0.9607843f),
    SVec4Init(1.0f, 1.0f, 1.0f, 0.5686275f), SVec4Init(1.0f, 1.0f, 1.0f, 1.0f),
};
SVec4Init g_feBoxShadowData(0.0f, 0.0f, 0.0f, 0.35f);    // 0x004094E0
// ==== end of data ====
