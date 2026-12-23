// esc186: the real body of FeTextCharPos 0x1C3380 (MATCH in src/cg1/render2d/render2d_005.cpp; keep in step).
// The game's 0x1C3380 is a leaf: a stand-in calling out through a function pointer told its callers it may
// write every global (standinaudit --leaf LEAF-OPAQUE).
#pragma once
#include "frontend/fetextpos.h"
#include "core/conv.h"

struct CFeTextMetric { float a, b, c; };
struct CFeTextLayout
{
    char           pad0[8];
    int            lines;               // +0x08
    int            cols;                // +0x0C
    CFeTextMetric *rows;                // +0x10
    CFeTextMetric *colv;                // +0x14
};

CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);                   // i8x: as proposed for render2d_005.cpp (0xED6C0 reloads after the call)
    CFeSpriteDef *text_0 = text;
    CFeTextLayout *lay = *(CFeTextLayout * *)& text_0->textScale;
    if (!lay) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    } else if (!lay || index < 0 || index > lay->lines) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CVec2 r = text_0->pos;
    float y = r.y;
    {
        int i = 0;
        while (i < index) {
            y = ((CFeTextLayout *)* (CFeTextLayout * *)& text_0->textScale)->rows[i].b + y + ((CFeTextLayout *)* (CFeTextLayout * *)& text_0->textScale)->rows[i].a;
            i++;
        }
    }
    r.x = lay->colv[0].a + r.x;
    r.y = lay->rows[index].a + y;
    *out = r;
    return out;
}
