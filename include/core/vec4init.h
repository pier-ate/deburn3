// CVec4F and SVec4Init: CVec4 values that are stored in the file.
//
// CVec4 has a constructor, so `CVec4 g_x(..)` becomes start-up code and a bare `CVec4 g_x;` is zero, while the game holds many
// such vectors as plain bytes in .data. New definitions: use CVec4F. SVec4Init is the older form, read through a macro:
//     extern SVec4Init g_unitXData;                 // 0x00408F10
//     #define g_unitX ((CVec4 &)g_unitXData)
#ifndef CORE_VEC4INIT_H
#define CORE_VEC4INIT_H

#include "core/vec4.h"

struct __declspec(align(16)) SVec4Init
{
    float x, y, z, w;
    // The constructor must stay: with it the bytes lie among the game's constant vectors.
    SVec4Init(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

// CVec4F, a CVec4 made from four numbers. The linker runs this constructor and leaves the bytes in .data, where the game keeps
// its constant vectors (0x3F7CA0-0x41A7AB):
//     extern CVec4F g_unitX;   CVec4F g_unitX(1.0f, 0.0f, 0.0f, 0.0f);
// The game's CVec4 probably has this constructor itself; it must stay apart, because another member in vec4.h changes the code
// of other files.
struct CVec4F : public CVec4
{
    CVec4F(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

#endif
