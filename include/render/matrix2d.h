// 2D affine transform used by the frontend/UI drawing code (callers 0xC7E9B, 0xD7A10, 0xD7B25,
// 0xF95B4, which transform 4-corner quads in place). Name is a placeholder.
#ifndef RENDER_MATRIX2D_H
#define RENDER_MATRIX2D_H

#include "core/vec2.h"

// p' = x * p.x + y * p.y + t
struct CMatrix2D
{
    CVec2 x;        // +0x00
    CVec2 y;        // +0x08
    CVec2 t;        // +0x10
};

// 0x48090: dst and src on the stack (caller pops), count in ECX, matrix in EAX. dst may equal src.
void TransformPoints(CVec2 *dst, const CVec2 *src, int count, const CMatrix2D &m);

#endif
