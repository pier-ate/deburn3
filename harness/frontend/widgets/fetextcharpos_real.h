// esc186: the real body of FeGridLinePos 0x1C3380 (MATCH in src/cg1/render2d/sprites.cpp; keep in step).
// The game's 0x1C3380 is a leaf: a stand-in calling out through a function pointer told its callers it may
// write every global (standinaudit --leaf LEAF-OPAQUE).
#pragma once
#include "frontend/fetextpos.h"
#include "frontend/fegrid.h"
#include "core/conv.h"

CVec2 * __stdcall FeGridLinePos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);                   // i8x: as proposed for sprites.cpp (0xED6C0 reloads after the call)
    CFeSpriteDef *text_0 = text;
    CFeGrid *lay = *(CFeGrid * *)& text_0->textScale;
    if (!lay) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    } else if (!lay || index < 0 || index > lay->rows) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CVec2 r = text_0->pos;
    float y = r.y;
    {
        int i = 0;
        while (i < index) {
            y = ((CFeGrid *)* (CFeGrid * *)& text_0->textScale)->rowMetrics[i].size + y + ((CFeGrid *)* (CFeGrid * *)& text_0->textScale)->rowMetrics[i].gap;
            i++;
        }
    }
    r.x = lay->colMetrics[0].gap + r.x;
    r.y = lay->rowMetrics[index].gap + y;
    *out = r;
    return out;
}
