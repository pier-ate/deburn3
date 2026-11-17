// w4b: CarMgrCall (0x115130) names the manager object itself in its pool loops (absolute 0x64B310 + offset in the
// game, not the pointer parameter). g_entityTable in the driver is the same object under the table's type; this
// file holds the CCarMgr-typed definition the src extern names (racestate.h's full CCarMgr cannot share a TU with
// the driver's CPlayerCar).
#include "hud/racestate.h"

CCarMgr g_carMgr;                       // 0x0064B310
