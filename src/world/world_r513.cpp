// Which way a traffic car goes at a lane's end (0x1A1000).
// Part of trafficmodels.cpp until q22x (row 513 of config/xcu/row_functions.csv).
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
// f39c 28 -> MATCH, three parts: (1) one `p` reused for the three percentages (XMM0) and a running `sum` that
// starts at 0.0f and takes the first with `sum += p` (the game's `movaps xmm2,xmm0` before the branch; a plain
// copy `sum = p` gives 12: the copy gets XMM1 ahead of the 0.01 constant and the second sum destroys it);
// (2) the speed written through a pointer local declared AFTER the first percentage, as `*speed = *speed * p` in
// the first two arms (a register load of m_24 times p; `car->m_24 = car->m_24 * p` folds the load: 29, and the
// pointer declared before p: 28); (3) the last arm as `p * *speed` (the folded `mulss xmm0,[ecx+0x24]`).
// Older forms (28-33): three p0/p1/p2 variables, `*=`, a speed local, CSE'd expressions without variables (33),
// a `float pct` local, helpers, a loop over the columns (133).
// The caller 0x1A0B00 passes p4c = &car->m_4c and p48 = &car->m_48 (EBX/EDI, car in ECX).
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
