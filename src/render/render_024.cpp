// render_024 (config/tu_split.csv tu 87, 0x48090-0x48430, .CRT$XCU segment 81).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "render/matrix2d.h"

// FUNCTION: 0x00048090
// The compiler unrolls the loop by four. Each CVec2 product is a named local copied out through an
// integer register (core/vec2.h); the sum is accumulated into a copy of the translation by hand.
// Matching notes: the first add must read `r.x + a.x`, the second `b.x + r.x`; with m first in
// the parameter list the two reloads after the unrolled loop come out swapped.
void TransformPoints(CVec2 *dst, const CVec2 *src, int count, const CMatrix2D &m)
{
    for (int i = 0; i < count; i++) {
        const CVec2 &p = src[i];
        CVec2 r = m.t;
        CVec2 a = m.x * p.x;
        r.x = r.x + a.x;
        r.y = r.y + a.y;
        CVec2 b = m.y * p.y;
        r.x = b.x + r.x;
        r.y = b.y + r.y;
        dst[i] = r;
    }
}
