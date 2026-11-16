// 2D library: the by-reference draw helpers of the text draw callbacks (esc176; names are placeholders).
// Used by render2d_005 (0x1C2110, 0x1C2210, 0x1C5230, 0x1C5330) and hud/strikeout.cpp (StrikeScoreDraw 0x55400).
//
// The callbacks pass their offsets BY REFERENCE to these helpers. An rvalue argument (`size * scale`,
// `CVec2(0, 0)`, `Vec2(nx, ny)`) then lives in a reference temporary, and the draws' temporaries share one
// slot (the game's zero origin reuses the first draw's slot; the outline's two ring temporaries and the zero
// share one slot). Vec2 returns through a named local (VC7.1 has no NRVO), so its value is built in its own
// slot and copied into the reference temporary with two integer moves, as the game does. The textured helpers
// bind the texture after the offset argument is evaluated, so the offset product comes before the
// Set2DTexture compare. Kept out of cg1/twod.h, which ~70 headers and TUs include.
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

// esc678: DrawTexStrip / DrawTexRects are __forceinline (no out-of-line copies in the game; the whole-program
// link called them from 0x1C2110 / 0x1C5230, both harness MATCHes).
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
