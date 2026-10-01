// Out-of-line copy of the header inline CVec2::operator- (include/core/vec2.h).
// config/tu_split.csv lists it as its own TU (004), but it is a COMDAT copy: LTCG places it in the
// first module (in link order) that calls it out of line, at the header's position, before that
// module's own functions. 0x2DD80 (operator-) and 0x2DDC0 (operator*) follow vec2.h's definition
// order, so tu 54-56 (0x2DD80-0x2DE40) are most likely one module that starts with these copies.
#include "core/defs.h"
#include "core/vec2.h"

// FUNCTION: 0x0002dd80 ??GCVec2@@
HEADER_INLINE(CVec2 CVec2::operator-(const CVec2 &o) const)
