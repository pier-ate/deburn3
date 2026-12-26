// 0xFEFD0: acos in degrees. Not online code: a lone maths helper (declared in include/core/maths.h)
// placed at the start of the module whose own code follows (0xFF090), like AtanDeg at 0xBFAE0;
// see docs/research/wave1-net.md. Defined here so that tools/ltcgfull.py emits it.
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
#include "core/consts/oldnames.h"
#include "core/maths.h"

// FUNCTION: 0x000FEFD0
// esc519: `extern inline` (esc514/esc516): 0x118410 and 0x12A210 spill XMM values across it (a COMDAT).
extern inline __declspec(noinline) float ACosDeg(float c)
{
    return (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
}
