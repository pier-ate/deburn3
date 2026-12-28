// Traffic: the car nearest to a place on a lane.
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
#include "world/roadnet.h"
#include "world/trafficlight.h"

// The file's own constant.
const float krScriptTimeout = 10.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants509(float r) { return r * krScriptTimeout; }

// FUNCTION: 0x0019e2a0
// The car next to the place `param` on the path: the nearer of the one at or ahead of it and the one that follows that. The
// path's first car if there is none ahead.
// Caller 0x1A0E02.
CTrafficCar *CTrafficPath::CarNear(float param)
{
    unsigned char index = g_laneCars[laneBase + (unsigned short)param];
    if (index == TRAFFICCAR_NONE)
        return GetTrafficCar(firstCar);
    CTrafficCar *car = &g_trafficCars[index];
    if (car->carFollowing != TRAFFICCAR_NONE) {
        CTrafficCar *follower = &g_trafficCars[car->carFollowing];
        float toCar = curve.DistanceAt(car->pathParam) - curve.DistanceAt(param);
        float toFollower = curve.DistanceAt(param) - curve.DistanceAt(follower->pathParam);
        if (toFollower > toCar)
            return car;
        return follower;
    }
    return car;
}
