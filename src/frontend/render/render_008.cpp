// Front-end quad draw callbacks (config/tu_split.csv tu 341, 0xF9650-0xF9C00, .CRT$XCU segment
// 322: headers H1 H2 H3 H5 H4).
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
    Draw2DColouredVerts(&origin, pts, 4, uvs, colours);
}

// The tab panel's data (esc220; only DrawFeTabPanel reads them, placeholder names). Separate CVec2
// globals in definition order: the zero ones are in .bss (0x4A35E0..), the others in .data (0x409300..).
// Per size: the texture size, then the uv corners of the left cap (top-left, bottom-right), the middle
// (bottom, top: only .x of the bottom one is used as u) and the right cap (bottom, top).
extern C2DTexture *g_feTabTexLarge;     // 0x004645CC (g_carSlots+0x5B4)
extern C2DTexture *g_feTabTexSmall;     // 0x004646C4 (g_carSlots+0x6AC)
extern CVec4 g_fePanelColourWide;       // 0x005579D0 (net_004.cpp: g_fePanelColourWide)
extern CVec4 g_fePanelColourA;          // 0x005579A0 (net_004.cpp: g_fePanelColourA)
extern CVec2 g_feTabOrigin;             // 0x004A35E0 (0, 0)
extern CVec2 g_feTabCapTL;              // 0x004A35E8 (0, 0)
#include "core/vec2init.h"
extern SVec2Init g_feTabCapBRData;  // 0x00409308 (0, 1)
#define g_feTabCapBR ((CVec2 &)g_feTabCapBRData)
extern SVec2Init g_feTabMidBData;  // 0x00409310 (0, 1)
#define g_feTabMidB ((CVec2 &)g_feTabMidBData)
extern CVec2 g_feTabMidT;               // 0x004A35F0 (0, 0)
extern SVec2Init g_feTabEndBData;  // 0x00409318 (1, 1)
#define g_feTabEndB ((CVec2 &)g_feTabEndBData)
extern CVec2 g_feTabEndT;               // 0x004A35F8 (0, 0)
extern SVec2Init g_feTabCapTLLData;  // 0x00409328 (22/128, 0)
#define g_feTabCapTLL ((CVec2 &)g_feTabCapTLLData)
extern SVec2Init g_feTabCapBRLData;  // 0x00409330 (0, 1)
#define g_feTabCapBRL ((CVec2 &)g_feTabCapBRLData)
extern SVec2Init g_feTabMidBLData;  // 0x00409338 (0, 1)
#define g_feTabMidBL ((CVec2 &)g_feTabMidBLData)
extern CVec2 g_feTabMidTL;              // 0x004A3600 (0, 0)
extern SVec2Init g_feTabEndBLData;  // 0x00409340 (106/128, 1)
#define g_feTabEndBL ((CVec2 &)g_feTabEndBLData)
extern CVec2 g_feTabEndTL;              // 0x004A3608 (0, 0)

// The uvs of the ten strip vertices (bottom, top per column): left cap, the two middle columns with one
// u, the right cap (or the middle's u again when the panel has no end cap).
static __forceinline void SetFeTabColumn(CVec2 *uv, float u, float bottom, float top)
{
    uv[0].x = u;
    uv[0].y = bottom;
    uv[1].x = u;
    uv[1].y = top;
}

static __forceinline void SetFeTabUVs(CVec2 *uv, const CVec2 &capTL, const CVec2 &capBR, const CVec2 &midB,
                                      const CVec2 &midT, const CVec2 &endB, const CVec2 &endT, unsigned int flags)
{
    SetFeTabColumn(&uv[0], capTL.x, capBR.y, capTL.y);
    SetFeTabColumn(&uv[2], capBR.x, capBR.y, capTL.y);
    SetFeTabColumn(&uv[4], midB.x, midB.y, midT.y);
    SetFeTabColumn(&uv[6], midB.x, midB.y, midT.y);
    if (flags & 1)
        SetFeTabColumn(&uv[8], endB.x, endB.y, endT.y);
    else
        SetFeTabColumn(&uv[8], midB.x, midB.y, midT.y);
}

// FUNCTION: 0x000f9850 (j1b 6 -> 0: both arms of the tint test set edge and centre; VC moves the shared product above the branch
// and loads the global first. Older notes: h10d 40 -> 6: the middle's width is written out in both sums, no `mid` local. esc220: frame, flow, uv/colour/texture code match; differs in the x-column
// registers (left in XMM2 not XMM3; x3 computed in x2's register so pts[4].x/[5].x are stored early, the game
// computes x3 in mid's register and stores pts[6].x/[7].x early) and the wide colour/sprite colour load order;
// tried: x1..x4 locals (108), pts fields (69), running x, x2/x3 locals, commuted adds, top/bottom/x/y locals,
// mid declared early, ternary centre, colour local/reference, *= forms, left/right ternaries; found: the uv
// columns as one forceinline helper with an if on flags&1 (185 -> 108) and Set2DTexture in both arms of an
// if/else instead of a ternary argument (cmov -> the game's branch, 69 -> 40); best score 40)
// f9d: 13 more forms, none below 40: `pts[4].x + mid` in either or both sums, `mid + pts[5].x`, `mid +=` running
// forms, left/right declared or assigned in the other order, a `bottom` local, mid as four statements (all 40);
// pts[6].x before pts[5] (56), mid before pts[2] (65), all x then all y (86), `q->colour * wide` (56), `edge *=`
// (114). The x6 add direction (game: mid's register is the destination) does not follow the source operand order.
// The list widget's row bar (the sprite draw callback C_vt_003AB520::Select 0xEAA10 and 0xC5E55 store at
// +0x3C) as one 10-vertex strip: a left cap, a middle stretched over two columns, a right cap.
// ctx flags: 4 = the large size (caps 49/22 wide, other texture and uvs), 2 = the middle columns get the
// g_fePanelColourA tint (else the edge tint), 1 = draw the right cap (else the middle's uvs continue).
void FeDrawListBar(CFeSpriteDef *spr, void *ctx)
{
    const CFeSpriteDef *q = spr;
    unsigned int flags = *(const unsigned int *)ctx;
    // matching: both arms set both colours; the shared product moves above the branch with the game's load order
    CVec4 edge, centre;
    if (flags & 2) {
        edge = g_fePanelColourWide * q->colour;
        centre = g_fePanelColourA * q->colour;
    } else {
        edge = g_fePanelColourWide * q->colour;
        centre = edge;
    }
    float left, right;
    if (flags & 4) {
        left = 49.0f;
        right = 22.0f;
    } else {
        left = 38.0f;
        right = 17.0f;
    }
    CVec2 pts[10];
    pts[1] = q->pos;
    pts[0].x = pts[1].x;
    pts[0].y = q->size.y + pts[1].y;
    pts[2].x = pts[0].x + left;
    pts[2].y = pts[0].y;
    pts[3].x = pts[2].x;
    pts[3].y = pts[1].y;
    pts[4].x = (q->size.x - left - right) * 0.5f + pts[2].x;
    pts[4].y = pts[0].y;
    pts[5].x = pts[4].x;
    pts[5].y = pts[1].y;
    pts[6].x = (q->size.x - left - right) * 0.5f;
    pts[6].x += pts[4].x;
    pts[6].y = pts[0].y;
    pts[7].x = pts[6].x;
    pts[7].y = pts[1].y;
    pts[8].x = pts[6].x + right;
    pts[8].y = pts[0].y;
    pts[9].x = pts[8].x;
    pts[9].y = pts[1].y;
    CVec2 uvs[10];
    if (flags & 4)
        SetFeTabUVs(uvs, g_feTabCapTLL, g_feTabCapBRL, g_feTabMidBL, g_feTabMidTL, g_feTabEndBL, g_feTabEndTL,
                    flags);
    else
        SetFeTabUVs(uvs, g_feTabCapTL, g_feTabCapBR, g_feTabMidB, g_feTabMidT, g_feTabEndB, g_feTabEndT,
                    flags);
    CVec4 colours[10];
    colours[0] = edge;
    colours[1] = edge;
    colours[2] = edge;
    colours[3] = centre;
    colours[4] = centre;
    colours[5] = centre;
    colours[6] = centre;
    colours[7] = edge;
    colours[8] = edge;
    colours[9] = edge;
    if (flags & 4)
        Set2DTexture(g_feTabTexLarge);
    else
        Set2DTexture(g_feTabTexSmall);
    Draw2DColouredVerts(&g_feTabOrigin, pts, 10, uvs, colours);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_feTabEndBData = { 1.0f, 1.0f };              // 0x00409318
SVec2Init g_feTabCapTLLData = { 0.171875f, 0.0f };       // 0x00409328
SVec2Init g_feTabEndBLData = { 0.828125f, 1.0f };        // 0x00409340
C2DTexture *g_feTabTexLarge;                             // 0x004645CC
C2DTexture *g_feTabTexSmall;                             // 0x004646C4
CVec2 g_feTabOrigin;                                     // 0x004A35E0
CVec2 g_feTabCapTL;                                      // 0x004A35E8
SVec2Init g_feTabCapBRData = { StartValue(0.59375f), 1.0f }; // 0x00409308
CVec2 g_feTabMidT(0.59375f, 0.0f);                       // 0x004A35F0
SVec2Init g_feTabMidBData = { StartValue(0.71875f), 1.0f }; // 0x00409310
CVec2 g_feTabEndT(0.734375f, 0.0f);                      // 0x004A35F8
SVec2Init g_feTabCapBRLData = { StartValue(0.5546875f), 1.0f }; // 0x00409330
CVec2 g_feTabMidTL(0.5546875f, 0.0f);                    // 0x004A3600
SVec2Init g_feTabMidBLData = { StartValue(0.65625f), 1.0f }; // 0x00409338
CVec2 g_feTabEndTL(0.65625f, 0.0f);                      // 0x004A3608
// ==== end of data ====
