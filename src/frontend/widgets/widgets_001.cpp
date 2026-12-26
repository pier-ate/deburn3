// Front-end "fading bar" sprite helpers (config/tu_split.csv tu 281, 0xB52A0-0xB5770,
// .CRT$XCU segment 266: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"

const float krColourUnit = 1.0f / 255.0f;       // 0x0039527C

#include "frontend/febar.h"
#include "core/conv.h"

// FUNCTION: 0x000b52a0
void CFeBarSprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *centreCol, float frac, const CVec4 *outerCol)
{
    CONV_STACK(centreCol);
    data.centre[0] = (unsigned char)(centreCol->x * 255.0f);
    data.centre[1] = (unsigned char)(centreCol->y * 255.0f);
    data.centre[2] = (unsigned char)(centreCol->z * 255.0f);
    data.centre[3] = (unsigned char)(centreCol->w * 255.0f);
    data.outer[0] = (unsigned char)(outerCol->x * 255.0f);
    data.outer[1] = (unsigned char)(outerCol->y * 255.0f);
    data.outer[2] = (unsigned char)(outerCol->z * 255.0f);
    data.outer[3] = (unsigned char)(outerCol->w * 255.0f);
    data.fadeFrac = frac;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 off = *pivot * *size;
    pos = *anchor - off;
    this->size = *size;
    colour = white;
    draw = DrawFeBar;
}

// Two calls into the 2D library's quad queue (pilot: render2d), called with the corners in EAX.
// 0x1C7EC0: four corners (EAX), an origin, the count and one colour per corner.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);
// 0x1C7C90: four corners (EAX), one colour (ECX), an origin and the count.
// m33x: declared under its real name (cg1/render2d/render2d_006.cpp); as `DrawFeSolidQuad` it was unresolved in the harness and in
// the whole-program link alike (three pushes instead of ECX and two).
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);   // the game's order (esc100)

// The two quad calls with their origin as a by-reference temporary (the game builds a fresh (0, 0) per call).
static __forceinline void ColouredQuad(const CVec2 &origin, const CVec2 *corners, const CVec4 *colours)
{
    DrawFeColouredQuad(&origin, corners, 4, colours);
}
static __forceinline void SolidQuad(const CVec4 &colour, const CVec2 &origin, const CVec2 *corners)
{
    Draw2DStrip(&colour, &origin, corners, 4);
}

// a + b + c added in the order written: VC keeps by-reference operands in source order.
static __forceinline float SumInOrder(const float &a, const float &b, const float &c)
{
    float sum = a;
    sum += b;
    sum += c;
    return sum;
}

// FUNCTION: 0x000b53f0 (matched m35x 11 -> 0, 6 builds: the dead read of side.y below. Older: m33x 127 -> 11, 30 builds + 32 pads: Draw2DStrip under its real name, ci before co. Left: the third quad's bottom y, game
// `movaps xmm2,xmm0; addss xmm2,[side.y]`, ours loads side.y first (the last operand order of m16w / l2x). Same 11: `side + q[0]`, the end by
// component or through a helper adding in order, q declared first, every number of symbols. Worse: plain sums for the x 20, no CONV_EXPOSE 51, side / mid built by a
// constructor 261+. The notes below were made against wrong callees. m21w 33 unchanged, 35 builds on `ci` first (56): what puts the products right is the value SolidQuad gets: with co there 23, with cols[2] 34 (neither is the game's), so the vector
// passed by address always ranks second; ci / cols / co in one struct 67, a copy for the call, both exposed, fill orders 56-68. m17w 33 unchanged, 12 builds on `ci` first (56): co exposed or its second copy taken from the first 56, ci / co in one struct or array 64-76; co takes XMM0 in every order.
// m16w 33 unchanged, 39 builds on `ci` first (56): intrinsics or helpers for the two products 56-128, products in equal arms 87-239, the cols fill in equal arms 67-203. m14w 33 unchanged, 34 forms on `ci` before `co` (the game's order: its first product goes to cols[2..3]; 56 = the colour in XMM0, game
// XMM1, plus the third quad): equal arms on colour, scale, inner or a stored colour 67-72, named products / `*=` / a Tint helper 56, a colour copy 224-294. m12w 33 unchanged, 10 forms: outer / q declared first, const references 33, equal arms on inner / outer 44, inner exposed 91. m10w 33 unchanged, 13 forms: ci before co (slots right, products turned) 56, with the factors turned round
// 77-104; the third quad's bottom right corner per component, `* one` on either term 87. l2x 37 -> 33: `mid` exposed too, and the third quad's x through SumInOrder (the game's order; alone 70). Left: that quad's bottom y (game `movaps xmm2,xmm0; addss xmm2,[side.y]`, ours loads side.y first); i4x 70 -> 37: `side` exposed. Left then: the game computes ci (inner, frame's first slot) before co; with that order in the source the slots are right but the products take other registers (60, about 600 forms: declaration order, helpers, fill order, pins), and the third quad's bottom y loads side.y first; h14w 81 -> 70: data->fadeFrac (or bar->size.x) read into a local before the product; either operand order with the local gives 70, without it 81; side written member by member 264; older: h11w 341 -> 81: two size vectors (`side`, `mid`), each quad is its top left corner, the bottom right one = corner + size, and the other two copied component by component from those; left: the game computes ci before co (inner in the frame's first slot; that order costs the product registers here: 107), `side.y + pos.y` in the first quad, and the third quad's sum loads mid.x, side.x, then adds pos.x; tried ~3000 combinations of statement order, helpers, sums; older: w50b 368 -> 341:each quad call's origin is a fresh by-reference CVec2(0, 0) temporary (ColouredQuad / SolidQuad: the game zeroes and stores one per call); now our frame is 0xAC vs 0xBC and the game computes fadeW / margin / h after both colour products and builds each quad as tl, tl + (margin, h) through CVec2 temporaries ([0x50] = (margin, h), copied to [0x28]; (fadeW, h) at [0x50] for quad 2; q[1] = (q0.x, br.y), q[2] = (br.x, q0.y)); tried w50b: `RectCorners(q, tl, size)` with `br = tl + size` (388, worse than the per-corner CVec2 stores), two named colour-product temporaries (362 before the origin fix, worse than the nested form); older: the game builds each corner pair through CVec2 temporaries in different order (about 130 lines differ); tried: one natural form)
// Draws the bar as three quads: the outer colour fades into the centre colour over the outer
// quarters, with a solid middle.
void DrawFeBar(CFeBarSprite *bar, CFeBarData *data)
{
    CVec4 inner;
    inner.x = (float)data->centre[0];
    inner.y = (float)data->centre[1];
    inner.z = (float)data->centre[2];
    inner.w = (float)data->centre[3];
    CVec4 outer;
    outer.x = (float)data->outer[0];
    outer.y = (float)data->outer[1];
    outer.z = (float)data->outer[2];
    outer.w = (float)data->outer[3];
    CVec4 cols[4];
    // m33x: the centre colour first, as in the game (33 -> 11 with the real Draw2DStrip)
    CVec4 ci;
    ci = inner * (bar->colour * krColourUnit);
    CVec4 co;
    co = outer * (bar->colour * krColourUnit);
    float fadeFrac = data->fadeFrac;    // h14w: read into a local (81 -> 70)
    float fadeW = bar->size.x * fadeFrac;
    float margin = (bar->size.x - fadeW) * 0.5f;
    CVec2 side;                         // size of each fading end
    // m35x, needed for the match: a dead read, no code. side.y gets its symbol number here, below q[0].y's, so the third quad's bottom edge
    // `q[0].y + side.y` takes q[0].y first, as in the game (11 -> 0)
#if defined(_M_IX86) && _MSC_VER < 1400
    { float z = side.y; }               // not set yet: only for the matching compiler
#endif
    CONV_EXPOSE(side);                  // matching: its address escapes in the game (70 -> 37)
    side = CVec2(margin, bar->size.y);
    CVec2 mid;                          // size of the solid middle
    CONV_EXPOSE(mid);                   // matching: as side
    mid = CVec2(fadeW, bar->size.y);
    CVec2 q[4];                         // top left, bottom left, top right, bottom right

    cols[0] = co;
    cols[1] = co;
    cols[2] = ci;
    cols[3] = ci;
    q[0] = bar->pos;
    q[3] = side + bar->pos;
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    ColouredQuad(CVec2(0.0f, 0.0f), q, cols);

    q[0] = CVec2(bar->pos.x + side.x, bar->pos.y);
    q[3] = mid + q[0];
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    SolidQuad(ci, CVec2(0.0f, 0.0f), q);

    cols[0] = ci;
    cols[1] = ci;
    cols[2] = co;
    cols[3] = co;
    q[0] = CVec2(SumInOrder(mid.x, side.x, bar->pos.x), bar->pos.y);
    q[3] = q[0] + side;
    q[1].x = q[0].x;
    q[1].y = q[3].y;
    q[2].x = q[3].x;
    q[2].y = q[0].y;
    ColouredQuad(CVec2(0.0f, 0.0f), q, cols);
}
