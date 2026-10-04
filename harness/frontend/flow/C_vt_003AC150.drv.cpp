// Harness driver for src/frontend/flow/C_vt_003AC150.cpp.
#include "frontend/C_vt_003AC150.h"
#include "frontend/online/onlinefe.h"
#include "frontend/femode.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "common/conv.h"
#include "common/pin.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_LOBBY
#define ONL_ALIGNED_CALLEE
#include "../online/online_standins.h"
#include "w4a_align.h"
#include "frontend/screens_026.h"

CTextBank *g_textBank;
float g_audio4AE1FC;
bool  g_4D538C;
bool  g_fe_5A3759;
bool  g_fe_5A375A;
// The fields of g_race and the screen manager are reached through pointers in the game.
void *volatile g_flowEscape[] = { &g_race, &g_4D538C, &g_fe_5A3759, &g_fe_5A375A, &g_audio4AE1FC };

// The shared leaf: every game function that reaches an aligned frame keeps the stack aligned.
// 0x877D0: screen=EAX, mask on the stack, ret 8.
void __stdcall ScreenSetMask(C_vt_003ABE3C *screen, unsigned __int64 mask)
{
    CONV_STACK(mask);
    g_onlSink[0] = (int)screen;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[1] = (int)mask + (int)(mask >> 32);
}
// 0x89DC0: flag=AL, screen on the stack, ret 4.
bool C_vt_003ABE0C::Func_89DC0(bool flag)
{
    C_vt_003ABE0C *screen = this;
    CONV_STACK_THIS();
    g_onlSink[2] = flag;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[3] = (int)screen;
    return true;
}
// 0x6A130: this, screen and value on the stack, ret 0xC.
void CFlowState3AC150::Func_6A130(C_vt_003ABE3C *screen, int value)
{
    CONV_STACK_THIS();
    CONV_STACK(screen);
    CONV_STACK(value);
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[4] = (int)screen + value + m_mode;
}
// 0x76010: this=ESI.
bool C_vt_003ABE6C::Activate()
{
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[9] = (int)this;
    g_onlClob();
    g_onlSink[10] += (int)this;
    return true;
}
// 0x87B40: this=EAX, list=ECX, a on the stack (ret 4).
bool CMaskScreenView::Func_87B40(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[1] = 1;
    int n4 = g_onlSink[11];
    g_onlSink[12] = n4 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[13] = a;
    return g_onlSink[14] != 0;
}
// 0x6AC10: this=EDI (kept), calls out.
void CFlowState3AC150::Enter1()
{
    W4A_NEEDS_ALIGNED();
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) {
        g_onlClob();
        g_onlSink[7] += p[i + 0x24];
    }
    g_onlSink[8] = p[0x1d];
}
void CFlowState3AC150::OnMessage(int, int, int, int) {}

// 0xFEEE0 (src/net/net_017.cpp): a leaf loop over the session's players, clobbering only the
// scratch registers.
bool NetAllPlayersFinished()
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !p->m_dropped && !*(int *)((char *)p + 0x6F0))
            return false;
    }
    return true;
}

CFlowState3AC150 g_flowState178;

// Other callers in the TU (0x6A970, 0x6AE80, 0x6AF90, 0x6AB30, ...).
void OtherCaller1(CFlowState3AC150 *s, int n)
{
    W4A_NEEDS_ALIGNED();
    if (n)
        s->AdvanceMode();
    ScreenSetMask(&g_screenMgr.m_s0D28, FlowLobbyMask());
}
void OtherCaller2(CFlowState3AC150 *s, int n)
{
    W4A_NEEDS_ALIGNED();
    CFlowModeView *mode = (CFlowModeView *)g_race.current->mode;
    ScreenSetMask(&g_screenMgr.m_s0D28, s->StatusMaskA(mode));
    ScreenSetMask(&g_screenMgr.m_s0D28, s->StatusMaskB(mode));
    if (n)
        s->AdvanceMode();
    s->Func_6A130(&g_screenMgr.m_s0D28, n);
}

// 0x6A7C0: the state's OnMessage.
extern "C" __declspec(dllexport) void HarnessEntry(int msg, int n)
{
    W4A_NEEDS_ALIGNED();
    CFlowState3AC150 *s = &g_flowState178;
    switch (msg) {
    case 2:
        s->Tick();
        if (s->m_mode == 0)
            s->UpdateSessionScreen();
        break;
    case 3:
        FlowStartStep(n, s);
        break;
    }
    OtherCaller1(s, n);
    OtherCaller2(s, n);
}
