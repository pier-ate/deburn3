// Harness driver for src/frontend/screens/C_vt_003ABEEC.cpp.
#define SS_GLOBALS
#include "screen_standins.h"

void C_vt_003ABEEC::Slot0() { g_ssClob(); }
C_vt_003ABEEC g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
