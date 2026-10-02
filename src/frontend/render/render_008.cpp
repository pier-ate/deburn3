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
