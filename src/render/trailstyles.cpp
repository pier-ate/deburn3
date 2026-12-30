// The settings of the types of flying sparks (CTrailSparkDef, render/trails.h), and the constants of the headers below with their
// start-up functions (0x261100 on). In the game this is probably one file with BeginTrails 0x35F40 and EndTrails 0x36070, which
// stand in streaks.cpp.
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
#include "core/startvalue.h"
#include "render/trails.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants69(float r) { return r * krTwoPi + r * krHalfFrame; }

extern const float kTrailValues[5] = { 0.53125f, 16777215.0f, 0.9f, 0.87f, 1.25f }; // 0x00386D78 five single constants in the game; nothing reads them
const float krTrailRangeA =StartValue(511.984375f);        // 0x004D9428 512 less a 64th; nothing reads it (our name, like the next one's)
const float krTrailRangeB = StartValue(511.984375f);        // 0x00549248

// The six types of flying sparks. The product with krUnitScale must stay: the game too fills the table in a start-up function
// (0x261360).
CTrailSparkDef g_trailSparkDefs[6] = {                                // 0x00418EA0
#include "traildefs.inc"
};
