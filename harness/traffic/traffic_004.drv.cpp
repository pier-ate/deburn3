// Harness driver for src/traffic/traffic_004.cpp: call sites shaped like the originals.
#include "traffic/trafficcar.h"
#include "common/conv.h"

static void (*volatile g_fp)();
volatile int g_sink;

// 0x1A0750 stand-in: this in EAX, five stack arguments, ret 0x14.
bool CTrafficRoute::FindLink(void **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CONV_STACK(link); CONV_STACK(dist); CONV_STACK(pos); CONV_STACK(lane); CONV_STACK(keep);
    g_sink = m_45 + m_48;
    g_fp();
    *link = 0;
    *dist = *pos + lane;
    return keep;
}

// 0x1a8fce: mov eax,esi; call
extern "C" __declspec(dllexport) void HarnessEntry(CTrafficDriver *d)
{
    if (d->m_route->m_48)
        d->TryLink();
}
