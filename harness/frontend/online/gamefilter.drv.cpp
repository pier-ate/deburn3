// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/gamefilter.cpp.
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

#include "frontend/online/lobbypage.h"
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
void *volatile g_0B8Escape[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase, &g_frontEndShared.m_timer,
                                 &g_frontEndShared.m_loading, &g_textBank, (void *)krItemTextCentreX, g_pads };

void CB3OnlineOptimatchOptionsPage::Release() {}
CB3OnlineOptimatchOptionsPage g_screen0B8;               // keeps the vtable (and Update) alive

extern "C" __declspec(dllexport) void HarnessEntry(const SLobbyFilter *filter)
{
    ALIGN_PROVIDER();                           // the caller (0x6F0E0) has an `and esp,-8` frame
    g_screenMgr.m_onlineOptimatchOptions.Prepare(filter);     // 0x6F1D5 (push filter; push 0x564230)
    // UpdateScroll is reached only through Update (0xAB73A): a direct call from this aligned entry
    // made it aligned-mode and stopped the lazy EBP save (sv7_04).
    CScreen *s = &g_screen0B8;
    s->Update();                                 // virtual slot 0
}
