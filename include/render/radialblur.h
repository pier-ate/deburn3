// Speed/crash radial-blur parameters (TU render_022). Names are placeholders.
#ifndef RENDER_RADIALBLUR_H
#define RENDER_RADIALBLUR_H

#include "render/vec4.h"

// Small SSE helpers kept out of line in this TU.
CVec4 DivideInPlace(CVec4 &v, float s);     // 0x458C0 (v in ECX, s in XMM0, result slot EAX)
CVec4 CosV(const CVec4 &a);                 // 0x45910 (a in ECX, result slot EAX)

// The game's inline-asm cosine (one `fld/fcos/fstp` per call, separate output slot).
inline float CosF(float a)
{
    float r;
    __asm fld a
    __asm fcos
    __asm fstp r
    return r;
}

#endif
