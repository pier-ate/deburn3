// Harness driver for src/frontend/screens/C_vt_003ABFD4.cpp.
#define SS_GLOBALS
#include "screen_standins.h"

void C_vt_003ABFD4::Slot0() { g_ssClob(); }
C_vt_003ABFD4 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
