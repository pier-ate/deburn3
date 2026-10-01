// CRGBA: packed 8-bit colour. Float colours are CVec4s with 1.0 = 128 (PS2-style scale; 2.0 is
// full brightness), clamped to 255 when packed.
#ifndef CORE_COLOUR_H
#define CORE_COLOUR_H

#include "core/vec4.h"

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
