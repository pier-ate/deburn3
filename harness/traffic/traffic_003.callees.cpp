// Stand-ins and data for CB3TrafficVehicle::Update (0x1A6B40, p495_mix): its callees outside the real source.
#include "core/inobject.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "core/conv.h"

static void (*volatile g_ceFp)();
static volatile int g_ceSink;

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C
extern const float g_trafficHornTimes[];
const float g_trafficHornTimes[5 * 5] = { 0.5f, 1.0f, 1.5f };   // 0x0041A440
void *volatile harness_escape_callees[] = { &g_frameTime, g_trafficPaths };

// 0x1A8EE0: this in EAX.
void CB3TrafficVehicle::UpdateLink() { g_ceSink = m_index; g_ceFp(); }
// 0x1A9170: this in EAX, racers and count on the stack, ret 8.
void CB3TrafficVehicle::DoTrafficBehaviour(CTrafficRacer *racers, int count)
{
    CONV_STACK(racers);
    CONV_STACK(count);
    g_ceSink = m_index;
    g_ceFp();
    g_ceSink = (int)racers + count;
}
