// Harness driver for src/frontend/screens/screens_014.cpp.
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_CDDD0
#define SS_F0CB0
#include "screen_standins.h"

const unsigned short *g_fe_553F44;
void C_vt_003ABFDC::Slot0() { g_ssClob(); }
void C_vt_003ABFDC::Slot1() { g_ssClob(); }
C_vt_003ABFDC g_screen;
volatile int g_drvSink;

void AlignedCaller(int n)
{
    SS_ALIGNED_FRAME();
    // 0x6C62D: this=ESI.  0x6C64B and 0x7A8B7: this=EAX.
    if (n == 0)
        g_screen.StoreName();
    else
        g_screen.HideKeyboard();
}
void AlignedCaller2(int n)
{
    SS_ALIGNED_FRAME();
    g_screen.HideKeyboard();
    g_screen.StoreName();
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    AlignedCaller(n);
    AlignedCaller2(n);
}
