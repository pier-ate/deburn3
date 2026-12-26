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

    // A picture of `size` pixels at `pos` of a texture of `texture` pixels (0x2647B0 for 0x54F358; 5 instructions of the sums still differ:
    // the game loads the size first in both of them).
    static CTexRect OfPicture(const CVec2 &pos, const CVec2 &size, const CVec2 &texture)
    {
        CTexRect r;
        r.uv0 = pos / texture;
        r.uv1 = r.uv0 + size / texture;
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
