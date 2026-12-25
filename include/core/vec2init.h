// SVec2Init: a CVec2 with a value in the file (b5x), the twin of SVec4Init (core/vec4init.h).
//
// CVec2 has a constructor, so C++ gives it no constant initialiser, and the game holds many such vectors as plain .data bytes.
// Define those as an SVec2Init, and read them as CVec2 through a macro of the usual name:
//     extern SVec2Init g_feJoinAnchorData;                 // 0x004053C0
//     #define g_feJoinAnchor ((CVec2 &)g_feJoinAnchorData)
// A linker alias (/alternatename) between the two names is no substitute: LTCG takes the loads of a name that no object file
// defines out of the memory order (0x103150). tools/defdata.py writes these.
#ifndef CORE_VEC2INIT_H
#define CORE_VEC2INIT_H

#include "core/vec2.h"

struct __declspec(align(8)) SVec2Init
{
    float x, y;
};

#endif
