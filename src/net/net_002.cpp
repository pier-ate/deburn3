// A front-end panel sprite (config/tu_split.csv tu 345, 0xFA780-0xFAD30). Filed under net/ by the
// split, but it is front-end 2D code (see include/net/fesprites.h). 0xFA840 (the draw callback)
// is decompiled below.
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
#include "core/consts/oldnames.h"
#include <string.h>
#include "net/fesprites.h"
#include "frontend/feview.h"
#include "frontend/C_vt_003AB5D8.h"

// The file's own constants, in the game's order (row 340 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "render/texrect.h"
const float krPanelBorder      = 2.0f;                                  // no reader found
const float krPanelTextureSize = 32.0f;
const float krPanelMiddle      = 0.5f;

const CTexRect kCapRect((krPanelTextureSize - 1.0f) / krPanelTextureSize, (krPanelTextureSize - 1.0f) / krPanelTextureSize, 1.0f, 1.0f); // 0x00572748 ? ? ? ? the last pixel of the texture

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants340(float r) { return r * krPanelBorder; }

// FUNCTION: 0x000fa780 ?SetupPanel@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feFade.m_white;
    draw = DrawFePanel;
}

// Colour tables the panel multiplies the sprite colour by (placeholder names).
// 0x1C7EC0: four corners (EAX), an origin, the count and one colour per corner on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

static inline CVec2 PanelMid(const CVec2 &a, const CVec2 &b) { return a + (b - a) * krPanelMiddle; }

// The strip's vertex colours are built at the start of the same scratch memory as the corners.
#define g_2dColours ((CVec4 *)g_2dCorners)

// m64x (88 -> MATCH, plain C++; two changes, each worse alone, 118 and about 88): q[4] / q[5] through CVec2::Set (its by-value parameters are
// the values that stay in registers up to the midpoints; y is evaluated first), and corner 18 and the colours written straight into the scratch
// array: through a pointer or reference local fewer of its components have a symbol before q[0].y, and the first midpoint's y sum turns (opsort).
// About 100 forms before that only moved the field stores around (i4s, k2s, m5c, m8h, m10h, m17s).
// FUNCTION: 0x000fa840 ?DrawFePanel@@
// Draw callback of the panel sprite: a textured body, a coloured gradient strip and a textured end cap.
void DrawFePanel(CFeSpriteDef *spr, void *ctx)
{
    const CVec2 *scale = (const CVec2 *)ctx;
    CVec4 c0 = g_feFade.m_black * spr->colour;
    CVec4 c1 = g_feFade.m_panelA * spr->colour;
    CVec4 c2 = g_feFade.m_panelB * spr->colour;
    CVec2 v0, v1;
    {
    CVec2 a = spr->size * *scale;
    v0 = a * CVec2(0.0f, 1.0f);
    v1 = a * krPanelTextureSize;
    }
    CVec2 origin(0.0f, 0.0f);
    g_2dCorners[18] = spr->pos + v0;
    g_2dCorners[19] = spr->pos + spr->size;
    Set2DTexture(g_feIconTextures[0x93]);
    Draw2DRects((const C2DColour *)&c0, &origin, &g_2dCorners[18], 1, &kCapRect.uv0);

    CVec2 *q = &g_2dCorners[12];
    q[0] = spr->pos - v0;
    q[1] = spr->pos + v0;
    q[4].Set(g_2dCorners[19].x - v1.x, q[0].y);
    q[5].Set(q[4].x, q[1].y);
    q[2] = PanelMid(q[0], q[4]);
    q[3] = PanelMid(q[1], q[5]);
    g_2dColours[0] = c2;
    g_2dColours[1] = c2;
    g_2dColours[4] = c2;
    g_2dColours[5] = c2;
    g_2dColours[2] = c1;
    g_2dColours[3] = c1;
    DrawFeColouredQuad(&origin, q, 6, g_2dColours);

    q[0].x = q[5].x;
    q[0].y = q[1].y - v1.y;
    q[1] = q[0] + v1;
    Draw2DRects((const C2DColour *)&c2, &origin, q, 1, &g_iconRects[0].uv0);
}
