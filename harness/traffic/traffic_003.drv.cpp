// Harness driver for src/traffic/traffic_003.cpp: call sites shaped like the originals.
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "common/conv.h"

unsigned char g_trafficFrozen;          // 0x00649B97
CTrafficWorld g_trafficWorld;           // 0x006137E0
static void (*volatile g_fp)();
volatile int g_sink;

// 0x1A06F0: this on the stack, ret 4.
void CTrafficCar::Unlink() { CONV_STACK_THIS(); g_fp(); g_sink = ((CTrafficRoute *)this)->m_45; }
// 0x1A0600: this in EAX.
bool CTrafficRoute::Clear() { g_sink = m_49; g_fp(); return true; }
// 0x1A3970: this in ESI, car in EAX, flags on the stack, ret 4.
void CTrafficWorld::ReleaseCar(CTrafficDriver *car, bool flags)
{
    CONV_STACK(flags);
    g_sink = car->m_index;
    g_fp();
    g_sink = (int)this + flags;
    g_sink = (int)this;
}
// 0x1A3A80: this in ECX (a shift count asks for it), route in EAX.
void CTrafficWorld::FreeRoute(CTrafficCar *route) { g_sink = ((CTrafficRoute *)route)->m_49 << (int)this; g_fp(); }

// 0x1a6dc4: mov ecx,edi; call
extern "C" __declspec(dllexport) void HarnessEntry(CTrafficDriver *d)
{
    if (d->m_route->m_state)
        d->Remove();
}
