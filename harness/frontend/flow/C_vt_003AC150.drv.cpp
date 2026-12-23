// Harness driver for src/frontend/flow/C_vt_003AC150.cpp.
#include "frontend/C_vt_003AC150.h"
#include "core/rdataconst.h"
extern const float g_k3A1A00 = 120.0f;
#include "frontend/online/onlinefe.h"
#include "frontend/femode.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"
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
#include "frontend/menuflow.h"
#include "app/feloader.h"
#include "frontend/online/screens_C_vt_003ABF84.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
CB3FrontEnd g_frontEnd;
CTextBank *g_textBank;
float g_timeStep;
bool  g_4D538C;
bool  g_fe_5A3759;
bool  g_fe_5A375A;
// The fields of g_game and the screen manager are reached through pointers in the game.
// esc329: re-escaped g_4D538C (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_flowEscape[] = { &g_game, &g_fe_5A3759, &g_fe_5A375A, &g_timeStep, &g_menuFlow, &g_netSession, &g_4D538C };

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
// 0x6A130 is the real body in the src file (p454). Its callees (copied from screens_026.drv.cpp):
// 0xE9C50: this on the stack, ret 4.
void __stdcall Func_E9C50(CB3PostEventComponent *w)
{
    CONV_STACK(w);
    g_onlClob();
    g_onlSink[4] = (int)w;
}
// 0x61F20: table=EBX (read first; never written), saves ESI/EDI.
void Func_61F20(char *table)
{
    if (table[0xDF] != 13)
        return;
    // Stand-in recipe 5 (no asm: asm sends params to the stack): the loop's two locals take ESI/EDI.
    volatile int *p = &g_onlSink[24];
    for (int n = g_onlSink[23]; n; n--, p++) {
        g_onlClob();
        *p = n;
    }
    g_onlSink[10] = table[0xD8];
    g_onlSink[11] = table[0xD5];
}
// 0xC8A60: value=EBX, this=ESI.
void Func_C8A60(int value, CB3HeadingComponent *w)
{
    __asm xor edi, edi
    g_onlClob();
    g_onlSink[12] = (int)w;
    g_onlSink[13] = value;
    g_onlClob();
    g_onlSink[12] += (int)w;
    g_onlSink[13] += value;
}
// 0x87830: the real body (src/frontend/screens/screens_026.cpp).
void Func_87830()
{
    Func_E9C50(&g_widgetMgr.m_w6620);
    Func_61F20(g_463C78);
    Func_C8A60(g_fe_463D57, &g_widgetMgr.m_w0A98);
}
extern "C" char g_widgetMgrStorage[sizeof(CWidgetMgr)];
char g_widgetMgrStorage[sizeof(CWidgetMgr)];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
char g_463C78[0x100];
signed char g_fe_463D57;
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
// p49_hot stand-ins (callees of OnMessage / Enter1 / OnButton, not decompiled).
// 0x88890 / 0x8B210: mask=EAX, screen on the stack, ret 4.
bool __stdcall Func_88890(int mask, C_vt_003ABEA4 *screen)
{
    CONV_STACK(screen);
    g_onlSink[15] = mask;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[16] = (int)screen;
    return true;
}
bool __stdcall Func_8B210(int mask, C_vt_003ABF04 *screen)
{
    CONV_STACK(screen);
    g_onlSink[17] = mask;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[18] = (int)screen + 1;
    return true;
}
// 0x6A480 is the real body in the src file (p452). Its callee 0x102B80 PackPeer (msg=EAX, record=ECX):
// h15c: the real body (src/net/C_vt_003AC6E8.cpp, 0x102B80 still matches in this form). The message pointer is copied
// into a local on purpose: with stores through the parameter itself LTCG knows that the callee only fills the
// caller's dead msg and removes the calls and the msg stores from 0x6A130 (175); the game keeps them (8).
struct SPeerMsg
{
    unsigned char m_tag, m_a0, m_a1, m_a2;                      // +0x00
    int           m_04, m_08, m_0C, m_10, m_14, m_18, m_1c, m_20, m_24;
    unsigned char m_28, m_29, pad2a[2];                         // +0x28
    int           m_2c;                                         // +0x2C
};
struct SPeerRec
{
    int           m_00, m_04, m_08, m_0C;
    char          pad10[0x3c - 0x10];
    int           m_3c;                                         // +0x3C
    char          pad40[0x68 - 0x40];
    int           m_68;                                         // +0x68
    char          pad6c[0x84 - 0x6c];
    int           m_84, m_88, m_8c, m_90;                       // +0x84
    unsigned char m_94, m_95, pad96[2];                         // +0x94
    int           m_98;                                         // +0x98
    char          pad9c[4];
    unsigned char m_a0, m_a1, m_a2;                             // +0xA0
};
void PackPeer(SPeerMsg *m, const SPeerRec *r)
{
    SPeerMsg *d = m;
    d->m_tag = 1;
    d->m_a0 = r->m_a0;
    d->m_a1 = r->m_a1;
    d->m_a2 = r->m_a2;
    d->m_04 = r->m_08;
    d->m_08 = r->m_0C;
    d->m_0C = r->m_3c;
    d->m_10 = r->m_68;
    d->m_1c = r->m_88;
    d->m_18 = r->m_84;
    d->m_20 = r->m_8c;
    d->m_24 = r->m_90;
    d->m_28 = r->m_94;
    d->m_29 = r->m_95;
    d->m_2c = r->m_98;
}
extern const char g_cpuNames[][10];
const char g_cpuNames[][10] = { "CPU 1", "CPU 2" };     // 0x39213C
CSnapSession *g_session;
CPlayerKey g_localPlayerKey;
SBlock200 g_block73B8A0;
int g_73B8A8;
CRaceState g_raceState;
void *volatile g_drv6A480Esc[] = { &g_session, &g_localPlayerKey, &g_block73B8A0, &g_73B8A8, &g_raceState };
// 0x6B130 Func_6B130: defined in src (the target).
// 0x8A060: this=ESI (used twice after an opaque call), mask on the stack, ret 8.
void COnlineScreen3ABF84::SetMask(unsigned __int64 mask)
{
    CONV_STACK(mask);
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    ((int *)this)[14] = (int)mask;
    ((int *)this)[15] = (int)(mask >> 32);
}
// 0x172F0: this=EAX, one stack arg (ret 4).
void CB3Game::Set2f0(CB3FrontEnd *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}
// 0x87C30 / 0x87CB0: this=EAX, return al.
bool CMaskScreenView::PromptConfirm()
{
    g_onlSink[28] = (int)this;
    g_onlClob();
    return g_onlSink[29] != 0;
}
bool CMaskScreenView::PromptSelect()
{
    g_onlSink[30] = (int)this;
    g_onlClob();
    return g_onlSink[31] != 0;
}
// 0x87AD0: this=EAX, list=ECX, a on the stack (ret 4).
bool CMaskScreenView::Func_87AD0(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[0] = 1;
    int n1 = g_onlSink[11];
    g_onlSink[12] = n1 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    g_onlSink[13] = a;
    return g_onlSink[14] != 0;
}
// 0x87D30: this=EAX, changes EBP.
bool CMaskScreenView::Func_87D30()
{
    g_onlSink[26] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_onlClob();
    return g_onlSink[27] != 0;
}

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

C_vt_003AC150 g_flowState178;

// Other callers in the TU (0x6A970, 0x6AE80, 0x6AF90, 0x6AB30, ...).
void OtherCaller1(C_vt_003AC150 *s, int n)
{
    W4A_NEEDS_ALIGNED();
    if (n)
        s->AdvanceMode();
    ScreenSetMask(&g_screenMgr.m_s0D28, FlowLobbyMask());
}
void OtherCaller2(C_vt_003AC150 *s, int n)
{
    W4A_NEEDS_ALIGNED();
    CFlowModeView *mode = (CFlowModeView *)g_game.current->mode;
    ScreenSetMask(&g_screenMgr.m_s0D28, s->StatusMaskA(mode));
    ScreenSetMask(&g_screenMgr.m_s0D28, s->StatusMaskB(mode));
    if (n)
        s->AdvanceMode();
}
// 0x6A130 is called from a frame without an aligned object (its callees take EBX/ESI arguments directly).
static __declspec(noinline) void PlainCaller(C_vt_003AC150 *s, int n)
{
    s->Func_6A130(&g_screenMgr.m_s0D28, n);
}

// 0x6A7C0: the state's OnMessage (virtual; the callers are the state machine).
// The aligned frame lives in its own helper (esc29): an aligned HarnessEntry would make PlainCaller aligned too.
static __declspec(noinline) void AlignedCallers(C_vt_003AC150 *s, int msg, int n)
{
    W4A_NEEDS_ALIGNED();
    s->OnMessage(msg, 0, n, 0);
    OtherCaller1(s, n);
    OtherCaller2(s, n);
}
extern "C" __declspec(dllexport) void HarnessEntry(int msg, int n)
{
    C_vt_003AC150 *s = &g_flowState178;
    AlignedCallers(s, msg, n);
    PlainCaller(s, n);
}
