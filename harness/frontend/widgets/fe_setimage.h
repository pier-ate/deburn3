// 0x1C19A0 CFeSprite::SetImage stand-in: the real body. With the header's declaration order
// (pos, pivot, size, colour, texture, uv0, uv1, flags) it compiles to the game's code byte for
// byte (TARGET-checked in build/agent_W4D_frontend_widgets/si/): this on the stack, size=ECX,
// pivot=EDI, uv1=EDX, ret 0x18, EBX/ESI used as temporaries. Needs Draw2DSprite.
#ifndef HARNESS_FE_SETIMAGE_H
#define HARNESS_FE_SETIMAGE_H
#include "frontend/scrollbar.h"
#include "common/conv.h"

void CFeSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *colour, CGtTexture *texture, const CVec2 *uv0,
                         const CVec2 *uv1, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
#ifndef FE_SETIMAGE_COLOUR_FREE         // the same for colour (h3s: C_vt_003AB5D0, 0xD5180 42 -> 33)
    CONV_STACK(colour);
#endif
    CONV_STACK(texture);
    // h3s: the pin makes the callers' UV locals escape. src/cg1/render2d/sprites.cpp's body has none; a TU whose
    // calls keep uv0 on the stack without it defines FE_SETIMAGE_UV0_FREE (C_vt_003AB4D0: 0xDE220 33 -> MATCH).
    // In CB3ImageRowComponent uv0 moves to a register without the pin (0xCB470 MATCH -> 13), so the pin is the default.
#ifndef FE_SETIMAGE_UV0_FREE
    CONV_STACK(uv0);
#endif
    CONV_STACK(flags);
    int *raw = (int *)this;
    raw[0xC] = (int)texture;
    raw[0xD] = flags;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    raw[0xA] = ((const int *)uv1)[0];
    raw[0xB] = ((const int *)uv1)[1];
    CVec2 off = *size * *pivot;
    this->pos = *pos - off;
    this->size = *size;
    this->colour = *colour;
    draw = Draw2DSprite;
}
#endif
