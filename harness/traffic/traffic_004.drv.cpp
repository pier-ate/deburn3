// Harness driver for src/traffic/traffic_004.cpp: call sites shaped like the originals.
#include "traffic/trafficcar.h"
#include "common/conv.h"

const CVec4    g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4    g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4    g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4          g_vecOrigin;             // 0x004A1F70
CTrafficCar    g_trafficCars[254];      // 0x0063DCB0
unsigned char *g_laneCars;              // 0x00649B7C
CTrafficFrame  g_trafficFrames[254];    // 0x00642C10
unsigned char  g_trafficHornCycle;      // 0x00499D20
unsigned char  g_trafficFrozen;         // 0x00649B97
unsigned char  g_trafficNoBlink;        // 0x00649B98
CRandom        g_trafficRandom;         // 0x00649B28
// g_trafficHornCycle is not escaped: the game never takes its address (only direct loads/stores in
// 0x1A8C90 and traffic_005), and escaped it makes Reset's field stores alias it (esc303).
void *volatile g_pins[] = { &g_trafficRandom };

static void (*volatile g_fp)();
volatile int g_sink, g_sink2;

// 0x1A0750 stand-in: this in EAX, five stack arguments, ret 0x14.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CONV_STACK(link); CONV_STACK(dist); CONV_STACK(pos); CONV_STACK(lane); CONV_STACK(keep);
    g_sink = m_45 + m_48;
    g_fp();
    *link = 0;
    *dist = *pos + lane;
    return keep;
}

// 0x1A0600: this in EAX.
bool CTrafficRoute::Clear() { g_sink = m_49; g_fp(); return true; }

// 0x1A03F0: this in ESI (arrives directly), mode in EAX, three stack arguments, ret 0xC.
bool CTrafficRoute::Place(CTrafficPath *path, float param, float offset, int mode)
{
    CONV_STACK(path); CONV_STACK(param); CONV_STACK(offset);
    g_sink = mode;
    g_fp();
    m_30 = param;
    m_lateral = offset;
    g_sink = (int)path;
    return true;
}

// 0x19FFA0: this in ECX, t and out on the stack, ret 8.
void CTrafficCar::GetFrame(float t, CTrafficFrame *out)
{
    CONV_STACK(t); CONV_STACK(out);
    g_sink2 = 1 << (int)this;           // a shift count asks for ECX
    g_fp();
    out->m.row[0].x = t;
}

// 0x1A09F0: this in EBX (arrives directly), three stack arguments, ret 0xC.
void CTrafficRoute::Attach(CTrafficPath *path, bool scripted, bool flags)
{
    CONV_STACK(path); CONV_STACK(scripted); CONV_STACK(flags);
    int a = g_sink, b = g_sink2;        // two long-lived locals take ESI/EDI, leaving EBX for this
    g_fp();
    g_sink = a; g_sink2 = b; g_sink = a + b;
    m_45 = (unsigned char)flags;
    m_48 = (unsigned char)scripted;
    g_sink = (int)path;
}

// 0x1a8fce: mov eax,esi; call (TryLink); 0x1a6ddd: mov eax,edi; call (UpdateLink);
// 0x1a1100: lea edx,[esi+0x127d0]; call (Reset)
extern "C" __declspec(dllexport) void HarnessEntry(CB3TrafficVehicle *d, int op)
{
    if (op == 1) {
        d->Reset();
        return;
    }
    d->m_speed = d->m_route->m_speed;
    d->UpdateLink();
    g_sink = d->m_17a;
}
