// Which way a traffic car goes where its lane has a way off (0x1A1000): straight on, to the left or to the right.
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
#include "core/rdataconst.h"
#include "world/trafficsystem.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include "fx/effectsmanager.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"

// FUNCTION: 0x001a1000 ?CarCheckLane@@YG_NPAUCTrafficCar@@HPAE1PBUCLaneEntry@@@Z
// Draws one of the three ways out of a lane by the percentages in the entry's table and multiplies the car's flow by the share
// of that way. *exits = whether the car leaves the lane, *side = 1 to the left, 0 to the right (the caller UpdateLaneLink 0x1A0B00
// passes the car's m_lanesToExit and m_exitSide).
// Must stay: `p` and `sum` as they are, the `flow` pointer behind the first percentage, and `p * *flow` turned round at the end.
bool __stdcall CarCheckLane(CTrafficCar *car, int type, unsigned char *side, unsigned char *exits, const CLaneEntry *entry)
{
    float r = (float)g_trafficRandom.Int() * g_breakerRandScale;
    const int *percents = entry->percents;
    float sum = 0.0f;
    float p = (float)percents[type - 1] * 0.01f;
    sum += p;
    float *flow = &car->flow;
    if (r < sum) {
        *flow = *flow * p;
        *exits = 0;
        return false;
    }
    p = (float)percents[type + 5] * 0.01f;
    if (r < p + sum) {
        *flow = *flow * p;
        *exits = 1;
        *side = 1;
        return true;
    }
    p = (float)percents[type + 11] * 0.01f;
    *flow = p * *flow;
    *exits = 1;
    *side = 0;
    return true;
}
