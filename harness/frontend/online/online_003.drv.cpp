// Harness driver for src/frontend/online/online_003.cpp.
#include "frontend/online/onlinescreens.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
bool g_fe_57BD1C;
unsigned char g_fe_57C390;
void *volatile g_escape57C390[] = { &g_fe_57C390 };    // esc286: the game reads it after item 4's stores
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_SHOW_C6690
#define ONL_SETUP_F0EA0
#define ONL_SETUP_F0EA0_NEED
#include "common/align.h"
#define ONL_LOBBY
#define ONL_BUDDY
#define ONL_LEAVEGAME
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABDFC::Slot0() { g_onlSink[24] = m_state; }
void COnlineScreen3ABDFC::Slot1() {}
COnlineScreen3ABDFC g_screen4BC0;

// esc160: the game activates this screen from flow states that are aligned and align for the call (0x6E730
// realigns, 0x6EA50 pads); a provider like them.
__declspec(noinline) void ActivateFromFlow()
{
    ALIGN_PROVIDER();
    if (g_screen4BC0.Activate())
        g_onlSink[25] = 1;
}

extern "C" __declspec(dllexport) bool HarnessEntry()
{
    ActivateFromFlow();
    return true;
}
