// Constants only, with the start-up functions of those from the headers (0x261AC0 on). In the game this is probably one file
// with the functions 0x36250-0x389E0, which stand in lensflare.cpp to trailend.cpp.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"

// The file's own constants, in the game's order (0x386EF0). The game reads 2/3 from here, in this file's
// functions and in others, and 1/96 (BeginTrailParticles 0x38200); for the rest no reader is known and the names only number them.
const float krTrailFileValue1        = 1.0f;
const float krTwoThirds              = 2.0f / 3.0f;      // 0x00386EF4 (the code reads kTwoThirds of core/pooldata.cpp instead: the compiler must not see its value)
extern const float g_k386EF8         = 1.0f / 96.0f;     // 0x00386EF8 the least time between two entries of the camera history (render/trailcamhist.h)
extern const float k386EFC           = 0.5f;             // 0x00386EFC nothing reads it
const float krTrailFileValue5        = -3.0f;
const float krTrailFileValue6        = 3.0f;
const float krTrailFileValue7        = 64.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants71(float r)
{
    return r * krTrailFileValue1 + r * krTwoThirds + r * krTrailFileValue5 + r * krTrailFileValue6 + r * krTrailFileValue7;
}

#include "core/random.h"
CRandom g_trailRng;                                      // 0x0045D1A0 (the PS2 version's B3TrailSystem.cpp has it as gRandom)
