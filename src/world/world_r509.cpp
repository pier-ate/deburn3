// world_r509. Part of world_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "world/roadnet.h"
#include "world/trafficlight.h"

// The file's own constants, in the game's order (row 509 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krScriptTimeout = 10.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants509(float r) { return r * krScriptTimeout; }

// FUNCTION: 0x0019e2a0
// The car at (or just past) path parameter `param`, preferring the one ahead when it is closer.
// Caller 0x1A0E02.
CTrafficCar *CTrafficPath::CarNear(float param)
{
    unsigned char index = g_laneCars[laneBase + (unsigned short)param];
    if (index == TRAFFICCAR_NONE)
        return GetTrafficCar(firstCar);
    CTrafficCar *car = &g_trafficCars[index];
    if (car->ahead != TRAFFICCAR_NONE) {
        CTrafficCar *next = &g_trafficCars[car->ahead];
        float toCar = curve.DistanceAt(car->pathParam) - curve.DistanceAt(param);
        float toNext = curve.DistanceAt(param) - curve.DistanceAt(next->pathParam);
        if (toNext > toCar)
            return car;
        return next;
    }
    return car;
}
