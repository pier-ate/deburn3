// Harness driver for src/frontend/screens/rewardsmenu.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#include "core/inobject.h"
#include "screen_standins.h"
#define P23_ICONSETUP
#include "p23_standins.h"
#include "frontend/carpictures.h"
#include "core/textbank.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_9CEscape[] = { &g_pads, &g_padOfPlayer1, &g_singleHelp, &g_textBank, &g_frontEndShared.m_screen,
                                &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase, &g_frontEndShared.m_timer, &g_frontEndShared.m_loading };

// 0xCB560 (virtual slot 1, called directly): this=ECX.
void CB3ImageRowComponent::Release() { ((CSsPinned *)this)->Touch(); }
void CB3ImageRowComponent::UpdateFrame(int arg) { g_ssSink[1] = arg; }

void CB3MyBurnoutRewardsPage::Release() {}
CB3MyBurnoutRewardsPage g_screen;

// 0xCA090 SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack.
static volatile int g_9CSink[8];
static volatile float g_9CF;
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    CONV_STACK(list);
    CONV_STACK(b);
    g_9CF = width;
    g_9CSink[0] = (int)this + m_layer;
    int x = g_9CSink[1] + 1;
    int y = g_9CSink[1] + 2;
    g_ssClob();
    g_9CSink[2] = x + (int)list + b;
    g_9CSink[3] = y + (int)help->text;
    g_ssClob();
    g_9CSink[4] = x + y + (int)help;
    return true;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    PrepareRewardsPage(&g_screenMgr.m_myBurnoutRewards);    // 0x6930D / 0x69403 (push 0x55A3C0)
    CScreen *s = &g_screen;
    s->Update();
}
