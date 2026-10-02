// A front-end "fading bar" sprite record: a 0x40-byte CFeSpriteDef-like record built by
// 0xB52A0 (widgets_001) and drawn by 0xB53F0: a quad whose left and right quarters fade between
// two byte colours (+0x20 and +0x24). Names are placeholders. (W4D)
#ifndef FRONTEND_FEBAR_H
#define FRONTEND_FEBAR_H

#include "core/vec2.h"
#include "core/vec4.h"

// The payload of the record (+0x20): what the draw callback receives as its second argument.
struct CFeBarData
{
    unsigned char  centre[4];           // RGBA bytes of the middle and inner edges
    unsigned char  outer[4];            // RGBA bytes of the outer edges
    float          fadeFrac;            // fraction of the width kept at full colour
};

struct CFeBarSprite
{
    CVec2          pos;                 // +0x00 top-left (anchor - pivot * size)
    CVec2          size;                // +0x08
    CVec4          colour;              // +0x10 (set to 1,1,1,1; the draw multiplies by it)
    CFeBarData     data;                // +0x20
    char           m_2C[0x3C - 0x2C];
    void         (*draw)(CFeBarSprite *bar, CFeBarData *data);   // +0x3C 0xB53F0

    // 0xB52A0: this=ESI, outer colour=EDI, the rest on the stack (ret 0x14).
    void Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *centre,
               float fadeFrac, const CVec4 *outer);
};

void DrawFeBar(CFeBarSprite *bar, CFeBarData *data);   // 0xB53F0

#endif
