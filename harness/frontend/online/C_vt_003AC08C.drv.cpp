// Harness driver for src/frontend/online/C_vt_003AC08C.cpp.
#include "frontend/online/screens_C_vt_003AC08C.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
// g_minusSign (0x3F7B0C) as raw storage so LTCG cannot see its size (the game reads it with a 16-bit load).
extern "C" unsigned short g_minusStorage[2];
unsigned short g_minusStorage[2] = { '-', 0 };
#pragma comment(linker, "/alternatename:?g_minusSign@@3GA=_g_minusStorage")
#define ONL_ALIGNED_CALLEE
#define ONL_PROMPTTEXTS
#define ONL_WIDGETMGR
#define ONL_INTTOWSTR
#define ONL_SETTEXT_CAD00
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3AC08C::Slot0() {}
void COnlineScreen3AC08C::Slot1() {}
COnlineScreen3AC08C g_screenAC08C;

COnlineScreen3AC08C *volatile g_scrPtr = &g_screenAC08C;
int g_a8Arg;
PIN_FUNC(OnlineListEntryCb);            // 0xA4BC0: registered by address (cdecl)
__declspec(noinline) void ActivateCaller()
{
    g_scrPtr->Activate(g_a8Arg, true);  // 0x6CB27 and four more flow sites
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    ActivateCaller();
    g_screenAC08C.RefreshCounts();      // this in ESI: called from 0xA4CB0 and the callback
}
