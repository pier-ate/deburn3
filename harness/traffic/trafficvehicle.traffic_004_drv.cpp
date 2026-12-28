// Harness driver for src/traffic/traffic_004.cpp: call sites shaped like the originals.
#include "traffic/trafficcar.h"
#include "common/conv.h"

const CVec4    g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4    g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4    g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4          g_vecOrigin;             // 0x004A1F70
extern unsigned char g_trafficHornCycle;
extern void *volatile g_pins[];

static void (*volatile g_fp)();
extern volatile int g_sink, g_sink2;

// 0x1A0750 stand-in: this in EAX, five stack arguments, ret 0x14.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CONV_STACK(link); CONV_STACK(dist); CONV_STACK(pos); CONV_STACK(lane); CONV_STACK(keep);
    g_sink = m_carFollowing + m_lanesToExit;
    g_fp();
    *link = 0;
    *dist = *pos + lane;
    return keep;
}

// 0x1A03F0: this in ESI (arrives directly), mode in EAX, three stack arguments, ret 0xC.
bool CTrafficRoute::Place(CTrafficPath *path, float param, float offset, int mode)
{
    CONV_STACK(path); CONV_STACK(param); CONV_STACK(offset);
    g_sink = mode;
    g_fp();
    m_pathParam = param;
    m_lateral = offset;
    g_sink = (int)path;
    return true;
}

// 0x1A09F0: this in EBX (arrives directly), three stack arguments, ret 0xC.
void CTrafficRoute::Attach(CTrafficPath *path, bool scripted, bool flags)
{
    CONV_STACK(path); CONV_STACK(scripted); CONV_STACK(flags);
    int a = g_sink, b = g_sink2;        // two long-lived locals take ESI/EDI, leaving EBX for this
    g_fp();
    g_sink = a; g_sink2 = b; g_sink = a + b;
    m_carFollowing = (unsigned char)flags;
    m_lanesToExit = (unsigned char)scripted;
    g_sink = (int)path;
}

// 0x1a8fce: mov eax,esi; call (TryLink); 0x1a6ddd: mov eax,edi; call (UpdateLink);
// 0x1a1100: lea edx,[esi+0x127d0]; call (Reset)
extern "C" __declspec(dllexport) void HarnessEntry_traffic_004(CB3TrafficVehicle *d, int op)
{
    if (op == 1) {
        d->Reset();
        return;
    }
    d->m_speed = d->m_route->m_speed;
    d->UpdateLink();
    g_sink = d->m_placeFlags;
}
