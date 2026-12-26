// CTexRect: a rectangle of a texture in texture coordinates, made from pixels (q8x, 2026-12-26). The names are ours.
// The start-up code that fills one (0x2B4EA0 for 0x5723F8) builds both corners on the stack and copies them, so the type has a
// constructor with two named corners: a plain CVec2[2] is filled in place.
#ifndef RENDER_TEXRECT_H
#define RENDER_TEXRECT_H

#include "core/vec2.h"

enum ETexMirror { TEX_NORMAL, TEX_MIRROR_U, TEX_MIRROR_V };

struct CTexRect
{
    CVec2 uv0, uv1;

    CTexRect() {}

    // (q16x) Two corners in texture coordinates (0x2B4910 for 0x572748, 0x2B4B70 for 0x572848).
    CTexRect(float u0, float v0, float u1, float v1)
    {
        CVec2 a(u0, v0);
        CVec2 b(u1, v1);
        uv0 = a;
        uv1 = b;
    }

    // (q16x) Two corners in pixels of a texture of `texture` pixels (the three of the framed panel, 0x5727F8, 0x5727E0, 0x572838).
    CTexRect(const CVec2 &first, const CVec2 &last, const CVec2 &texture)
    {
        CVec2 a = first / texture;
        CVec2 b = last / texture;
        uv0 = a;
        uv1 = b;
    }

    // A picture of `size` pixels at `pos` of a texture of `texture` pixels (0x2647B0 for 0x54F358). The sums are written per component:
    // CVec2's operator+ loads the operands of the second one in the other order (q22x).
    // __forceinline: in the whole-program link the start-up code called it, and this copy, which the game does not have, stood behind the
    // game's last function and moved every library in .text by 0xC0 to 0xD0 (q24x).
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
