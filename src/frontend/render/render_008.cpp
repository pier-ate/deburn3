// Front-end quad draw callbacks (config/tu_split.csv tu 341, 0xF9650-0xF9C00, .CRT$XCU segment
// 322: headers H1 H2 H3 H5 H4). 0xF9850 is not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"
#include "cg1/twod.h"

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

// FUNCTION: 0x000f96f0
// The resolved rectangle (pos, size, colour at +0x10) as a 4-point strip with the uv rectangle of ctx
// (uv0, uv1) and a vertical alpha ramp: the top edge's alpha is scaled by ctx a0, the bottom's by a1.
// esc60: the corners are CVec2 copies (pts[0] = pos, pts[3] = size + pos, the other two member-wise from
// those), as the game's GPR dword copies show. Written as float scalars (x0, y0, x1, y1) the body needs no
// integer temporaries and LTCG gives quad=ECX / ctx=EAX, the reverse of the game, costing the two callers
// above their MATCH. The scale vectors are block-scoped temporaries sharing one slot (game: [esp]).
void DrawFeQuad(CFeQuad *quad, void *ctx)
{
    struct SQuad { CVec2 pos; CVec2 size; CVec4 colour; };
    struct SQuadUV { CVec2 uv0; CVec2 uv1; float a0, a1; };
    const SQuad *q = (const SQuad *)quad;
    const SQuadUV *c = (const SQuadUV *)ctx;
    CVec4 top, bottom;
    {
        CVec4 s;
        s.x = 1.0f; s.y = 1.0f; s.z = 1.0f; s.w = c->a0;
        top = q->colour * s;
    }
    {
        CVec4 s;
        s.x = 1.0f; s.y = 1.0f; s.z = 1.0f; s.w = c->a1;
        bottom = q->colour * s;
    }
    CVec2 pts[4];
    pts[0] = q->pos;
    pts[3] = q->size + q->pos;
    pts[1].x = pts[0].x;
    pts[1].y = pts[3].y;
    pts[2].x = pts[3].x;
    pts[2].y = pts[0].y;
    CVec2 uvs[4];
    uvs[0] = c->uv0;
    uvs[3] = c->uv1;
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
    Draw2DColouredVerts(pts, &origin, 4, uvs, colours);
}
