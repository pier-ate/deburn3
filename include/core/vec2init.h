// SVec2Init: a CVec2 with a value in the file (b5x), the twin of SVec4Init (core/vec4init.h).
//
// Not needed for new definitions (p9x, docs/research/final-link.md): `CVec2 g_x(64.0f, 112.0f);` is enough. LTCG runs CVec2's
// constructor itself and leaves the bytes in .data, in the block where the game has them.
// The older form, still used by some files (b5x):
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
    // q31x: with a constructor LTCG leaves the bytes in the block of the constant vectors, where the game has them:
    // SVec2Init g_x(1.0f, 2.0f);  without it (g_x = { 1.0f, 2.0f }) they lay among the plain numbers.
    SVec2Init(float ax, float ay) : x(ax), y(ay) {}
};

#endif
