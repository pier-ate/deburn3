// Harness driver for src/frontend/online/C_vt_003ABFA4.cpp.
#include "frontend/online/screens_C_vt_003ABFA4.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_SETUP_F0EA0_NEED                // 0xF0EA0 is W for 0xA66A0 (Activate realigns as a provider)
#define ONL_OPEN_NEED                       // 0xB9620 is W too
#include "common/align.h"
#define ONL_LOBBY
#define ONL_LIST_NEXT
#define ONL_LIST_PREV
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void (*g_onlineFree)(void *mem);
void *volatile g_onlTosEscape[] = { &g_onlineFree };

COnlineScreen3ABFA4 g_screen9518;

extern "C" __declspec(dllexport) bool HarnessEntry()
{
    CScreen *vs = &g_screen9518;
    vs->Slot0();
    g_screen9518.Slot1();
    return g_screen9518.Activate();
}
