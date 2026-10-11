// Stand-ins and data for CTrafficDriver::Update (0x1A6B40, p495_mix): its callees outside the real source.
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "core/conv.h"

static void (*volatile g_ceFp)();
static volatile int g_ceSink;

float g_frameTime;                                      // 0x0060EA1C
extern const float g_trafficHornTimes[];
const float g_trafficHornTimes[5 * 5] = { 0.5f, 1.0f, 1.5f };   // 0x0041A440
CTrafficPath g_trafficPaths[4];                         // 0x0060EC2C
void *volatile harness_escape_callees[] = { &g_frameTime, g_trafficPaths };

// 0x1A8EE0: this in EAX.
void CTrafficDriver::UpdateLink() { g_ceSink = m_index; g_ceFp(); }
// 0x1A9170: this in EAX, racers and count on the stack, ret 8.
void CTrafficDriver::ReactToRacers(CTrafficRacer *racers, int count)
{
    CONV_STACK(racers);
    CONV_STACK(count);
    g_ceSink = m_index;
    g_ceFp();
    g_ceSink = (int)racers + count;
}
// 0x1A7910: this in EDI.
void CTrafficDriver::Drive()
{
    g_ceFp();
    g_ceSink = m_index;
    g_ceSink = m_type;
}
