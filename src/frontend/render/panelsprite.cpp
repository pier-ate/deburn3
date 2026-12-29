// A sprite of the front end: a panel with a coloured strip and an end cap. (Not network code.)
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
#include <string.h>
#include "frontend/barsprites.h"
#include "frontend/feview.h"
#include "frontend/scrollbar.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
#include "render/texrect.h"
const float krPanelBorder      = 2.0f;                                  // no reader found
const float krPanelTextureSize = 32.0f;
const float krPanelMiddle      = 0.5f;

const CTexRect kCapRect((krPanelTextureSize - 1.0f) / krPanelTextureSize, (krPanelTextureSize - 1.0f) / krPanelTextureSize, 1.0f, 1.0f); // 0x00572748 the last pixel of the texture, for the plain body (not the end cap)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants340(float r) { return r * krPanelBorder; }

// FUNCTION: 0x000fa780 ?SetupPanel@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_frontEndShared.m_white;
    draw = DrawFePanel;
}

// 0x1C7EC0: draws a shape with one colour per corner.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

static inline CVec2 PanelMid(const CVec2 &a, const CVec2 &b) { return a + (b - a) * krPanelMiddle; }

// The strip's vertex colours are built at the start of the same scratch memory as the corners.
#define g_2dColours ((CVec4 *)g_2dCorners)

// (Must stay: q[4] and q[5] are set with CVec2::Set; corner 18 and the colours are written straight into the scratch array,
// not through a pointer or a reference.)
// FUNCTION: 0x000fa840 ?DrawFePanel@@
// Draw callback of the panel sprite: a plain black body; on its top edge a strip two pixels high, brighter in the middle, which
// ends 32 pixels before the right edge; and in those 32 pixels a curved end cap that rises above the strip.
void DrawFePanel(CFeSpriteDef *spr, void *ctx)
{
    const CVec2 *scale = (const CVec2 *)ctx;
    CVec4 body = g_frontEndShared.m_black * spr->colour;
    CVec4 middle = g_frontEndShared.m_panelA * spr->colour;
    CVec4 ends = g_frontEndShared.m_panelB * spr->colour;
    CVec2 inset, capSize;               // one pixel down; the size of the end cap
    {
    CVec2 pixel = spr->size * *scale;
    inset = pixel * CVec2(0.0f, 1.0f);
    capSize = pixel * krPanelTextureSize;
    }
    CVec2 origin(0.0f, 0.0f);
    g_2dCorners[18] = spr->pos + inset;
    g_2dCorners[19] = spr->pos + spr->size;
    Set2DTexture(g_feIconTextures[FEICON_SMALL_CURVE]);
    Draw2DRects((const C2DColour *)&body, &origin, &g_2dCorners[18], 1, &kCapRect.uv0);

    CVec2 *q = &g_2dCorners[12];
    q[0] = spr->pos - inset;
    q[1] = spr->pos + inset;
    q[4].Set(g_2dCorners[19].x - capSize.x, q[0].y);
    q[5].Set(q[4].x, q[1].y);
    q[2] = PanelMid(q[0], q[4]);
    q[3] = PanelMid(q[1], q[5]);
    g_2dColours[0] = ends;
    g_2dColours[1] = ends;
    g_2dColours[4] = ends;
    g_2dColours[5] = ends;
    g_2dColours[2] = middle;
    g_2dColours[3] = middle;
    DrawFeColouredQuad(&origin, q, 6, g_2dColours);

    q[0].x = q[5].x;
    q[0].y = q[1].y - capSize.y;
    q[1] = q[0] + capSize;
    Draw2DRects((const C2DColour *)&ends, &origin, q, 1, &g_iconRects[0].uv0);
}
