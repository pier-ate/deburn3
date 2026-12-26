// render_r069: the game's source file of row 69 of config/xcu/header_profiles.csv: its header constants, the two behind them and the table of the
// light trails, with their start-up functions (0x261100 on). Its functions 0x35230-0x36080 still stand in render_007.cpp, its own literal constants are
// not here yet (q25x; config/xcu/row_functions.csv).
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

const float krTrailRangeA = StartValue(511.984375f);        // 0x004D9428 512 less a 64th; nothing reads it (our name, like the next one's)
const float krTrailRangeB = StartValue(511.984375f);        // 0x00549248

// The styles of the light trails. The product with krUnitScale (which the compiler does not fold) makes everything behind the first record's ring
// lifetimes start-up code (0x261360), like g_streakDefs in render_006.cpp.
CTrailDef g_trailDefs[6] = {                                // 0x00418EA0
#include "traildefs.inc"
};
