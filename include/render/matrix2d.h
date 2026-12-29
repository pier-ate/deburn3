// A 2D transformation (rotation, scale and shift). The menus turn textured rectangles with it: the four corners are written down
// around the origin and turned: the medal (0xC7E9B), the flashing icons on the map (0xD7A10, 0xD7B25; only turned, the draw adds
// their place) and the other icons (0xF95B4).
#ifndef RENDER_MATRIX2D_H
#define RENDER_MATRIX2D_H

#include "core/vec2.h"

// p' = x * p.x + y * p.y + t
struct CMatrix2D
{
    CVec2 x;        // +0x00
    CVec2 y;        // +0x08
    CVec2 t;        // +0x10

    CMatrix2D() {}
    CMatrix2D(const CVec2 &ax, const CVec2 &ay, const CVec2 &at) : x(ax), y(ay), t(at) {}
    CMatrix2D(const CVec2 &ax, const CVec2 &ay) : x(ax), y(ay), t(0.0f, 0.0f) {}
    CMatrix2D(float xx, float xy, float yx, float yy, float tx, float ty)
        : x(xx, xy), y(yx, yy), t(tx, ty) {}
    // A rotation (no translation) from its cosine and sine.
    CMatrix2D(float c, float s) : x(c, -s), y(s, c), t(0.0f, 0.0f) {}
};

// 0x48090: dst and src on the stack (caller pops), count in ECX, matrix in EAX. dst may equal src.
// Must keep m before count.
void TransformPoints(CVec2 *dst, const CVec2 *src, const CMatrix2D &m, int count);

#endif
