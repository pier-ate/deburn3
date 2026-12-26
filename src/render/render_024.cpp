// render_024 (config/tu_split.csv tu 87, 0x48090-0x48430, .CRT$XCU segment 81).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include "core/consts/oldnames.h"
#include "render/matrix2d.h"

// The file's own constants, in the game's order (row 95 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMatrixQuarter = 0.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants95(float r) { return r * krMatrixQuarter; }

// FUNCTION: 0x00048090
// The compiler unrolls the loop by four. Each CVec2 product is a named local copied out through an
// integer register (core/vec2.h); the sum is accumulated into a copy of the translation by hand.
// Matching notes: the first add must read `r.x + a.x`, the second `b.x + r.x`; with m first in
// the parameter list the two reloads after the unrolled loop come out swapped.
// esc545: `extern inline` (a COMDAT, clobber-all for callers, esc514): the game's callers 0xC7CF0 and 0xF9410 keep
// their 0.0 constant in XMM0 and re-xor it after this call (0xC7ED7, 0xF9612), ours had kept it in XMM4 across the
// call: FeArrowDraw 0xC7CF0 151 -> 114, DrawFeIconSprite 0xF9410 161 -> 119, this function still MATCHes.
extern inline __declspec(noinline) void TransformPoints(CVec2 *dst, const CVec2 *src, const CMatrix2D &m, int count)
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
