// Front-end quad draw callbacks (config/tu_split.csv tu 341, 0xF9650-0xF9C00, .CRT$XCU segment
// 322: headers H1 H2 H3 H5 H4). 0xF96F0 (the quad itself, __m128 maths) and 0xF9850 are not
// decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f9650
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx)
{
    Set2DTexture(g_feIconTextures[0x90]);
    DrawFeQuad(quad, ctx);
}

// FUNCTION: 0x000f96a0
void DrawFeQuadIcon92(CFeQuad *quad, void *ctx)
{
    Set2DTexture(g_feIconTextures[0x92]);
    DrawFeQuad(quad, ctx);
}

#ifdef B3_MVP
#include "cg1/twod.h"

// FUNCTION: 0x000f96f0 (NONMATCHING MVP draft from the disassembly; not tried for a match; quad=EAX, ctx=ECX,
// `and esp,-16` frame)
// The resolved rectangle (pos, size, colour at +0x10) as a 4-point strip with the uv rectangle of ctx
// (u0, v0, u1, v1) and a vertical alpha ramp: the top edge's alpha is scaled by ctx[4], the bottom's by ctx[5].
// match_m1: kept MVP-only. A real body in the harness (even reshaped: CVec4 scale locals (1,1,1,ctx[4/5])
// multiplied into the colour, br = size + pos) takes quad=ECX / ctx=EAX, the reverse of the game, and
// that costs the two matching callers DrawFeQuadIcon90/92 (0xF9650/0xF96A0).
void DrawFeQuad(CFeQuad *quad, void *ctx)
{
    const float *q = (const float *)quad;
    const float *c = (const float *)ctx;
    const CVec4 &colour = *(const CVec4 *)(q + 4);
    CVec4 top = colour;
    top.w = colour.w * c[4];
    CVec4 bottom = colour;
    bottom.w = colour.w * c[5];
    float x0 = q[0], y0 = q[1];
    float x1 = q[2] + q[0], y1 = q[3] + q[1];
    CVec2 pts[4] = { CVec2(x0, y0), CVec2(x0, y1), CVec2(x1, y0), CVec2(x1, y1) };
    CVec2 uvs[4] = { CVec2(c[0], c[1]), CVec2(c[0], c[3]), CVec2(c[2], c[1]), CVec2(c[2], c[3]) };
    CVec4 colours[4];
    colours[0] = top;
    colours[1] = bottom;
    colours[2] = top;
    colours[3] = bottom;
    CVec2 origin(0.0f, 0.0f);
    Draw2DColouredVerts(pts, &origin, 4, uvs, colours);
}
#endif  // B3_MVP
