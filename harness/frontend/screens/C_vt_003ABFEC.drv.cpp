// Harness driver for src/frontend/screens/C_vt_003ABFEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#include "screen_standins.h"

void C_vt_003ABFEC::Func_78160() { g_ssSink[0] = (int)this; g_ssClob(); }   // 0x78160 (this=EAX)
void C_vt_003ABFEC::Slot1() {}
C_vt_003ABFEC g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
