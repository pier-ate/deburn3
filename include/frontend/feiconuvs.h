// The front-end icon sheet: UV rectangles of the icons (0x5576B0, 16 bytes each; 15/16 = the scroll arrows).
// Defined in src/frontend/carslots.cpp.
#ifndef FRONTEND_FEICONUVS_H
#define FRONTEND_FEICONUVS_H
#include "core/vec2.h"

struct CFeUVRect
{
    CVec2 uv0, uv1;

    CFeUVRect() {}

    // Must keep the two corners in a local array (the sheet's start-up code, 0x269CC0).
    CFeUVRect(float u0, float v0, float u1, float v1)
    {
        CVec2 corner[2] = { CVec2(u0, v0), CVec2(u1, v1) };
        uv0 = corner[0];
        uv1 = corner[1];
    }
};
extern CFeUVRect       g_iconRects[];           // 0x005576B0

#endif
