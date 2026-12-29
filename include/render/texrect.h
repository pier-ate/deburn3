// CTexRect: which part of a texture a box, a panel or a bar of the menus and the HUD shows, in texture coordinates; mostly given in
// pixels and divided at the start of the program. The names are ours.
// The constructors must build both corners in locals and then copy them, as the start-up code does (0x2B4EA0 for 0x5723F8).
#ifndef RENDER_TEXRECT_H
#define RENDER_TEXRECT_H

#include "core/vec2.h"

enum ETexMirror { TEX_NORMAL, TEX_MIRROR_U, TEX_MIRROR_V };

// The rectangle: the texture coordinates of its two corners.
struct CTexRect
{
    CVec2 uv0, uv1;

    CTexRect() {}

    // Two corners in texture coordinates (start-up functions 0x2B6C00 for 0x572748, 0x2B72F0 for 0x572848).
    CTexRect(float u0, float v0, float u1, float v1)
    {
        CVec2 corner0(u0, v0);
        CVec2 corner1(u1, v1);
        uv0 = corner0;
        uv1 = corner1;
    }

    // Two corners in pixels of a texture of `texture` pixels (the three of the framed panel, 0x5727F8, 0x5727E0, 0x572838).
    CTexRect(const CVec2 &first, const CVec2 &last, const CVec2 &texture)
    {
        CVec2 a = first / texture;
        CVec2 b = last / texture;
        uv0 = a;
        uv1 = b;
    }

    // A picture of `size` pixels at `pos` of a texture of `texture` pixels (0x2647B0 for 0x54F358). The sums must stay
    // written per component, not with CVec2's operator+, and the function must stay __forceinline: the game has no copy of it.
    static __forceinline CTexRect OfPicture(const CVec2 &pos, const CVec2 &size, const CVec2 &texture)
    {
        CTexRect r;
        r.uv0 = pos / texture;
        CVec2 extent = size / texture;
        r.uv1 = CVec2(r.uv0.x + extent.x, r.uv0.y + extent.y);
        return r;
    }

    // A picture of width x height pixels at (x, y); invWidth and invHeight belong to the texture. A mirrored one has a pair of corners exchanged.
    CTexRect(float x, float y, float width, float height, float invWidth, float invHeight, ETexMirror mirror)
    {
        if (mirror == TEX_NORMAL) {
            CVec2 a(x * invWidth, y * invHeight);
            CVec2 b((x + width) * invWidth, (y + height) * invHeight);
            uv0 = a;
            uv1 = b;
        } else if (mirror == TEX_MIRROR_U) {
            CVec2 a((x + width) * invWidth, y * invHeight);
            CVec2 b(x * invWidth, (y + height) * invHeight);
            uv0 = a;
            uv1 = b;
        } else {
            CVec2 a(x * invWidth, (y + height) * invHeight);
            CVec2 b((x + width) * invWidth, y * invHeight);
            uv0 = a;
            uv1 = b;
        }
    }
};

#endif
