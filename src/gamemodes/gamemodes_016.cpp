// Game-mode rules TU (config/tu_split.csv tu 48, 0x2C0D0-0x2C140, .CRT$XCU segment 42; header
// blocks H1 H2 H3 H5 H4 H6 H7).
//
// The only function is a vector helper with 54 callers across the game (game modes, vehicles,
// physics, world), declared as CVec4::NormaliseLength in include/core/vec4.h. Either it is the
// out-of-line copy of a header inline (this would be the first module in link order that failed
// to inline it; pilot-core.md, "Placement of out-of-line copies") or a plain member defined here
// and inlined across modules by LTCG; both give the same bytes. It is defined here so that the
// whole-program view (tools/ltcgfull.py) emits it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/vec4.h"

// FUNCTION: 0x0002c0d0
// Vector in EAX, length returned in XMM0. Same body as CVec4::Normalise (0x11640) plus the length
// stored through a float local; the 1.0f it splats is this module's own kVec4One copy (0x386194).
// A header inline (include/core/vec4.h), out of line in every caller: a COMDAT (esc175, esc229).
HEADER_INLINE(float CVec4::NormaliseLength())
