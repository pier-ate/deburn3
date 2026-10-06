// A front-end bar sprite (config/tu_split.csv tu 348, 0xFB810-0xFBCE0). Front-end 2D code
// filed under net/ (see include/net/fesprites.h). 0xFB900 (the draw callback) is not decompiled.
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "frontend/C_vt_003AB5D8.h"

// FUNCTION: 0x000fb810 ?SetupBar@CFeSpriteSetup@@  (NONMATCHING: the game loads g_barHeight before `this`; 3 lines, six orders tried)
void CFeSpriteSetup::SetupBar(const CVec2 *anchor, const CVec2 *pivot, float a, float b,
                              const CVec4 *colour, float width)
{
    CVec2 size(width, g_barHeight);
    invSize = CVec2(1.0f / size.x, 1.0f / size.y);
    *(float *)&m_28 = a;
    m_2C = b;
    pos = *anchor - *pivot * size;
    this->size = size;
    this->colour = *colour;
    draw = DrawFeBar;
}

// Runtime-filled UV table of the bar's arrow (0x0057284C..0x00572878; zero in the image).
extern float g_feBarUV[12];

// 0x001C7960 (pts=EAX, origin/count/uvs/colours on the stack, caller-pop; render2d_006, not
// decompiled; placeholder name): draws `count` vertices with per-vertex colours.
void Draw2DColouredVerts(const CVec2 *pts, const CVec2 *origin, int count, const CVec2 *uvs,
                         const CVec4 *colours);

// Disabled at integration (p269): five frontend/widgets drivers compile this file in next to their own
// DrawFeBar stand-in; enable once the body matches and those stand-ins are removed.
#if 0
// DISABLED-FUNCTION: 0x000fb900 ?DrawFeBar@@ (NONMATCHING first attempt, not compared line by line; the original round-trips every CVec2 temporary through the stack)
// Draw callback of the bar sprite: a fading strip of the arrow texture along the bar, drawn twice
// (the second time with the strip moved to the right edge).
void DrawFeBar(CFeSpriteDef *spr, void *ctx)
{
    const float *c = (const float *)ctx;
    CVec2 scaled(spr->size.x * c[0], spr->size.y * c[1]);
    CVec2 arrow(scaled.x * 12.5f, scaled.y * g_barHeight);
    CVec2 head(c[2] * scaled.x, spr->size.y);
    float tail = c[3] * scaled.x;
    CVec2 origin(0.0f, 0.0f);
    Set2DTexture(g_feArrowTexture);
    CVec4 *colours = (CVec4 *)g_2dCorners;
    colours[0] = spr->colour;
    colours[1] = spr->colour;
    colours[2] = spr->colour;
    colours[3] = spr->colour;
    colours[4] = spr->colour;
    colours[4].w = 0.0f;
    colours[5] = colours[4];
    CVec2 *uvs = &g_2dCorners[18];
    uvs[0] = CVec2(g_feBarUV[8], g_feBarUV[9]);
    uvs[1] = CVec2(g_feBarUV[8], g_feBarUV[11]);
    uvs[2] = CVec2(g_feBarUV[10], g_feBarUV[9]);
    uvs[3] = CVec2(g_feBarUV[10], g_feBarUV[11]);
    uvs[4] = CVec2(g_feBarUV[1], g_feBarUV[0]);
    uvs[5] = CVec2(g_feBarUV[1], g_feBarUV[2]);
    CVec2 *pts = &g_2dCorners[12];
    pts[4] = spr->pos;
    float x1 = spr->pos.x + head.x;
    float y1 = spr->pos.y + head.y;
    pts[1] = CVec2(x1, y1);
    pts[0] = CVec2(pts[1].x, pts[4].y);
    pts[2] = CVec2(pts[1].x - arrow.x, y1 - arrow.y);
    pts[3] = CVec2(pts[2].x, y1);
    pts[5] = CVec2(pts[4].x, y1);
    Draw2DColouredVerts(pts, &origin, 6, uvs, colours);
    pts[0].x += tail;
    pts[3].x = pts[0].x + arrow.x;
    pts[1].x += tail;
    pts[2] = CVec2(pts[3].x, pts[0].y);
    pts[4] = CVec2(spr->pos.x + spr->size.x, spr->pos.y);
    pts[5] = CVec2(pts[4].x, spr->pos.y + spr->size.y);
    Draw2DColouredVerts(pts, &origin, 6, uvs, colours);
}
#endif

#ifdef B3_MVP   // MVP draft: the harness has no stand-ins for its callees
extern C2DTexture *g_feBarTexture;      // 0x00464654 (g_carSlots+0x63C; placeholder name)
extern float g_barTipWidth;             // 0x00409880 (12.5)
extern float g_feBarUv[11];             // 0x0057284C (0x57284C..0x572874: 0.03125, 0.453125, 0.46875, .., 0.03125, 0.03125, 0.421875, 0.46875)

// FUNCTION: 0x000fb900 DrawFeBar (NONMATCHING MVP draft from the disassembly (mvploop8))
// The selection bar: two 6-point strips with the bar texture, one from the left edge to the left tip at
// pos.x + a (m_28), one from the right tip at pos.x + a + b (m_2C) to the right edge; the outer two points
// of each strip are transparent, so the bar fades out towards the screen edges.
void DrawFeBar(CFeSpriteDef *spr, void *ctxp)
{
    const float *t = (const float *)ctxp;   // +0x20 invSize, +0x28 a, +0x2C b
    float w = spr->size.x * t[0];
    float tipW = w * g_barTipWidth;
    float tipH = spr->size.y * t[1] * g_barHeight;
    float gap = t[3] * w;
    Set2DTexture(g_feBarTexture);
    CVec4 cols[6];
    for (int i = 0; i < 4; i++)
        cols[i] = spr->colour;
    cols[4] = spr->colour;
    cols[4].w = 0.0f;
    cols[5] = cols[4];
    const float *k = g_feBarUv;             // k[0] = 0x57284C ... k[10] = 0x572874
    CVec2 uvs[6];
    uvs[0] = CVec2(k[7], k[8]);
    uvs[1] = CVec2(k[7], k[10]);
    uvs[2] = CVec2(k[9], k[8]);
    uvs[3] = CVec2(k[9], k[10]);
    uvs[4] = CVec2(k[1], k[0]);
    uvs[5] = CVec2(k[1], k[2]);
    float top = spr->pos.y;
    float bottom = spr->pos.y + spr->size.y;
    CVec2 pts[6];
    float x = spr->pos.x + t[2] * w;
    pts[0] = CVec2(x, top);
    pts[1] = CVec2(x, bottom);
    pts[2] = CVec2(x - tipW, bottom - tipH);
    pts[3] = CVec2(x - tipW, bottom);
    pts[4] = CVec2(spr->pos.x, top);
    pts[5] = CVec2(spr->pos.x, bottom);
    CVec2 zero(0.0f, 0.0f);
    Draw2DColouredVerts(pts, &zero, 6, uvs, cols);
    x += gap;
    pts[0] = CVec2(x, top);
    pts[1] = CVec2(x, bottom);
    pts[2] = CVec2(x + tipW, top);
    pts[3] = CVec2(x + tipW, top + tipH);
    pts[4] = CVec2(spr->pos.x + spr->size.x, top);
    pts[5] = CVec2(spr->pos.x + spr->size.x, bottom);
    Draw2DColouredVerts(pts, &zero, 6, uvs, cols);
}
#endif // B3_MVP
