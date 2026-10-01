// render_005 (config/tu_split.csv tu 63, 0x328B0-0x32930, .CRT$XCU segment 57).
// Two out-of-line copies of CVec4 header inlines; their callers are all in other TUs.
// TODO(merge): include the H1 H2 header-constant headers.
#include "render/vec4ext.h"

// FUNCTION: 0x000328b0 ?MulInPlace@@  (NONMATCHING: final `ret` vs `ret 4`; it is a __thiscall member)
// The original is a CVec4 member, `CVec4 CVec4::operator*=(const CVec4 &o)` (this in ECX, o pushed,
// callee-pop). The same body as a member matches byte for byte (scratch case, see
// docs/research/wave1-render.md); it needs adding to include/core/vec4.h at merge.
HEADER_INLINE(CVec4 MulInPlace(CVec4 &a, const CVec4 &b))

// FUNCTION: 0x000328f0 ?Cross@@
HEADER_INLINE(CVec4 Cross(const CVec4 &a, const CVec4 &b))
