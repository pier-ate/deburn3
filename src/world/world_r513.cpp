// Which way a traffic car goes at a lane's end (0x1A1000).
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
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include "physics/corona.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"

// FUNCTION: 0x001a1000 ?CarCheckLane@@YG_NPAUCTrafficCar@@HPAE1PBUCLaneEntry@@@Z
// Draws one of the three ways out of a lane by the percentages in the entry's table (columns v-1, v+5, v+11) and multiplies the
// car's m_24 by the share of that way. *p48 = whether the car leaves the lane, *p4c = to which of the two sides.
// The caller 0x1A0B00 passes p4c = &car->m_4c and p48 = &car->m_48.
// Must stay: `p` and `sum` as they are, the `speed` pointer behind the first percentage, and `p * *speed` turned round at the end.
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry)
{
    float r = (float)g_trafficRandom.Int() * g_breakerRandScale;
    const int *tbl = *(const int **)entry;
    float sum = 0.0f;
    float p = (float)tbl[v - 1] * 0.01f;
    sum += p;
    float *speed = &car->m_24;
    if (r < sum) {
        *speed = *speed * p;
        *p48 = 0;
        return false;
    }
    p = (float)tbl[v + 5] * 0.01f;
    if (r < p + sum) {
        *speed = *speed * p;
        *p48 = 1;
        *p4c = 1;
        return true;
    }
    p = (float)tbl[v + 11] * 0.01f;
    *speed = p * *speed;
    *p48 = 1;
    *p4c = 0;
    return true;
}
