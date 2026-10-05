// Stand-ins for the CTrafficRoute callees of src/world/trafficmodels.cpp (0x19F3B0 SettleOnLane).
#include "world/trafficnode.h"
#include "core/conv.h"

static void (*volatile g_fpRoute)();
static volatile int g_routeSink;

// 0x1A03F0: this in ESI (arrives directly), mode in EAX, three stack arguments, ret 0xC.
void CTrafficRoute::Place(int mode, CTrafficPath *path, float param, float offset)
{
    CONV_STACK(path); CONV_STACK(param); CONV_STACK(offset);
    g_routeSink = mode;
    g_fpRoute();
    m_30 = param;
    m_lateral = offset;
    g_routeSink = (int)path;
}
