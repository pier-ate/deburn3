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

// m17s (10 forms, 88 holds): the shared x in a local, q[4] y first, q[5] behind the first midpoint 133; corner pairs through constructors 232-243.
// FUNCTION: 0x000fa840 ?DrawFePanel@@ (NONMATCHING 88; m10h unchanged, 27 forms: `* one` 94-158, volatile q[5].x 73, others 88-294; m8h unchanged, 45 forms: a volatile store of q[5].x (= q[4].x, before q[4].y) 67, `+ zero` with it 73, q[5].y
// volatile too 79, others 94-259; not kept; m5c unchanged, 11 forms 88-156: the game computes both x values first, stores
// q[4].y before q[4].x and q[5] late. i4s 166 -> 88 with the real 2D draw bodies in the harness (net_002.r2d6.cpp; the old form scores 220 there): origin first, corner 18 through a reference, the midpoints through one inline; left: the game stores q[4] and q[5] later, each just before its midpoint. History: w55d 317 -> 166, 226 insns vs 225: levers that paid: q[4] / q[5] written per field or Set() (direct movss stores; q[4].y first, as the game stores it), q[3] = q[1] + (q[5] - q[1]) * 0.5f (the game reads q[5], not q[4]: the y difference folds to q[1].y - q[1].y), the end cap as q[0].x = q[5].x; q[0].y = q[1].y - v1.y; q[1] = q[0] + v1 (operator+); left: the game keeps the two operator+ temporaries of the g_2dCorners[18]/[19] sums at [esp+0x28]/[0x2c], separate from the operator* temporaries at 0x20/0x24 (ours shares one set), places `mulss xmm1,xmm3` (v0.y = a.y * 1.0) after the second sum, and register numbers in the q[2]/q[3] chains (xmm6/xmm5 against ours xmm4); older: stack slots of the CVec2 temporaries (a/v0/v1, corner temps) are allocated differently; tried: named vs direct corner stores, a scoped/unscoped/inlined, v0/v1 order, origin first)
// (k2s 88 kept: q[4] / q[5] stored as pairs in x, y order, before or between the midpoints, by field, Set, CVec2 or
// by-value reads: 101-112 or worse)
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
    { CVec2 &d = g_2dCorners[18]; d = spr->pos + v0; }
    g_2dCorners[19] = spr->pos + spr->size;
    Set2DTexture(g_feIconTextures[0x93]);
    Draw2DRects((const C2DColour *)&c0, &origin, &g_2dCorners[18], 1, g_fePanelUV);

    CVec2 *q = &g_2dCorners[12];
    q[0] = spr->pos - v0;
    q[1] = spr->pos + v0;
    q[4].x = g_2dCorners[19].x - v1.x;
    q[5].x = q[4].x;
    q[4].y = q[0].y;
    q[5].y = q[1].y;
    q[2] = PanelMid(q[0], q[4]);
    q[3] = PanelMid(q[1], q[5]);
    CVec4 *cols = (CVec4 *)&g_2dCorners[0];
    cols[0] = c2;
    cols[1] = c2;
    cols[4] = c2;
    cols[5] = c2;
    cols[2] = c1;
    cols[3] = c1;
    DrawFeColouredQuad(&origin, q, 6, cols);

    q[0].x = q[5].x;
    q[0].y = q[1].y - v1.y;
    q[1] = q[0] + v1;
    Draw2DRects((const C2DColour *)&c2, &origin, q, 1, &g_feIconUVs[0].uv0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fePanelUV[2] = { CVec2(0.96875f, 0.96875f), CVec2(1.0f, 1.0f) }; // 0x00572748
// ==== end of data ====
