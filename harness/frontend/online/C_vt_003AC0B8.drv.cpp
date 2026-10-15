// Harness driver for src/frontend/online/C_vt_003AC0B8.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "../screens/screen_standins.h"
#include "core/rdataconst.h"
extern const float g_k398CC0 = 240.0f;
#define P23_OPEN
#define P23_EF170
#define P23_F141400
#include "../screens/p23_standins.h"
#include "core/textbank.h"

#include "frontend/online/screens_C_vt_003ABF34.h"
COnlinePlayerInput g_onlinePlayers[8];  // 0x004AE724
float g_fe_572104[16];
void *volatile g_0B8Escape[] = { &g_feCurrentScreen, &g_feFlag_55927F, &g_feScreenPhase, &g_feScreenTimer,
                                 &g_feFlag_55927D, &g_textBank, g_fe_572104, g_onlinePlayers };

void C_vt_003AC0B8::Slot1() {}
C_vt_003AC0B8 g_screen0B8;               // keeps the vtable (and Slot0) alive

extern "C" __declspec(dllexport) void HarnessEntry(const SLobbyFilter *filter)
{
    ALIGN_PROVIDER();                           // the caller (0x6F0E0) has an `and esp,-8` frame
    g_screenMgr.m_sAEA0.Func_AB320(filter);     // 0x6F1D5 (push filter; push 0x564230)
    // Func_AB750 is reached only through Slot0 (0xAB73A): a direct call from this aligned entry
    // made it aligned-mode and stopped the lazy EBP save (sv7_04).
    CScreen *s = &g_screen0B8;
    s->Slot0();                                 // virtual slot 0
}
