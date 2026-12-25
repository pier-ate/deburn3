// SVec4Init: a CVec4 with a value in the file (b4x).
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
};

#endif
