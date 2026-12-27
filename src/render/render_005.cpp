// render_005 (config/tu_split.csv tu 63, 0x328B0-0x32930, .CRT$XCU segment 57).
// Two out-of-line copies of CVec4 header inlines (include/core/vec4.h); their callers are all in
// other TUs.
#include "core/defs.h"
#include "core/vec4.h"

// FUNCTION: 0x000328b0 ??XCVec4@@QAE?AU0@ABU0@@Z
HEADER_INLINE(CVec4 CVec4::operator*=(const CVec4 &o))

// FUNCTION: 0x000328f0 ?Vec4Cross@@
HEADER_INLINE(CVec4 Vec4Cross(const CVec4 &a, const CVec4 &b))

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2.h"
#include "render/flare.h"
CFlareQuadVertex g_flareQuad[4];                         // 0x004D9198 (dp1: this and the two arrays below from render_006.cpp: they stand between these)
CVec2 g_flareScreen;                                     // 0x004D9200 (q34x: two pairs, not four floats: their constructor puts them between the vectors)
CVec4 g_flareSunA;                                       // 0x004D9220
CFlareVertex g_flareVerts[4];                            // 0x004D9240
CVec4 g_flareSunB;                                       // 0x004D9300
extern CFlareVertex g_flareSunVerts[4];
CFlareVertex g_flareSunVerts[4];                         // 0x004D9320
CVec2 g_flareProj;                                       // 0x004D9408
// ==== end of data ====
