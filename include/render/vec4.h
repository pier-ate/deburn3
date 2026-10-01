// 16-byte SSE vector (x, y, z, w). TODO(merge): shared maths type; move to include/core next to
// the CVec4 of research case08 (0x11610).
#ifndef RENDER_VEC4_H
#define RENDER_VEC4_H

#include <xmmintrin.h>

union CVec4
{
    __m128 v;
    struct { float x, y, z, w; };
};

#endif
