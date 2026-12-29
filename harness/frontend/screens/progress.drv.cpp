// Harness driver for src/frontend/screens/progress.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_D4700
#define SS_FADE
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_F0EA0
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/online/lobbypage.h"
#include "frontend/medalprogress.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_bf44Escape[] = { &g_pads, &g_padOfPlayer1, &g_singleHelp, &g_textBank, &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase };

// 0xB9620 CB3BackgroundComponent::Open: this and mode on the stack, ret 8; 8-aligned callee.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
void CB3PromptsComponent::UpdateFrame(int arg) {}
// 0xD5AD0 CB3PromptsComponent::Release (virtual slot 1, called directly: this=ECX).
void CB3PromptsComponent::Release() { ((CSsPinned *)this)->Touch(); g_ssSink[4] = 1; }
void CB3MyBurnoutProgressPage::Release() {}
CB3MyBurnoutProgressPage g_screenInst;

// 0xD3ad0 SetValue: this=EAX, v on the stack, ret 4 (pads for Layout: NEED).
void CB3ProgressComponent::SetValue(int v)
{
    CONV_STACK(v);
    ALIGN_NEED();
    g_ssSink[12] = (int)this;
    g_ssClob();
    g_ssSink[13] = v;
}
// 0xD3590 Open: v=EAX, this on the stack, ret 4.
bool CB3ProgressComponent::Open(int v)
{
    CONV_STACK_THIS();
    g_ssSink[14] = v;
    g_ssClob();
    return true;
}
// 0xD3860 FreeSprites: this=EBX.
void CB3ProgressComponent::FreeSprites()
{
    static int s_arr[4]; int *p = s_arr;
    for (int n = g_ssSink[15]; n; n--, p++) { g_ssClob(); *p = n; }
    g_ssSink[16] = (int)this;
    g_ssClob();
    g_ssSink[17] = (int)this + (int)p;
}
// 0xD3060 Layout: this on the stack, ret 4; 8-aligned frame.
void CB3ProgressComponent::Layout()
{
    CONV_STACK_THIS();
    ALIGN_NEED();
    g_ssSink[18] = m_current;
    g_ssClob();
}
void CB3ProgressComponent::UpdateFrame(int arg) {}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screenMgr.m_myBurnoutProgress.RefreshPrompts();       // 0x80431: push esi; call
}
extern "C" __declspec(dllexport) void HarnessEntry2()
{
    g_screenMgr.m_myBurnoutProgress.Show();             // 0x691BA: push 0x55A394
}
extern "C" __declspec(dllexport) void HarnessEntry3()
{
    g_screenInst.CB3MyBurnoutProgressPage::Update();    // virtual slot 0, this=ECX
}
