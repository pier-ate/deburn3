// render_005 (config/tu_split.csv tu 63, 0x328B0-0x32930, .CRT$XCU segment 57).
// Two out-of-line copies of CVec4 header inlines (include/core/vec4.h); their callers are all in
// other TUs.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/defs.h"
#include "core/vec4.h"

// FUNCTION: 0x000328b0 ??XCVec4@@QAE?AU0@ABU0@@Z
HEADER_INLINE(CVec4 CVec4::operator*=(const CVec4 &o))

// FUNCTION: 0x000328f0 ?Vec4Cross@@
HEADER_INLINE(CVec4 Vec4Cross(const CVec4 &a, const CVec4 &b))
