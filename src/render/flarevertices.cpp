// The vertices of the sun's lens flare (used by lensflare.cpp), and two inline functions of core/vec4.h that the game has as
// ordinary functions at this place.
#include "core/defs.h"
#include "core/vec4.h"

// FUNCTION: 0x000328b0 ??XCVec4@@QAE?AU0@ABU0@@Z
HEADER_INLINE(CVec4 CVec4::operator*=(const CVec4 &o))

// FUNCTION: 0x000328f0 ?Vec4Cross@@
HEADER_INLINE(CVec4 Vec4Cross(const CVec4 &a, const CVec4 &b))

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2.h"
#include "render/flare.h"
CFlareQuadVertex g_flareQuad[4];                         // 0x004D9198 the sun itself, for the cube map and the mirrored sky (DrawSunForReflections)
CVec2 g_flareScreen;                                     // 0x004D9200 the view's size in pixels (must stay a CVec2, like g_flareProj: that decides its place in memory)
CVec4 g_flareSunA;                                       // 0x004D9220 the sun's colour times 128, for the test how much of it is seen (TestSunSeen)
CFlareVertex g_flareVerts[4];                            // 0x004D9240 the rectangle of that test
CVec4 g_flareSunB;                                       // 0x004D9300 the same colour, for the flare (DrawSunFlare)
extern CFlareVertex g_flareSunVerts[4];
CFlareVertex g_flareSunVerts[4];                         // 0x004D9320 the flare, then each of its ghosts
CVec2 g_flareProj;                                       // 0x004D9408 the sun's place in the view, 0..1
// ==== end of data ====
