// 2D library: small drawing helpers of the functions that draw text with a shadow or an outline (cg1/render2d/sprites.cpp,
// frontend/render/menutext.cpp and textsprites.cpp, hud/awardmessage.cpp). They draw the same letters several times, each time moved
// by another offset. The letters' corners and uvs are in the shared arrays g_2dCorners and g_2dUVs.
//
// Must keep taking the offsets by reference, and Vec2 must keep returning a named local: that decides how the callers
// lay out their stack. Must stay out of cg1/twod.h, which many files include.
#ifndef CG1_TWODTEXT_H
#define CG1_TWODTEXT_H

#include "cg1/twod.h"

inline CVec2 Vec2(float x, float y)
{
    CVec2 r;
    r.x = x;
    r.y = y;
    return r;
}

// Draws the first n points of the shared arrays as a strip (Draw2DTexturedStrip 0x1C7710), moved by `origin`, with the texture set last.
inline void DrawStripRef(const CVec4 *colour, const CVec2 &origin, int n)
{
    Draw2DTexturedStrip(colour, &origin, g_2dCorners, n, g_2dUVs);
}

// The same, but sets the texture first. DrawTexStrip and DrawTexRects must stay __forceinline.
__forceinline void DrawTexStrip(const CVec4 *colour, const CVec2 &origin, int n, C2DTexture *tex)
{
    Set2DTexture(tex);
    Draw2DTexturedStrip(colour, &origin, g_2dCorners, n, g_2dUVs);
}

// The same for n rectangles, two corners each (Draw2DRects 0x1C7430).
inline void DrawRectsRef(const CVec4 *colour, const CVec2 &origin, int n)
{
    Draw2DRects((const C2DColour *)colour, &origin, g_2dCorners, n, g_2dUVs);
}

__forceinline void DrawTexRects(const CVec4 *colour, const CVec2 &origin, int n, C2DTexture *tex)
{
    Set2DTexture(tex);
    Draw2DRects((const C2DColour *)colour, &origin, g_2dCorners, n, g_2dUVs);
}

#endif
