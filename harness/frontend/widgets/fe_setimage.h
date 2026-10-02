// 0x1C19A0 CFeSprite::SetImage stand-in: the real body. With the header's declaration order
// (pos, pivot, size, colour, texture, uv0, uv1, flags) it compiles to the game's code byte for
// byte (TARGET-checked in build/agent_W4D_frontend_widgets/si/): this on the stack, size=ECX,
// pivot=EDI, uv1=EDX, ret 0x18, EBX/ESI used as temporaries. Needs Draw2DSprite.
#ifndef HARNESS_FE_SETIMAGE_H
#define HARNESS_FE_SETIMAGE_H
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"

void CFeSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *colour, CTexture *texture, const CVec2 *uv0,
                         const CVec2 *uv1, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(colour);
    CONV_STACK(texture);
    CONV_STACK(uv0);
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
