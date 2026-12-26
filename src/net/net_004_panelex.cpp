// The draw callback of SetupPanelEx's framed panel (config/tu_split.csv tu 347, 0xFAD30-0xFB810). It belongs to
// src/net/net_004.cpp; it has its own file because some twenty harness drivers include net_004.cpp beside their own
// DrawFePanelEx stand-in (only its address is taken there).
#define OWN_g_feArrowTexture            // (b6x) config/inobject_keep.txt
#include "net/fesprites.h"
#include "cg1/twod.h"
#include "render/texrect.h"
#include "frontend/fetextures.h"
#include "frontend/fefade.h"

// 0x001C7EC0: four corners (EAX), an origin, the count and one colour per corner on the stack.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);

// The panel corner textures (placeholder names; elements of the icon texture array).
#define g_fePanelTexB       (g_feArrowTexture[6])       // 0x0046466C
#define g_fePanelTexA       (g_feArrowTexture[7])       // 0x00464670
#define g_fePanelTexC       (g_feArrowTexture[8])       // 0x00464674
#define g_fePanelTexD       (g_feArrowTexture[9])       // 0x00464678
// The file's own constants are in net_004.cpp.
extern const CVec2    kPanelCorner[2];  // 0x00409800 (32, 32), 0x00409808 (16, 16): corner size in pixels
extern const float    krPanelLine;      // 0x00572808 (1.9)
extern const float    krPanelRim;       // 0x00572814 (1.0)
extern const CTexRect kOpenUVs;         // 0x005727E0
extern const CTexRect kPanelRect;       // 0x005727F8
extern const CTexRect kFrameClosedUVs;        // 0x00572838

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

// Matching: components read by value (i1p's accessor rule) keep the game's separate register copies.
static __forceinline float GX(const CVec2 &v) { return v.x; }
static __forceinline float GY(const CVec2 &v) { return v.y; }
static __forceinline void SetR(CVec2 &d, const float &x, const float &y) { d.x = x; d.y = y; }

// FUNCTION: 0x000fae00 ?DrawFePanelEx@@ (m8h 54 -> MATCH: equal arms on the ADDRESS of g_fePanelColourWide (m5c: VC no longer shares the two
// equal products, 28), edge.x + c[7].x in the top line (22), `pos.x + zero` in c[7]'s sum (turns 0xFB30C, the last pair m5c / m6c could
// not move, but merges the two sums of c[9]), equal arms on the address of size in c[9]'s first arm (keeps them apart, 16), and the
// colour stores of the bottom line in the game's order (16 -> 0; operand addresses only). i6s 1992 -> 210: UVs written field by field, the
// texture vectors in g_2dCorners[10..], colour choices as if / else with both stores in each arm, the real 2D draw bodies in the
// harness. j1s 210 -> 54: every corner through Set(x, y) in plain order with by-value component reads, the whole corner
// set in both arms of each flag test)
// Five textured rects (top-left corner, left edge, centre, top-right block, bottom-right corner) in the fill colour,
// then the frame lines as gradient quads: left, right, top and bottom.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctxp)
{
    const SFePanelCtx *ctx = (const SFePanelCtx *)ctxp;
    CVec4 fill = spr->colour;
    CVec4 lo = g_feFade.m_panelB * spr->colour;
    CVec4 hi = g_feFade.m_panelA * spr->colour;
    // matching: the game computes this product twice; equal arms on the address keep VC from sharing it
    CVec4 wideLo = *(ctxp ? &g_feFade.m_panelWide : &g_feFade.m_panelWide) * spr->colour;
    CVec4 wideHi = g_feFade.m_panelWide * spr->colour;
    if (ctx->style) {
        lo = wideLo;
        hi = wideHi;
    }
    CVec4 mid = Lerp(lo, hi, 0.5f);
    CVec2 px = spr->size * ctx->invSize;
    CVec2 edge = px * krPanelRim;
    CVec2 line = px * 2.0f;
    CVec2 origin(0.0f, 0.0f);
    if (ctx->style) {
        edge = px * krPanelLine * 0.5f;
        line = px * krPanelLine;
    }
    CVec2 corner;
    if (!(ctx->flags & FEPANEL_PLAIN) && !(ctx->flags & FEPANEL_OTHER_TEX)) {
        if (ctx->flags & FEPANEL_SMALL) {
            corner = px * kPanelCorner[1];
            Set2DTextureOutOfLine(g_fePanelTexA);
        } else {
            corner = px * kPanelCorner[0];
            Set2DTextureOutOfLine(g_fePanelTexB);
        }
        fill = lo;
    } else {
        C2DTexture *tex;
        if (ctx->flags & FEPANEL_SMALL) {
            corner = px * kPanelCorner[1];
            tex = g_fePanelTexD;
        } else {
            corner = px * kPanelCorner[0];
            tex = g_fePanelTexC;
        }
        Set2DTexture(tex);
        if (ctx->flags & FEPANEL_PLAIN) {
            lo = g_feFade.m_black;
            fill = lo;
        } else if (ctx->flags & FEPANEL_OTHER_TEX) {
            fill = lo;
        }
    }
    float zero = 0.0f;                  // matching: gives pos.x a number of its own in c[7]'s sum (no instruction)
    CVec2 *c = g_2dCorners;
    if (ctx->flags & FEPANEL_OPEN_START)
        c[0] = spr->pos - edge;
    else
        c[0] = spr->pos;
    c[1] = c[0] + corner;
    if (ctx->flags & FEPANEL_OPEN_END)
        c[9] = spr->pos + *(ctxp ? &spr->size : &spr->size) + edge;     // matching: equal arms keep this sum apart from the else arm's
    else
        c[9] = spr->size + spr->pos;
    c[8] = c[9] - corner;
    c[2].Set(GX(spr->pos), GY(c[1]));
    c[3].Set(GX(c[1]), GY(spr->size) + GY(spr->pos));
    c[4].Set(GX(c[1]), GY(spr->pos));
    c[5].Set(GX(c[8]), GY(c[3]));
    c[6].Set(GX(c[8]), GY(c[4]));
    c[7].Set((GX(spr->pos) + zero) + GX(spr->size), GY(c[8]));
    CVec2 *uv = &c[10];
    if (ctx->flags & FEPANEL_OPEN_START) {
        uv[0].x = kOpenUVs.uv0.x;
        uv[0].y = kOpenUVs.uv0.y;
        uv[1].x = kOpenUVs.uv1.x;
        uv[1].y = kOpenUVs.uv1.y;
    } else {
        uv[0].x = kPanelRect.uv0.x;
        uv[0].y = kPanelRect.uv0.y;
        uv[1].x = kPanelRect.uv1.x;
        uv[1].y = kPanelRect.uv1.y;
    }
    uv[2].x = kPanelRect.uv0.x;
    uv[2].y = kPanelRect.uv0.y;
    uv[3].x = kPanelRect.uv1.x;
    uv[3].y = kPanelRect.uv1.y;
    uv[4].x = kPanelRect.uv0.x;
    uv[4].y = kPanelRect.uv0.y;
    uv[5].x = kPanelRect.uv1.x;
    uv[5].y = kPanelRect.uv1.y;
    uv[6].x = kPanelRect.uv0.x;
    uv[6].y = kPanelRect.uv0.y;
    uv[7].x = kPanelRect.uv1.x;
    uv[7].y = kPanelRect.uv1.y;
    if (ctx->flags & FEPANEL_OPEN_END) {
        uv[8].x = kFrameClosedUVs.uv0.x;
        uv[8].y = kFrameClosedUVs.uv0.y;
        uv[9].x = kFrameClosedUVs.uv1.x;
        uv[9].y = kFrameClosedUVs.uv1.y;
    } else {
        uv[8].x = kPanelRect.uv0.x;
        uv[8].y = kPanelRect.uv0.y;
        uv[9].x = kPanelRect.uv1.x;
        uv[9].y = kPanelRect.uv1.y;
    }
    Draw2DRects((const C2DColour *)&fill, &origin, c, 5, uv);

    CVec2 *q = &c[20];
    CVec4 *col = (CVec4 *)&c[24];
    if (ctx->flags & FEPANEL_LINE_LEFT) {
        // both arms set the whole corner (VC moves the common x out), here and below
        if (ctx->flags & FEPANEL_OPEN_START)
            q[0].Set(GX(c[2]) - GX(edge), GY(c[2]));
        else
            q[0].Set(c[2].x - GX(edge), GY(c[0]) - GY(edge));
        q[1].Set(GX(q[0]), GY(c[3]) + GY(edge));
        q[2].Set(GX(q[0]) + GX(line), GY(q[0]));
        q[3].Set(GX(q[2]), GY(q[1]));
        col[0] = lo;
        col[2] = lo;
        col[1] = hi;
        col[3] = hi;
        DrawFeColouredQuad(&origin, q, 4, col);
    }
    if (ctx->flags & FEPANEL_LINE_RIGHT) {
        q[0].Set(GX(c[7]) - GX(edge), GY(c[6]) - GY(edge));
        if (ctx->flags & FEPANEL_OPEN_END)
            q[1].Set(GX(q[0]), GY(c[7]));
        else
            q[1].Set(GX(q[0]), GY(c[9]) + GY(edge));
        q[2].Set(GX(q[0]) + GX(line), GY(q[0]));
        q[3].Set(GX(q[2]), GY(q[1]));
        col[0] = hi;
        col[2] = hi;
        col[1] = lo;
        col[3] = lo;
        DrawFeColouredQuad(&origin, q, 4, col);
    }
    // the top line, right to left
    q[0].Set(GX(edge) + GX(g_2dCorners[7]), GY(c[6]) - GY(edge));
    if (ctx->flags & FEPANEL_OPEN_START)
        q[1].Set(GX(c[4]), GY(q[0]));
    else
        SetR(q[1], GX(c[0]), GY(q[0]));
    q[2].Set(GX(q[0]), GY(line) + GY(q[0]));
    q[3].Set(GX(q[1]), GY(q[2]));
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
    if (ctx->flags & FEPANEL_OPEN_END)
        q[0].Set(GX(c[5]), GY(c[5]) - GY(edge));
    else
        q[0].Set((GX(edge) + zero) + GX(c[9]), GY(c[9]) - GY(edge));    // matching: as in c[7], a number of its own for edge.x
    q[1].Set(GX(c[2]) - GX(edge), GY(q[0]));
    q[2].Set(GX(q[0]), GY(line) + GY(q[0]));
    q[3].Set(GX(q[1]), GY(q[2]));
    if (ctx->flags & FEPANEL_GRADIENT_A) {
        col[0] = lo;
        col[2] = lo;
        col[1] = mid;
        col[3] = mid;
    } else {
        if (ctx->flags & FEPANEL_GRADIENT_B) {
            col[2] = mid;
            col[0] = mid;
        } else {
            col[2] = lo;
            col[0] = lo;
        }
        col[1] = hi;
        col[3] = hi;
    }
    DrawFeColouredQuad(&origin, q, 4, col);
}
