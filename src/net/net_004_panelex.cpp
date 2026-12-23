// The draw callback of SetupPanelEx's framed panel (config/tu_split.csv tu 347, 0xFAD30-0xFB810). It belongs to
// src/net/net_004.cpp; it has its own file because some twenty harness drivers include net_004.cpp beside their own
// DrawFePanelEx stand-in (only its address is taken there).
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "frontend/fetextures.h"

// 0x001C7EC0: four corners (EAX), an origin, the count and one colour per corner on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

// The panel corner textures (placeholder names; elements of the icon texture array).
#define g_fePanelTexB       (g_feArrowTexture[6])       // 0x0046466C
#define g_fePanelTexA       (g_feArrowTexture[7])       // 0x00464670
#define g_fePanelTexC       (g_feArrowTexture[8])       // 0x00464674
#define g_fePanelTexD       (g_feArrowTexture[9])       // 0x00464678
extern CVec2 g_fePanelCorner[2];        // 0x00409800 (32, 32), 0x00409808 (16, 16): corner size in pixels
extern CVec4 g_fePanelColourB;          // 0x005579B0
extern CVec4 g_fePanelColourA;          // 0x005579A0
extern CVec4 g_fePanelColourWide;       // 0x005579D0 (both ends with the m_2C style)
extern CVec4 g_feListColour;            // 0x00557980
extern float g_fePanelLineW;            // 0x00572808 (1.9)
extern float g_fePanelEdge;             // 0x00572814 (1.0)
extern CVec2 g_fePanelUvOpen[2];        // 0x005727E0
extern CVec2 g_fePanelUvFill[2];        // 0x005727F8
extern CVec2 g_fePanelUvClosed[2];      // 0x00572838

// The panel's own data behind the sprite's common part (+0x20).
struct SFePanelCtx
{
    CVec2    invSize;                   // +0x00 one pixel in sprite units
    unsigned flags;                     // +0x08 FEPANEL_*
    int      style;                     // +0x0C not 0: the wide frame
};

enum
{
    FEPANEL_OPEN_START  = 0x001,        // the first corner is pulled out by the edge width
    FEPANEL_OPEN_END    = 0x002,        // the last one
    FEPANEL_SMALL       = 0x004,        // 16-pixel corners
    FEPANEL_LINE_LEFT   = 0x008,
    FEPANEL_LINE_RIGHT  = 0x010,
    FEPANEL_GRADIENT_A  = 0x020,        // direction of the top and bottom lines' gradient
    FEPANEL_GRADIENT_B  = 0x040,
    FEPANEL_PLAIN       = 0x080,        // the list colour instead of the frame's
    FEPANEL_OTHER_TEX   = 0x100,        // the other corner textures
};

// FUNCTION: 0x000fae00 ?DrawFePanelEx@@ (NONMATCHING i6s 1992 -> 210: UVs and corners written field by field, the
// texture vectors in g_2dCorners[10..], colour choices as if / else with both stores in each arm, the real 2D draw
// bodies in the harness. About 3,000 climbed orders of the corner stores. Left: the order of the c[2]..c[7] stores and
// their loads, and in the four line quads the game copies `line + q[0]` into a new register (`movaps xmm3,xmm1`)
// where ours adds in place or folds the memory operand)
// Five textured rects (top-left corner, left edge, centre, top-right block, bottom-right corner) in the fill colour,
// then the frame lines as gradient quads: left, right, top and bottom.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctxp)
{
    const SFePanelCtx *ctx = (const SFePanelCtx *)ctxp;
    CVec4 fill = spr->colour;
    CVec4 hi = g_fePanelColourA * spr->colour;
    CVec4 lo = g_fePanelColourB * spr->colour;
    if (ctx->style) {
        lo = g_fePanelColourWide * spr->colour;     // matching: the two products' operands in different orders,
        hi = spr->colour * g_fePanelColourWide;     // or VC computes one and copies it (the game computes both)
    }
    CVec4 mid = Lerp(lo, hi, 0.5f);
    CVec2 px = ctx->invSize * spr->size;
    CVec2 edge = px * g_fePanelEdge;
    CVec2 line = px * 2.0f;
    CVec2 origin(0.0f, 0.0f);
    if (ctx->style) {
        edge = px * g_fePanelLineW * 0.5f;
        line = px * g_fePanelLineW;
    }
    CVec2 corner;
    if (!(ctx->flags & FEPANEL_PLAIN) && !(ctx->flags & FEPANEL_OTHER_TEX)) {
        if (ctx->flags & FEPANEL_SMALL) {
            corner = px * g_fePanelCorner[1];
            Set2DTextureOutOfLine(g_fePanelTexA);
        } else {
            corner = px * g_fePanelCorner[0];
            Set2DTextureOutOfLine(g_fePanelTexB);
        }
        fill = lo;
    } else {
        C2DTexture *tex;
        if (ctx->flags & FEPANEL_SMALL) {
            corner = px * g_fePanelCorner[1];
            tex = g_fePanelTexD;
        } else {
            corner = px * g_fePanelCorner[0];
            tex = g_fePanelTexC;
        }
        Set2DTexture(tex);
        if (ctx->flags & FEPANEL_PLAIN) {
            lo = g_feListColour;
            fill = lo;
        } else if (ctx->flags & FEPANEL_OTHER_TEX) {
            fill = lo;
        }
    }
    CVec2 *c = g_2dCorners;
    if (ctx->flags & FEPANEL_OPEN_START)
        c[0] = spr->pos - edge;
    else
        c[0] = spr->pos;
    c[1] = c[0] + corner;
    if (ctx->flags & FEPANEL_OPEN_END)
        c[9] = spr->size + spr->pos + edge;
    else
        c[9] = spr->size + spr->pos;
    c[8] = c[9] - corner;
    float left = c[1].x;
    c[2].x = spr->pos.x;
    c[3].x = left;
    c[4].x = left;
    c[3].y = spr->size.y + spr->pos.y;
    float top = spr->pos.y;
    c[5].y = c[3].y;
    c[4].y = top;
    c[7].y = c[8].y;
    float right = c[8].x;
    c[6].y = top;
    c[2].y = c[1].y;
    c[5].x = right;
    c[7].x = spr->size.x + spr->pos.x;
    c[6].x = right;
    CVec2 *uv = &c[10];
    if (ctx->flags & FEPANEL_OPEN_START) {
        uv[0].x = g_fePanelUvOpen[0].x;
        uv[0].y = g_fePanelUvOpen[0].y;
        uv[1].x = g_fePanelUvOpen[1].x;
        uv[1].y = g_fePanelUvOpen[1].y;
    } else {
        uv[0].x = g_fePanelUvFill[0].x;
        uv[0].y = g_fePanelUvFill[0].y;
        uv[1].x = g_fePanelUvFill[1].x;
        uv[1].y = g_fePanelUvFill[1].y;
    }
    uv[2].x = g_fePanelUvFill[0].x;
    uv[2].y = g_fePanelUvFill[0].y;
    uv[3].x = g_fePanelUvFill[1].x;
    uv[3].y = g_fePanelUvFill[1].y;
    uv[4].x = g_fePanelUvFill[0].x;
    uv[4].y = g_fePanelUvFill[0].y;
    uv[5].x = g_fePanelUvFill[1].x;
    uv[5].y = g_fePanelUvFill[1].y;
    uv[6].x = g_fePanelUvFill[0].x;
    uv[6].y = g_fePanelUvFill[0].y;
    uv[7].x = g_fePanelUvFill[1].x;
    uv[7].y = g_fePanelUvFill[1].y;
    if (ctx->flags & FEPANEL_OPEN_END) {
        uv[8].x = g_fePanelUvClosed[0].x;
        uv[8].y = g_fePanelUvClosed[0].y;
        uv[9].x = g_fePanelUvClosed[1].x;
        uv[9].y = g_fePanelUvClosed[1].y;
    } else {
        uv[8].x = g_fePanelUvFill[0].x;
        uv[8].y = g_fePanelUvFill[0].y;
        uv[9].x = g_fePanelUvFill[1].x;
        uv[9].y = g_fePanelUvFill[1].y;
    }
    Draw2DRects((const C2DColour *)&fill, &origin, c, 5, uv);

    CVec2 *q = &c[20];
    CVec4 *col = (CVec4 *)&c[24];
    if (ctx->flags & FEPANEL_LINE_LEFT) {
        q[0].x = c[2].x - edge.x;
        q[0].y = (ctx->flags & FEPANEL_OPEN_START) ? c[2].y : c[0].y - edge.y;
        q[1].x = q[0].x;
        q[1].y = c[3].y + edge.y;
        q[2].x = q[0].x + line.x;
        q[3].x = q[2].x;
        q[2].y = q[0].y;
        q[3].y = q[1].y;
        col[0] = lo;
        col[2] = lo;
        col[1] = hi;
        col[3] = hi;
        DrawFeColouredQuad(&origin, q, 4, col);
    }
    if (ctx->flags & FEPANEL_LINE_RIGHT) {
        q[0].x = c[7].x - edge.x;
        q[1].x = q[0].x;
        float y0 = c[6].y - edge.y;
        q[1].y = (ctx->flags & FEPANEL_OPEN_END) ? c[7].y : edge.y + c[9].y;
        q[2].x = line.x + q[0].x;
        q[0].y = y0;
        q[3].x = q[2].x;
        q[2].y = y0;
        q[3].y = q[1].y;
        col[0] = hi;
        col[2] = hi;
        col[1] = lo;
        col[3] = lo;
        DrawFeColouredQuad(&origin, q, 4, col);
    }
    // the top line, right to left
    float topY = c[6].y - edge.y;
    q[0].y = topY;
    q[0].x = c[7].x + edge.x;
    float topX = (ctx->flags & FEPANEL_OPEN_START) ? c[4].x : c[0].x;
    q[1].x = topX;
    q[1].y = topY;
    q[2].x = q[0].x;
    q[3].x = topX;
    q[2].y = line.y + topY;
    q[3].y = q[2].y;
    if (ctx->flags & FEPANEL_GRADIENT_A) {
        col[0] = hi;
        col[2] = hi;
        col[3] = mid;
        col[1] = mid;
    } else {
        if (ctx->flags & FEPANEL_GRADIENT_B) {
            col[2] = mid;
            col[0] = mid;
        } else {
            col[2] = hi;
            col[0] = hi;
        }
        col[1] = lo;
        col[3] = lo;
    }
    DrawFeColouredQuad(&origin, q, 4, col);
    // the bottom line, right to left
    float x, y;
    if (ctx->flags & FEPANEL_OPEN_END) {
        x = c[5].x;
        y = c[5].y;
    } else {
        y = c[9].y;
        x = c[9].x + edge.x;
    }
    q[0].x = x;
    q[1].x = c[2].x - edge.x;
    q[2].x = q[0].x;
    float botY = y - edge.y;
    q[2].y = line.y + botY;
    q[0].y = botY;
    q[3].y = q[2].y;
    q[1].y = botY;
    q[3].x = q[1].x;
    if (ctx->flags & FEPANEL_GRADIENT_A) {
        col[0] = lo;
        col[2] = lo;
        col[1] = mid;
        col[3] = mid;
    } else {
        if (ctx->flags & FEPANEL_GRADIENT_B) {
            col[0] = mid;
            col[2] = mid;
        } else {
            col[0] = lo;
            col[2] = lo;
        }
        col[3] = hi;
        col[1] = hi;
    }
    DrawFeColouredQuad(&origin, q, 4, col);
}
