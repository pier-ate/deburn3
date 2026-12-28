// A bar of the menus that fades from one colour in the middle to another at both ends.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"

const float krColourUnit = 1.0f / 255.0f;       // 0x0039527C

#include "frontend/febar.h"
#include "core/conv.h"

// FUNCTION: 0x000b52a0
// Sets the bar up: `centreCol` over the share `solidShare` of its width in the middle, `outerCol` at the ends.
void CFeBarSprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *centreCol, float solidShare, const CVec4 *outerCol)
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
    data.solidShare = solidShare;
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

// The drawing functions of the 2D library, with one colour per corner and with one for all.
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours);    // 0x1C7EC0
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);                // 0x1C7C90

// The same for four corners. The origin must be a reference.
static __forceinline void ColouredQuad(const CVec2 &origin, const CVec2 *corners, const CVec4 *colours)
{
    DrawFeColouredQuad(&origin, corners, 4, colours);
}
static __forceinline void SolidQuad(const CVec4 &colour, const CVec2 &origin, const CVec2 *corners)
{
    Draw2DStrip(&colour, &origin, corners, 4);
}

// a + b + c, added in this order. The references must stay.
static __forceinline float SumInOrder(const float &a, const float &b, const float &c)
{
    float sum = a;
    sum += b;
    sum += c;
    return sum;
}

// FUNCTION: 0x000b53f0
// Draws the bar in three pieces: the left end from the outer colour to the centre colour, the middle in the centre colour,
// and the right end back to the outer colour.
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
    // ci must stand before co.
    CVec4 ci;
    ci = inner * (bar->colour * krColourUnit);
    CVec4 co;
    co = outer * (bar->colour * krColourUnit);
    float solidShare = data->solidShare;  // must be a local
    float solidWidth = bar->size.x * solidShare;
    float margin = (bar->size.x - solidWidth) * 0.5f;
    CVec2 side;                         // size of each fading end
    // ONLY-MATCHING: a read without effect; it changes the order of a sum in the third piece.
#if defined(_M_IX86) && _MSC_VER < 1400
    { float z = side.y; }               // not set yet: only for the matching compiler
#endif
    CONV_EXPOSE(side);                  // must stay
    side = CVec2(margin, bar->size.y);
    CVec2 mid;                          // size of the solid middle
    CONV_EXPOSE(mid);                   // must stay
    mid = CVec2(solidWidth, bar->size.y);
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
