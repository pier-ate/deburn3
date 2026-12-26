// The front-end icon sheet: UV rectangles of the icons (0x5576B0, 16 bytes each; 15/16 = the scroll arrows).
// Defined in src/frontend/carslots.cpp (row 124 of config/xcu/header_profiles.csv).
#ifndef FRONTEND_FEICONUVS_H
#define FRONTEND_FEICONUVS_H
#include "core/vec2.h"

struct CFeUVRect
{
    CVec2 uv0, uv1;

    CFeUVRect() {}

    // (q18x) The start-up code of the sheet (0x269CC0) builds both corners on the stack, in the same two places for every
    // rectangle: a local array with initialisers (187 of 187 instructions). Two named corners change places after the first one.
    CFeUVRect(float u0, float v0, float u1, float v1)
    {
        CVec2 corner[2] = { CVec2(u0, v0), CVec2(u1, v1) };
        uv0 = corner[0];
        uv1 = corner[1];
    }
};
extern CFeUVRect       g_iconRects[];           // 0x005576B0

#endif
