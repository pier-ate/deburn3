// Traffic: which of a car's two neighbours on its lane is nearer.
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
#include "world/roadnet.h"
#include "world/trafficlight.h"

// The same as CDistancePath::DistanceAt. The clamp must stay a ?: here, unlike in the header.
static __forceinline float ClampedDistanceAt(const CDistancePath &curve, float t)
{
    int count = curve.m_table->count;
    const CDistanceEntry *entries = curve.m_table->entries;
    int whole = (int)t;
    int i = (whole > count) ? count : whole;
    int prev = i - 1;
    float d = (prev >= 0) ? entries[prev].distance : 0.0f;
    if (i < count)
        d = (entries[i].distance - d) * (t - (float)i) + d;
    return d;
}

// FUNCTION: 0x0019e430
// The nearer of the two neighbours on the lane, or the only one, or 0. (`carInFront` is the car further along the path, `follower` the
// one that follows.) Caller 0x1A0BC3.
CTrafficCar *CTraffic::NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car)
{
    if (car->carInFront == TRAFFICCAR_NONE)
        return GetTrafficCar(car->carFollowing);
    CTrafficCar *nearest = &g_trafficCars[car->carInFront];
    if (car->carFollowing != TRAFFICCAR_NONE) {
        CTrafficCar *follower = &g_trafficCars[car->carFollowing];
        const CDistancePath &curve = path->curve;
        float toFront = ClampedDistanceAt(curve, nearest->pathParam) - ClampedDistanceAt(curve, car->pathParam);
        float toFollower = ClampedDistanceAt(curve, car->pathParam) - ClampedDistanceAt(curve, follower->pathParam);
        if (toFollower > toFront)
            return nearest;
        return follower;
    }
    return nearest;
}
