// Harness driver for src/frontend/screens/C_vt_003ABEC4.cpp.
#include "frontend/fescreen.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

// 0xCBDC0 CFeListPos::Next (this in EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

void CB3MyBurnoutExtrasPage::Release() { g_feClob1(); }
CB3MyBurnoutExtrasPage g_screen;
extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003ABEC4()
{
    CScreen *s = &g_screen;
    s->Update();
}
