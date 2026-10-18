// Stand-in for CB3TrafficVehicle::Reset 0x1A8C90 (traffic_004, NONMATCHING there): this=EDX, caller-pop. Called by
// CB3TrafficSystem::ResetAll (0x1A10E0) in a 254-driver loop.
#include "traffic/trafficcar.h"

static void (*volatile g_fpReset)();
static volatile float g_rf0, g_rf1, g_rf2, g_rf3;
static volatile int g_resetSink;
static void __fastcall ResetSink(int a, int b) { g_resetSink = a + b; }
void (__fastcall *volatile g_resetPin)(int, int) = ResetSink;

void CB3TrafficVehicle::Reset()
{
    // The original is a leaf that clobbers only EAX/ECX/EDX and XMM0-2 (so the caller keeps XMM3+ across it).
    ResetSink(0, (int)this);
    float a = g_rf0, b = g_rf1, c = g_rf2, d = g_rf3;
    float *p = (float *)this;
    p[0x70 / 4] = a;
    p[0x74 / 4] = b;
    p[0x78 / 4] = c;
    p[0x7C / 4] = d;
}
