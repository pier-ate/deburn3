// Harness driver for src/frontend/screens/screens_019.cpp.
#define SS_GLOBALS
#include "screen_standins.h"

// 0x189C0 ResetSaveFlows: no arguments, calls out.
void ResetSaveFlows() { g_ssSink[0]++; g_ssClob(); }

void C_vt_003AC0E8::Slot0() { g_ssClob(); }
C_vt_003AC0E8 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
