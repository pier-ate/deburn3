// Stand-ins for the lane callees of 0x1A0B70 (p246_world): CTraffic::NearestNeighbour 0x19E430, CTrafficPath::CarNear
// 0x19E2A0 and CDistancePath::DistanceBetween 0x19E210 (world_012/world/trafficcars; their real bodies live in those TUs).
#include "world/trafficlight.h"
#include "core/conv.h"
#include "common/xmmparam.h"

static void (*volatile g_fpLane)();
static volatile int g_laneSink;
static volatile float g_laneFSink;

// The real bodies (trafficcars.cpp / world_012.cpp), so LTCG sees which XMM registers each one leaves alone:
// CalcFormationSpeedChange (0x1A0B70) keeps 0.0f in XMM6 across NearestNeighbour and DistanceBetween, and
// re-zeroes it after CarNear.
// 0x19E430: both arguments on the stack, `this` dropped (ret 8).
CTrafficCar *CTraffic::NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car)
{
    CONV_STACK(path);
    CONV_STACK(car);
    if (car->carInFront == TRAFFICCAR_NONE)
        return GetTrafficCar(car->carFollowing);
    CTrafficCar *nearest = &g_trafficCars[car->carInFront];
    if (car->carFollowing != TRAFFICCAR_NONE) {
        CTrafficCar *follower = &g_trafficCars[car->carFollowing];
        const CDistancePath &curve = path->curve;
        float d0 = curve.DistanceAt(nearest->pathParam);
        float d1 = curve.DistanceAt(car->pathParam);
        float toFront = d0 - d1;
        float d2 = curve.DistanceAt(car->pathParam);
        float d3 = curve.DistanceAt(follower->pathParam);
        if (d2 - d3 > toFront)
            return nearest;
        return follower;
    }
    return nearest;
}

// 0x19E2A0: this=EAX, param on the stack (ret 4).
CTrafficCar *CTrafficPath::CarNear(float param)
{
    CONV_STACK(param);
    unsigned char index = g_laneCars[laneBase + (unsigned short)param];
    if (index == TRAFFICCAR_NONE)
        return GetTrafficCar(firstCar);
    CTrafficCar *car = &g_trafficCars[index];
    if (car->carFollowing != TRAFFICCAR_NONE) {
        CTrafficCar *next = &g_trafficCars[car->carFollowing];
        float toCar = curve.DistanceAt(car->pathParam) - curve.DistanceAt(param);
        float toNext = curve.DistanceAt(param) - curve.DistanceAt(next->pathParam);
        if (toNext > toCar)
            return car;
        return next;
    }
    return car;
}

// 0x19E210: this=EAX, a=XMM2, b on the stack (ret 4); result XMM0.
float CDistancePath::DistanceBetween(float a, float b) const
{
    CONV_STACK(b);
    return DistanceAt(a) - DistanceAt(b);
}
