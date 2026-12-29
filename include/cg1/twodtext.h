// 2D library: small drawing helpers of the functions that draw text (render2d/sprites 0x1C2110, 0x1C2210, 0x1C5230, 0x1C5330 and
// hud/awardmessage.cpp's AwardScoreDraw 0x55400).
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

// Draw2DTexturedStrip (0x1C7710) of the shared corner/uv arrays at a by-reference offset.
inline void DrawStripRef(const CVec4 *colour, const CVec2 &origin, int n)
{
    Draw2DTexturedStrip(colour, &origin, g_2dCorners, n, g_2dUVs);
}

// The same with a texture. DrawTexStrip and DrawTexRects must stay __forceinline.
__forceinline void DrawTexStrip(const CVec4 *colour, const CVec2 &origin, int n, C2DTexture *tex)
{
    Set2DTexture(tex);
    Draw2DTexturedStrip(colour, &origin, g_2dCorners, n, g_2dUVs);
}

// Draw2DRects (0x1C7430) of the shared corner/uv arrays at a by-reference offset.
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
