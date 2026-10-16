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

// FUNCTION: 0x000fac70 (NONMATCHING only the EBX save differs: the game pushes EBX at entry, ours pushes it lazily around the FeViewPassA/B calls; the six explicit bounds stores and the escaped g_feViewPasses/g_feViewRecord/g_feView in the driver fixed everything else; tried: memcpy, struct copy, nested ifs, aligned PassA stand-in; suspect: shrink-wrapping (Lazy saves, unexplained); best score 20)
void FeEndView(int unused, const CFeBounds *bounds)
{
    CFeViewRecord *rec = g_feViewRecord;
    if (g_2dBatchCount > 0)
        Flush2D();
    Finish2D();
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
    if (g_feViewPasses && g_race.current != &g_special) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
    FeReleaseHandle(g_feView->handle);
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
void DrawFeColouredQuad(const CVec2 *corners, const CVec2 *origin, int count, const CVec4 *colours);

// FUNCTION: 0x000fa840 ?DrawFePanel@@ (NONMATCHING structure, colour/corner globals and calls agree; stack slots of the CVec2 temporaries (a/v0/v1, corner temps) are allocated differently, ~158 lines differ; tried: named vs direct corner stores, a scoped/unscoped/inlined, v0/v1 order, origin first)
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
    g_2dCorners[18] = spr->pos + v0;
    g_2dCorners[19] = spr->pos + spr->size;
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feIconTextures[0x93]);
    Draw2DRects(&g_2dCorners[18], (const C2DColour *)&c0, &origin, 1, g_fePanelUV);

    CVec2 *q = &g_2dCorners[12];
    q[0] = spr->pos - v0;
    q[1] = spr->pos + v0;
    q[4] = CVec2(g_2dCorners[19].x - v1.x, q[0].y);
    q[2] = q[0] + (q[4] - q[0]) * 0.5f;
    q[3] = q[1] + (q[4] - q[1]) * 0.5f;
    q[5] = CVec2(q[4].x, q[1].y);
    CVec4 *cols = (CVec4 *)&g_2dCorners[0];
    cols[0] = c2;
    cols[1] = c2;
    cols[4] = c2;
    cols[5] = c2;
    cols[2] = c1;
    cols[3] = c1;
    DrawFeColouredQuad(q, &origin, 6, cols);

    q[0] = CVec2(q[5].x, q[0].y);
    q[1] = CVec2(q[0].x + v1.x, q[1].y);
    q[0].y = q[1].y - v1.y;
    q[1].y = q[0].y + v1.y;
    Draw2DRects(q, (const C2DColour *)&c2, &origin, 1, &g_feIconUVs[0].uv0);
}


