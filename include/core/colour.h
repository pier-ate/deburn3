// CRGBA: packed 8-bit colour. Float colours are CVec4s with 1.0 = 128 (PS2-style scale; 2.0 is
// full brightness), clamped to 255 when packed. There is no lower clamp: a negative value wraps round to a bright one.
#ifndef CORE_COLOUR_H
#define CORE_COLOUR_H

#include "core/vec4.h"

// The colour of a vertex as RenderWare takes it (red in the first byte); Direct3D's own colours have blue there.
struct CRGBA
{
    unsigned char r, g, b, a;

    // 0x00011F10 (out-of-line copy): this in ESI, colour in ECX.
    void Set(const CVec4 &colour)
    {
        CVec4 c = colour * 128.0f;
        int ir = Min((int)c.x, 255);
        int ig = Min((int)c.y, 255);
        int ib = Min((int)c.z, 255);
        int ia = Min((int)c.w, 255);
        r = (unsigned char)ir;
        g = (unsigned char)ig;
        b = (unsigned char)ib;
        a = (unsigned char)ia;
    }
};

#endif
