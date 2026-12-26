// SVec4Init: a CVec4 with a value in the file (b4x).
//
// New definitions: use CVec4F below, which lands where the game has these vectors (p9x). SVec4Init is the older form.
//
// CVec4 has a constructor, so C++ gives it no constant initialiser: `CVec4 g_x(..)` becomes start-up code, and a bare
// `CVec4 g_x;` is zero. The game holds many such vectors as plain .data bytes. Define those as an SVec4Init, and read them as
// CVec4 through a macro of the usual name:
//     extern SVec4Init g_unitXData;                 // 0x00408F10
//     #define g_unitX ((CVec4 &)g_unitXData)
// tools/initcheck.py finds the objects that need it.
#ifndef CORE_VEC4INIT_H
#define CORE_VEC4INIT_H

#include "core/vec4.h"

struct __declspec(align(16)) SVec4Init
{
    float x, y, z, w;
    // q31x: SVec4Init g_x(..), so that the bytes lie in the block of the constant vectors (core/vec2init.h).
    SVec4Init(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

// p9x: CVec4F, a CVec4 made from four numbers. The better form for the same objects: LTCG runs this constructor itself and leaves
// the bytes in .data, in the block where the game keeps its constant vectors (0x3F7CA0-0x41A7AB; docs/research/final-link.md
// "p9x"). CVec4's own constructor takes an __m128, which
// LTCG leaves to start-up code. No macro is needed:   extern CVec4F g_unitX;   CVec4F g_unitX(1.0f, 0.0f, 0.0f, 0.0f);
// The game's CVec4 has this constructor itself; it is kept apart because one more member in vec4.h renumbers every file.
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
