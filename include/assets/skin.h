// CSkinData: the collision hull of a car's model (CHull, assets/hull.h; model+0x1060) as the function sees it that moves its
// vertices with the bones of the dented body, two bones to a vertex (0x12EB29, physics/partdamage.cpp).
#ifndef ASSETS_SKIN_H
#define ASSETS_SKIN_H

#include "core/vec4.h"
#include "core/matrix.h"

struct CSkinWeight                      // the two bones of a point and how much each moves it, 12 bytes
{
    float         weight[2];            // +0x0
    unsigned char bone[2];              // +0x8
    char          pad[2];
};

struct CSkinData
{
    char           pad00[8];
    CVec4         *points;              // +0x08 the vertices of the undamaged car
    char           pad0c[4];
    CSkinWeight   *weights;             // +0x10
    unsigned char  flags;               // +0x14 bit 1: it has weights
    char           pad15[3];
    unsigned char  numPoints;           // +0x18

    bool Skin(CVec4 *out, const CMatrix *bones);   // 0x00156AB0 (this=EBX, ret 8)
};

// g_vecX/Y/Z and g_vecOrigin are in core/vec4.h.

#endif
