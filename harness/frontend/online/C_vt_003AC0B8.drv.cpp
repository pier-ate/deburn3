// Harness driver for src/frontend/online/C_vt_003AC0B8.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "../screens/screen_standins.h"
#define P23_OPEN
#define P23_EF170
#define P23_F141400
#include "../screens/p23_standins.h"
#include "core/textbank.h"

float g_fe_572104[16];
void *volatile g_0B8Escape[] = { &g_feCurrentScreen, &g_feFlag_55927F, &g_feScreenPhase, &g_feScreenTimer,
                                 &g_feFlag_55927D, &g_textBank, g_fe_572104 };

void C_vt_003AC0B8::Slot0() {}
void C_vt_003AC0B8::Slot1() {}

extern "C" __declspec(dllexport) void HarnessEntry(const SLobbyFilter *filter)
{
    ALIGN_PROVIDER();                           // the caller (0x6F0E0) has an `and esp,-8` frame
    g_screenMgr.m_sAEA0.Func_AB320(filter);     // 0x6F1D5 (push filter; push 0x564230)
    g_screenMgr.m_sAEA0.Func_AB750();           // 0xAB73A: this=EBX
}
