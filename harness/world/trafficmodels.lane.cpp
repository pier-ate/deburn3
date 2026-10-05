// Stand-ins for the lane callees of 0x1A0B70 (p246_world): CTraffic::NearestNeighbour 0x19E430, CTrafficPath::CarNear
// 0x19E2A0 and CDistancePath::DistanceBetween 0x19E210 (world_012/world_013; their real bodies live in those TUs).
#include "world/trafficlight.h"
#include "core/conv.h"
#include "common/xmmparam.h"

static void (*volatile g_fpLane)();
static volatile int g_laneSink;
static volatile float g_laneFSink;

// 0x19E430: both arguments on the stack, `this` dropped (ret 8).
CTrafficCar *CTraffic::NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car)
{
    CONV_STACK(path);
    CONV_STACK(car);
    g_laneSink = (int)path + (int)car;
    g_fpLane();
    return (CTrafficCar *)g_laneSink;
}

// 0x19E2A0: this=EAX, param on the stack (ret 4).
CTrafficCar *CTrafficPath::CarNear(float param)
{
    CONV_STACK(param);
    g_laneSink = (int)this;
    g_fpLane();
    g_laneFSink = param;
    return (CTrafficCar *)g_laneSink;
}

// 0x19E210: this=EAX, a=XMM2, b on the stack (ret 4); result XMM0.
float CDistancePath::DistanceBetween(float a, float b) const
{
    CONV_STACK(b);
    g_laneSink = (int)this;
    g_laneFSink = a;
    XmmBusy2();
    g_laneFSink = a + b;
    g_fpLane();
    return g_laneFSink;
}
