// Harness driver for src/frontend/screens/C_vt_003ABE2C.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_F1160
#include "screen_standins.h"

// 0xCBDC0 CFeListPos::Next (this=EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

volatile float g_timeNow;
void C_vt_003ABE2C::Slot1() { g_ssClob(); }
C_vt_003ABE2C g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
}
