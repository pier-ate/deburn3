// Harness driver for src/frontend/online/C_vt_003AC08C.cpp.
#include "frontend/online/screens_C_vt_003AC08C.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
// g_minusSign (0x3F7B0C) as raw storage so LTCG cannot see its size (the game reads it with a 16-bit load).
extern "C" unsigned short g_minusStorage[2];
unsigned short g_minusStorage[2] = { '-', 0 };
#pragma comment(linker, "/alternatename:?g_minusSign@@3GA=_g_minusStorage")
#define ONL_WIDGETMGR
#define ONL_INTTOWSTR
#define ONL_SETTEXT_CAD00
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3AC08C::Slot0() {}
void COnlineScreen3AC08C::Slot1() {}
COnlineScreen3AC08C g_screenAC08C;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screenAC08C.RefreshCounts();      // this in ESI: called from 0xA4CB0 and the callback
}
