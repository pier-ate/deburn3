// Harness driver for src/frontend/online/C_vt_003ABE34.cpp.
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "../fe_standins.h"
#include "online_globals.h"
#include "cg1/netconn.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
CTextBank *g_textBank;
#define ONL_ALIGNED_CALLEE
#define ONL_WIDGETMGR
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_POLL
#include "online_standins.h"

#include <xtl.h>
int g_language;
void *volatile g_b34Esc[] = { &g_netSession, &g_feFade };
// 0xB3340: this on the stack, ret 4; calls out (aligned frame).
void COnlineScreen3ABE34::Func_B3340() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[1] = m_390; g_onlClob(); }
// 0x1B9480 CLobbyClient::Func_1B9480: this=ECX, six stack arguments, ret 0x18; calls out.
void CLobbyClient::Func_1B9480(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *),
                               void *userB, int language)
{
    CONV_STACK(port); CONV_STACK(cbA); CONV_STACK(userA); CONV_STACK(cbB); CONV_STACK(userB); CONV_STACK(language);
    ((COnlPinned *)this)->Touch();
    g_onlSink[1] = port + language;
    g_onlEsc3[0] = (void *)cbA; g_onlEsc3[1] = userA; g_onlEsc3[2] = (void *)cbB; g_onlEsc3[3] = userB;
    g_onlClob();
}
// 0xFC5D0 CNetSession::Func_FC5D0: this=EAX, a on the stack, ret 4; returns AL.
bool CNetSession::Func_FC5D0(int a)
{
    CONV_STACK(a);
    int n = m_numPlayers;
    bool act = m_active;
    g_onlClob();
    return act && a == n;
}
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
// Non-LTCG library stand-ins: pointers escape, scratch registers clobbered.
static void *volatile g_b34Ptr[4];
// 0x1CFF88 XLaunchNewImageA: __stdcall, ret 8.
DWORD WINAPI XLaunchNewImageA(LPCSTR path, PLAUNCH_DATA data)
{
    g_b34Ptr[0] = (void *)path; g_b34Ptr[1] = data; ((char *)data)[0] = ((char *)data)[1];
    g_onlClob();
    return 0;
}
PIN_FUNC(XLaunchNewImageA);
// 0x31AAD1 (XONLINE): __stdcall, ret 4.
extern "C" int __stdcall XOnlineFn_31AAD1(int arg) { g_onlSink[2] = arg; g_onlClob(); return 0; }
PIN_FUNC(XOnlineFn_31AAD1);
// 0x210CC0: cdecl, two arguments.
void SessionHelper_210CC0(int seq, int arg) { g_onlSink[3] = seq + arg; g_onlClob(); }
PIN_FUNC(SessionHelper_210CC0);
// 0x63B00: fade=EAX, result=ECX, flag=DL.
void FeStartScreenBack(CFeFade *fade, int result, bool flag)
{
    g_b34Ptr[2] = fade; int f = flag; g_onlSink[4] = result; OnlFast(result, f); g_onlClob();
}
// 0xB3E70: this on the stack, ret 4; holds an aligned frame.
void COnlineScreen3ABE34::Func_B3E70() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[5] = m_390; g_onlClob(); }
// Non-LTCG Live user helpers (cdecl): pointers escape, scratch registers clobbered.
int XlUserGetState(XlUserRefT *r) { g_b34Ptr[3] = r; g_onlClob(); return g_onlSink[6]; }
int XlUserGetError(XlUserRefT *r, int s) { g_b34Ptr[3] = r; g_onlClob(); return s + g_onlSink[7]; }
int XlUserFn_210BB0(XlUserRefT *r, int s) { g_b34Ptr[3] = r; g_onlClob(); return s + g_onlSink[8]; }
int XlUserFn_210C40(XlUserRefT *r, int v) { g_b34Ptr[3] = r; g_onlClob(); return v + g_onlSink[9]; }
PIN_FUNC(XlUserGetState);
PIN_FUNC(XlUserGetError);
PIN_FUNC(XlUserFn_210BB0);
PIN_FUNC(XlUserFn_210C40);
// 0x3EB0D0: the message table (filled by a dynamic initialiser, or LTCG folds it).
struct SOnlineMessage { int textId; int prompt; };
SOnlineMessage g_onlineMessages[16];
COnlinePlayerInput g_onlinePlayers[8];
static int InitMessages() { for (int i = 0; i < 16; i++) { g_onlineMessages[i].textId = 3 + i; g_onlineMessages[i].prompt = (i * 5) & 9; } return 0; }
static int g_onlineMsgInit = InitMessages();
// 0xB34F0: this on the stack, ret 4. 0xB3C40: this=ESI. 0xB4350: this=EDI.
void COnlineScreen3ABE34::Func_B34F0() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[10] = m_390; g_onlClob(); }
void COnlineScreen3ABE34::Func_B3C40() { g_onlClob(); g_onlSink[11] = m_390; g_onlSink[12] = m_110; }
void COnlineScreen3ABE34::Func_B4350()
{
    volatile int *p = &g_onlSink[g_onlSink[13]];
    g_onlClob();
    p[0] = (int)this + m_110;
    p[1] = m_390;
}
void COnlineScreen3ABE34::Slot1() {}
COnlineScreen3ABE34 g_screen;

// The prompt callee holds an aligned local, so LTCG keeps the stack aligned in its callers; it needs
// two or more aligned callers (wave3-frontend-2 rule 4).
int AlignedCaller(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    OnlineShowBackPrompt();
    return OnlineMessageGroup(kind);
}
int AlignedCaller2(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    FeSetPrompt(2, g_textBank->strings[kind], 0, false);     // another caller of SetPromptTexts
    OnlineShowBackPrompt();
    return kind + 1;
}
extern "C" __declspec(dllexport) int HarnessEntry(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    g_screen.Activate();           // 0x6E361 (FlowState170_Mode3), 0x6E62E
    g_screen.Func_B44D0();
    g_screen.PollUserState();      // 0xB32CC (ebx=this)
    g_screen.PollExitPrompt();
    CScreen *vs = &g_screen;
    vs->Slot0();
    return AlignedCaller(kind) + AlignedCaller2(kind);
}
