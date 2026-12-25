// A front-end panel sprite (config/tu_split.csv tu 345, 0xFA780-0xFAD30). Filed under net/ by the
// split, but it is front-end 2D code (see include/net/fesprites.h). 0xFA840 (the draw callback)
// is decompiled below.
#include <string.h>
#include "net/fesprites.h"
#include "frontend/feview.h"
#include "frontend/C_vt_003AB5D8.h"

// FUNCTION: 0x000fa780 ?SetupPanel@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFePanel;
}

// FUNCTION: 0x000fac70
// esc160: the entry push ebx needs an aligned entry: FeViewPassA/B are NEED (ALIGN_NEED in their stand-ins) and
// the address is taken in aligned code (ALIGN_TAKE in the driver), as CB3SatNavComponent does in the game.
// m10l (whole-program link 20 -> 0): the entry push also depends on how Func_DDCF0 takes the address: inside one
// inline helper that calls four CVec2 inlines (FeEndViewQuad, src/frontend/widgets/C_vt_003AB4D0.cpp).
void FeEndView(int unused, const CFeBounds *bounds)
{
    CFeViewRecord *rec = g_feViewRecord;
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
    rec->header[0] = g_feViewHeader[0];
    rec->header[1] = g_feViewHeader[1];
    rec->bounds.v[0] = bounds->v[0];
    rec->bounds.v[1] = bounds->v[1];
    rec->bounds.v[2] = bounds->v[2];
    rec->bounds.v[3] = bounds->v[3];
    rec->bounds.v[4] = bounds->v[4];
    rec->bounds.v[5] = bounds->v[5];
    rec->m_20 = 0.0f;
    rec->m_24 = 0.0f;
    rec->m_28 = 0.0f;
    rec->m_30 = true;
    if (g_feViewPasses && g_game.current != &g_special) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
    RwObjectRelease((int)g_feView->handle);
    g_feView = 0;
    g_feViewRecord = 0;
    g_graphicsManager.RenderWater(0);
    Present2D();
}

// Colour tables the panel multiplies the sprite colour by (placeholder names).
extern CVec4 g_feListColour;            // 0x00557980
extern CVec4 g_fePanelColourA;          // 0x005579A0
extern CVec4 g_fePanelColourB;          // 0x005579B0
extern CVec2 g_fePanelUV[2];            // 0x00572748
// 0x1C7EC0: four corners (EAX), an origin, the count and one colour per corner on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

static inline CVec2 PanelMid(const CVec2 &a, const CVec2 &b) { return a + (b - a) * 0.5f; }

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
    CVec4 c0 = g_feListColour * spr->colour;
    CVec4 c1 = g_fePanelColourA * spr->colour;
    CVec4 c2 = g_fePanelColourB * spr->colour;
    CVec2 v0, v1;
    {
    CVec2 a = spr->size * *scale;
    v0 = a * CVec2(0.0f, 1.0f);
    v1 = a * 32.0f;
    }
    CVec2 origin(0.0f, 0.0f);
    g_2dCorners[18] = spr->pos + v0;
    g_2dCorners[19] = spr->pos + spr->size;
    Set2DTexture(g_feIconTextures[0x93]);
    Draw2DRects((const C2DColour *)&c0, &origin, &g_2dCorners[18], 1, g_fePanelUV);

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
    Draw2DRects((const C2DColour *)&c2, &origin, q, 1, &g_feIconUVs[0].uv0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fePanelUV[2] = { CVec2(0.96875f, 0.96875f), CVec2(1.0f, 1.0f) }; // 0x00572748
// ==== end of data ====
