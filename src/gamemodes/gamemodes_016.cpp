// Home of the called copy of CVec4::NormaliseLength (include/core/vec4.h), which 54 places in the game use.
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
// Like CVec4::Normalise (0x11640), but also returns the old length. Its 1.0f is this file's own kVec4One (0x386194).
HEADER_INLINE(float CVec4::NormaliseLength())
