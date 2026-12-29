// SVec2Init: a CVec2 with a value in the file, the twin of SVec4Init (core/vec4init.h).
//
// Not needed for new definitions: `CVec2 g_x(64.0f, 112.0f);` leaves the bytes in .data where the game has them. Some files still
// use this older form, read as a CVec2 through a macro of the usual name:
//     extern SVec2Init g_driverStatsSizeData;              // 0x00403698
//     #define g_driverStatsSize ((CVec2 &)g_driverStatsSizeData)
#ifndef CORE_VEC2INIT_H
#define CORE_VEC2INIT_H

#include "core/vec2.h"

struct __declspec(align(8)) SVec2Init
{
    float x, y;
    // The constructor must stay, used as SVec2Init g_x(1.0f, 2.0f): with it the bytes lie among the game's constant vectors.
    SVec2Init(float ax, float ay) : x(ax), y(ay) {}
};

#endif
