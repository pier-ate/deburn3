// A front-end panel sprite with two parameters (config/tu_split.csv tu 347, 0xFAD30-0xFB810).
// Front-end 2D code filed under net/ (see include/net/fesprites.h). 0xFAE00 (the draw
// callback) is not decompiled.
#include "net/fesprites.h"

// FUNCTION: 0x000fad30 ?SetupPanelEx@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanelEx(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                                  int b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    *(int *)&m_2C = b;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFePanelEx;
}

// p568: kept B3_MVP. 22 other drivers #include this file next to their own DrawFePanelEx stand-in (only the
// address is taken); a visible body redefines it in all of them, so promoting needs `#ifndef
// B3_NET004_DRAWFEPANELEX_STANDIN` here plus that define before the include in each of them (the net_005
// DrawFeBar precedent), and /FORCE:UNRESOLVED in net_004.drv.cpp.
#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)   // MVP draft: the harness has no stand-ins for its callees
#include "cg1/twod.h"
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);  // 0x001C7EC0
extern C2DTexture *g_fePanelTexA;       // 0x00464670 (placeholder names: the panel corner textures)
extern C2DTexture *g_fePanelTexB;       // 0x0046466C
extern C2DTexture *g_fePanelTexC;       // 0x00464674
extern C2DTexture *g_fePanelTexD;       // 0x00464678
extern CVec2 g_fePanelCorner[2];        // 0x00409800 (32, 32), 0x00409808 (16, 16): corner size in pixels
extern CVec4 g_fePanelColourB;           // 0x005579B0
extern CVec4 g_fePanelColourA;           // 0x005579A0
extern CVec4 g_fePanelColourWide;          // 0x005579D0 (both ends with the m_2C style)
extern CVec4 g_feListColour;             // 0x00557980
extern float g_fePanelLineW;            // 0x00572808 (1.9)
extern float g_fePanelEdge;             // 0x00572814 (1.0)
extern CVec2 g_fePanelUvOpen[2];        // 0x005727E0
extern CVec2 g_fePanelUvFill[2];        // 0x005727F8
extern CVec2 g_fePanelUvClosed[2];      // 0x00572838

static inline CVec4 MulV4(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_mul_ps(a.v, b.v);
    return r;
}

// FUNCTION: 0x000fae00 DrawFePanelEx (NONMATCHING MVP draft from the disassembly (mvploop8))
// The framed panel of SetupPanelEx (ctx = +0x20: invSize, flags m_28, style m_2C). Five textured rects
// (top-left corner, left edge, centre, top-right block, bottom-right corner; flag 1 / 2 pull the first /
// last corner out by the edge width) in the fill colour, then the frame lines as gradient quads: left
// (flag 8), right (flag 0x10), top and bottom (always; flags 0x20 / 0x40 pick the gradient direction).
// Flags 0x80 / 0x100 use the other corner textures, 0x80 also the plain fill colour; 4 = small corners.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctxp)
{
    const float *t = (const float *)ctxp;
    unsigned flags = *(const unsigned *)&t[2];
    bool alt = t[3] != 0.0f;
    CVec4 fill = spr->colour;
    CVec4 lo = MulV4(alt ? g_fePanelColourWide : g_fePanelColourB, spr->colour);
    CVec4 hi = MulV4(alt ? g_fePanelColourWide : g_fePanelColourA, spr->colour);
    CVec4 mid;
    mid.x = (hi.x - lo.x) * 0.5f + lo.x;
    mid.y = (hi.y - lo.y) * 0.5f + lo.y;
    mid.z = (hi.z - lo.z) * 0.5f + lo.z;
    mid.w = (hi.w - lo.w) * 0.5f + lo.w;
    CVec2 s(spr->size.x * t[0], spr->size.y * t[1]);
    CVec2 edge(s.x * g_fePanelEdge, s.y * g_fePanelEdge);
    CVec2 line(s.x * 2.0f, s.y * 2.0f);
    if (alt) {
        line = CVec2(s.x * g_fePanelLineW, s.y * g_fePanelLineW);
        edge = CVec2(line.x * 0.5f, line.y * 0.5f);
    }
    const CVec2 &corner = g_fePanelCorner[(flags & 4) ? 1 : 0];
    s = CVec2(s.x * corner.x, s.y * corner.y);
    if ((flags & 0x80) || (flags & 0x100)) {
        Set2DTexture((flags & 4) ? g_fePanelTexD : g_fePanelTexC);
        if (flags & 0x80)
            lo = g_feListColour;
        fill = lo;      // 0x100 panels too (0xFB107-0xFB126 falls through to `fill = lo`); keeping the sprite colour
                        // drew them white (the pause menu's Quit box, the on-screen keyboard; found by the PC port)
    } else {
        Set2DTextureOutOfLine((flags & 4) ? g_fePanelTexB : g_fePanelTexA);
        fill = lo;
    }
    CVec2 *c = g_2dCorners;
    const CVec2 &p = spr->pos;
    const CVec2 &sz = spr->size;
    c[0] = (flags & 1) ? CVec2(p.x - edge.x, p.y - edge.y) : p;
    c[1] = CVec2(s.x + c[0].x, s.y + c[0].y);
    c[9] = (flags & 2) ? CVec2(p.x + sz.x + edge.x, sz.y + p.y + edge.y) : CVec2(sz.x + p.x, sz.y + p.y);
    c[5] = CVec2(c[9].x - s.x, sz.y + p.y);
    c[7] = CVec2(p.x + sz.x, c[9].y - s.y);
    c[2] = CVec2(p.x, c[1].y);
    c[3] = CVec2(c[1].x, sz.y + p.y);
    c[4] = CVec2(c[1].x, p.y);
    c[6] = CVec2(c[5].x, p.y);
    c[8] = CVec2(c[5].x, c[7].y);
    CVec2 *uv = g_2dUVs;
    const CVec2 *u0 = (flags & 1) ? g_fePanelUvOpen : g_fePanelUvFill;
    const CVec2 *u4 = (flags & 2) ? g_fePanelUvClosed : g_fePanelUvFill;
    uv[0] = u0[0]; uv[1] = u0[1];
    for (int i = 1; i < 4; i++) {
        uv[i * 2] = g_fePanelUvFill[0];
        uv[i * 2 + 1] = g_fePanelUvFill[1];
    }
    uv[8] = u4[0]; uv[9] = u4[1];
    CVec2 zero(0.0f, 0.0f);
    Draw2DRects((const C2DColour *)&fill, &zero, c, 5, uv);
    CVec2 q[4];
    CVec4 col[4];
    if (flags & 8) {
        float y0 = (flags & 1) ? c[2].y : c[0].y - edge.y;
        float x0 = c[2].x - edge.x;
        q[0] = CVec2(x0, y0);
        q[1] = CVec2(x0, edge.y + c[3].y);
        q[2] = CVec2(line.x + x0, y0);
        q[3] = CVec2(q[2].x, q[1].y);
        col[0] = lo; col[1] = hi; col[2] = lo; col[3] = hi;
        DrawFeColouredQuad(&zero, q, 4, col);
    }
    if (flags & 0x10) {
        float x0 = c[7].x - edge.x;
        float y0 = c[6].y - edge.y;
        float y1 = (flags & 2) ? c[7].y : edge.y + c[9].y;
        q[0] = CVec2(x0, y0);
        q[1] = CVec2(x0, y1);
        q[2] = CVec2(line.x + x0, y0);
        q[3] = CVec2(q[2].x, y1);
        col[0] = hi; col[1] = lo; col[2] = hi; col[3] = lo;
        DrawFeColouredQuad(&zero, q, 4, col);
    }
    CVec4 a, b;
    {   // top line, right to left
        float y = c[6].y - edge.y;
        float xr = edge.x + c[7].x;
        float xl = (flags & 1) ? c[4].x : c[0].x;
        q[0] = CVec2(xr, y);
        q[1] = CVec2(xl, y);
        q[2] = CVec2(xr, line.y + y);
        q[3] = CVec2(xl, line.y + y);
        if (!(flags & 0x20)) {
            b = lo;
            a = (flags & 0x40) ? mid : hi;
        } else {
            a = hi;
            b = mid;
        }
        col[0] = a; col[1] = b; col[2] = a; col[3] = b;
        DrawFeColouredQuad(&zero, q, 4, col);
    }
    {   // bottom line, right to left
        float xr = c[5].x, y = c[5].y;
        if (!(flags & 2)) {
            xr = edge.x + c[9].x;
            y = c[9].y;
        }
        y -= edge.y;
        float xl = c[2].x - edge.x;
        q[0] = CVec2(xr, y);
        q[1] = CVec2(xl, y);
        q[2] = CVec2(xr, line.y + y);
        q[3] = CVec2(xl, line.y + y);
        if (!(flags & 0x20)) {
            b = hi;
            a = (flags & 0x40) ? mid : lo;
        } else {
            a = lo;
            b = mid;
        }
        col[0] = a; col[1] = b; col[2] = a; col[3] = b;
        DrawFeColouredQuad(&zero, q, 4, col);
    }
}
#endif // B3_MVP
