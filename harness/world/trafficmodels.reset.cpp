// Stand-in for CTrafficDriver::Reset 0x1A8C90 (traffic_004, NONMATCHING there): this=EDX, caller-pop. Called by
// CTrafficWorld::ResetAll (0x1A10E0) in a 254-driver loop.
#include "traffic/trafficcar.h"

static void (*volatile g_fpReset)();
static volatile int g_resetSink;
static void __fastcall ResetSink(int a, int b) { g_resetSink = a + b; }
void (__fastcall *volatile g_resetPin)(int, int) = ResetSink;

void CTrafficDriver::Reset()
{
    ResetSink(0, (int)this);
    g_fpReset();
}
