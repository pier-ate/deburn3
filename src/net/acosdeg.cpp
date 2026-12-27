// The arc cosine in degrees. Not network code: a maths helper declared in core/maths.h, which stands in memory in front of
// the code of the online player (0xFF090), as AtanDeg does at 0xBFAE0.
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
#include "core/maths.h"

// FUNCTION: 0x000FEFD0
// ONLY-MATCHING: `extern inline`, on which the code of the callers 0x118410 and 0x12A210 depends.
extern inline __declspec(noinline) float ACosDeg(float c)
{
    return (PI / 2 - ATan2(c, Sqrt(1.0f - c * c))) * RAD_TO_DEG;
}
