// Stand-ins for the lane callees of 0x1A0B70 (p246_world): CTraffic::NearestNeighbour 0x19E430, CTrafficPath::CarNear
// 0x19E2A0 and CDistancePath::DistanceBetween 0x19E210 (world_012/world/trafficcars; their real bodies live in those TUs).
#include "world/trafficlight.h"
#include "core/conv.h"
#include "common/xmmparam.h"

static void (*volatile g_fpLane)();
static volatile int g_laneSink;
static volatile float g_laneFSink;

// 0x19E210: this=EAX, a=XMM2, b on the stack (ret 4); result XMM0.
float CDistancePath::DistanceBetween(float a, float b) const
{
    CONV_STACK(b);
    return DistanceAt(a) - DistanceAt(b);
}
