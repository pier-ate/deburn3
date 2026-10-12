// Front-end text sprite (config/tu_split.csv tu 343, 0xF9C00-0xFA4E0, .CRT$XCU segment 324:
// headers H1 H2 H3 H5 H4). 0xF9CE0 (the draw callback, 0x7FC bytes) is an MVP draft (B3_MVP) below.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f9c00
// 11 callers (0xBC480, 0xBD27B, 0xCB7FB, ...), all with lea'd CVec2 locals in ECX/EDX/ESI.
void CFeSpriteDef::SetupText(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                             float b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    m_2C = b + 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFeTextSprite;
}

// p566: DrawFeTextSprite is harness-visible (callees unresolved: /FORCE:UNRESOLVED in the drivers).
#include "cg1/twod.h"
#include "cg1/fenode.h"                 // Draw2DFlatRects

void DrawFeColouredQuad(const CVec2 *corners, const CVec2 *origin, int count, const CVec4 *colours);   // 0x1C7EC0

extern CVec4 g_feFadeColour1;           // 0x00557940 (g_feFade+0xC0)
extern CVec4 g_feBackdropColour;        // 0x00557980
extern CVec4 g_fePanelColourA;          // 0x005579A0
extern CVec4 g_fePanelColourB;          // 0x005579B0
extern float g_feBevelSize;             // 0x005726C8 (0.0 in the image)
extern CVec4 g_feBoxShades[4];          // 0x004094A0 (per-corner alpha of the fill: .5 .96 .57 1)
extern CVec4 g_feBoxShadow;             // 0x004094E0 (0 0 0 .35)

// The 2D library's scratch arrays, as this callback lays them out.
extern CVec4 g_feBoxColours[8];         // 0x0049FAD0 (= g_2dCorners)
extern CVec2 g_feBoxPts[8];             // 0x0049FB50
extern CVec2 g_feBoxRect[4];            // 0x0049FB90 (strip order: x0y0 x0y1 x1y0 x1y1)

static inline CVec4 FeMul4(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.x = a.x * b.x; r.y = a.y * b.y; r.z = a.z * b.z; r.w = a.w * b.w;
    return r;
}

// FUNCTION: 0x000f9ce0 DrawFeTextSprite (NONMATCHING MVP draft from the disassembly (mvploop10))
// The front-end box sprite (ctx = spr+0x20: the inverse size, flags m_28, shadow scale m_2C). Flags: 1 = fill
// (3 = flat g_feBackdropColour, else g_feFadeColour1 shaded per corner), 0x10 = drop shadow (right and bottom),
// 4 = bevelled edges (0x20 = flat edges in g_fePanelColourA).
void DrawFeTextSprite(CFeSpriteDef *spr, void *ctx)
{
    const float *c = (const float *)ctx;
    unsigned flags = *(const unsigned *)(c + 2);
    CVec4 hi = FeMul4(g_fePanelColourB, spr->colour);
    CVec4 lo = FeMul4(g_fePanelColourA, spr->colour);
    CVec4 mid1, mid;
    mid1.x = (lo.x - hi.x) * 0.2f + hi.x; mid1.y = (lo.y - hi.y) * 0.2f + hi.y;
    mid1.z = (lo.z - hi.z) * 0.2f + hi.z; mid1.w = (lo.w - hi.w) * 0.2f + hi.w;
    mid.x = (hi.x + lo.x) * 0.5f; mid.y = (hi.y + lo.y) * 0.5f;
    mid.z = (hi.z + lo.z) * 0.5f; mid.w = (hi.w + lo.w) * 0.5f;
    float ex = spr->size.x * c[0];
    float ey = spr->size.y * c[1];
    float bx = ex * g_feBevelSize;
    float by = ey * g_feBevelSize;
    CVec2 zero(0.0f, 0.0f);
    CVec2 *r = g_feBoxRect;
    r[0] = spr->pos;
    r[2].x = spr->size.x + spr->pos.x;
    r[1].y = spr->size.y + spr->pos.y;
    r[1].x = r[0].x;
    r[2].y = r[0].y;
    r[3].x = r[2].x;
    r[3].y = r[1].y;
    if (flags & 1) {
        if ((flags & 3) == 3) {
            CVec4 k = FeMul4(g_feBackdropColour, spr->colour);
            for (int i = 0; i < 4; i++)
                g_feBoxColours[i] = k;
        } else {
            CVec4 k = FeMul4(g_feFadeColour1, spr->colour);
            for (int i = 0; i < 4; i++)
                g_feBoxColours[i] = FeMul4(k, g_feBoxShades[i]);
        }
        DrawFeColouredQuad(r, &zero, 4, g_feBoxColours);
    }
    if (flags & 0x10) {
        CVec4 shadow = FeMul4(g_feBoxShadow, spr->colour);
        float sx = c[3] * ex;
        float sy = ey * c[3];
        CVec2 *p = g_feBoxPts;
        p[0].x = r[2].x;      p[0].y = r[0].y + sy;
        p[1].x = r[3].x + sx; p[1].y = r[3].y + sy;
        p[2].x = sx + r[0].x; p[2].y = r[3].y;
        p[3].x = r[2].x;      p[3].y = p[1].y;
        Draw2DFlatRects(p, &shadow, &zero, 2);
    }
    if (flags & 0x20) {
        lo = FeMul4(g_fePanelColourA, spr->colour);
        mid1 = lo;
        hi = lo;
        mid = lo;
    }
    if ((flags & 4) || (flags & 0x20)) {
        CVec2 *p = g_feBoxPts;
        // The left edge: a bar of 2*bevel width from the top-left to the bottom-left corner.
        p[0] = CVec2(r[0].x - bx, r[0].y - by);
        p[1] = CVec2(bx + r[0].x, r[0].y - by);
        p[2] = CVec2(r[0].x - bx, r[0].y + by);
        p[3] = CVec2(bx + r[0].x, r[0].y + by);
        p[4] = CVec2(r[1].x - bx, r[1].y - by);
        p[5] = CVec2(bx + r[1].x, r[1].y - by);
        p[6] = CVec2(r[1].x - bx, r[1].y + by);
        p[7] = CVec2(bx + r[1].x, r[1].y + by);
        for (int i = 0; i < 4; i++) {
            g_feBoxColours[i] = hi;
            g_feBoxColours[i + 4] = mid1;
        }
        DrawFeColouredQuad(p, &zero, 8, g_feBoxColours);
        // The right edge: the same bar, moved by the width.
        for (int i = 0; i < 4; i++) {
            g_feBoxColours[i] = mid;
            g_feBoxColours[i + 4] = lo;
        }
        CVec2 right(spr->size.x, 0.0f);
        DrawFeColouredQuad(p, &right, 8, g_feBoxColours);
        // The top edge, between the bars.
        p[0] = p[1];
        p[1] = p[3];
        p[2] = CVec2(r[2].x - bx, r[2].y - by);
        p[3] = CVec2(r[2].x - bx, r[2].y + by);
        g_feBoxColours[0] = hi;
        g_feBoxColours[1] = hi;
        g_feBoxColours[2] = mid;
        g_feBoxColours[3] = mid;
        DrawFeColouredQuad(p, &zero, 4, g_feBoxColours);
        // The bottom edge: the top one moved down by the height.
        g_feBoxColours[0] = mid1;
        g_feBoxColours[1] = mid1;
        g_feBoxColours[2] = lo;
        g_feBoxColours[3] = lo;
        CVec2 down(0.0f, spr->size.y);
        DrawFeColouredQuad(p, &down, 4, g_feBoxColours);
    }
}
