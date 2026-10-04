// render_011 (config/tu_split.csv tu 69, 0x3B060-0x3B0B0, .CRT$XCU segment 63).
// Not a translation unit of its own: the out-of-line copy of the CVec4 header inline IsNearZero
// (include/core/vec4.h; 19 callers across the game), placed at the head of the skids module
// (0x3B0B0), which inlines it (0x3B4C1). See docs/research/wave2-render.md.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/defs.h"
#include "core/vec4.h"

// FUNCTION: 0x0003b060 ?IsNearZero@@YA_NABUCVec4@@@Z
// v in EAX; callers test AL.
HEADER_INLINE(bool IsNearZero(const CVec4 &v))
