// Harness driver for src/frontend/online/xblserver.cpp.
#include "frontend/online/screens_xblserver.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETS
#define ONL_ALIGNED_CALLEE
#define ONL_LOBBY
#define ONL_WIDGETMGR
#define ONL_SETTEXT_CAD00
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABE44::Slot1() {}
// 0x96520 PollAuth stand-in: this=EBX (declared first plus two locals used 3+ times after calls).
static volatile int g_xblA, g_xblB;
void COnlineScreen3ABE44::PollAuth()
{
    int a = g_xblA, b = g_xblB;
    g_onlClob();
    g_onlSink[2] = ((int *)this)[0] + a + b;
    g_onlClob();
    g_onlSink[3] = ((int *)this)[1] + a + b;
    g_onlClob();
    g_onlSink[4] = ((int *)this)[2] + a + b;
}
// 0x962C0 StartConnect: this on the stack (ret 4); calls out.
bool COnlineScreen3ABE44::StartConnect()
{
    CONV_STACK_THIS();
    g_onlClob();
    g_onlSink[0] = m_phase;
    return true;
}
int g_fe_57BC38, g_fe_57BC3C;
bool g_fe_5A3749;
int g_netClock;
int g_language;
volatile float g_timeNow;
extern "C" char g_xnetLinkStorage[0x100];
char g_xnetLinkStorage[0x100];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
void *volatile g_xblEscape[] = { &g_fe_57BC38, &g_fe_57BC3C, &g_fe_5A3749, &g_netClock };
extern "C" void NetConnIdle() { g_onlClob(); }
PIN_FUNC(NetConnIdle);
// 0x1B9480 CLobbyClient::Func_1B9480: this=ECX, six stack arguments, ret 0x18; calls out.
bool CLobbyClient::Func_1B9480(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *),
                               void *userB, int language)
{
    g_onlSink[1] = port + language;
    g_onlEsc3[0] = (void *)cbA; g_onlEsc3[1] = userA; g_onlEsc3[2] = (void *)cbB; g_onlEsc3[3] = userB;
    g_onlClob();
    return g_onlSink[1] != 0;
}
// 0xFC5D0 CNetSession::Func_FC5D0: this=EAX, a on the stack, ret 4; returns AL.
bool CNetSession::Func_FC5D0(int a)
{
    CONV_STACK(a);
    g_onlClob();
    return m_active && a == m_numPlayers;
}
// 0x1B7A40 CNetSession::Func_1B7A40: this=EAX, a=ECX, link=EDI, b and time on the stack, ret 8.
bool CNetSession::Func_1B7A40(int a, int b, float time, CXNetLink *link)
{
    CONV_STACK(b);
    CONV_STACK(time);
    g_onlSink[2] = a;
    g_onlEsc3[4] = link;
    g_onlClob();
    return b + (int)time != m_numPlayers;
}
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
void *volatile g_xblPinCb[] = { (void *)NetSessionLobbyCallbackA, (void *)NetSessionLobbyCallbackB };
COnlineScreen3ABE44 g_screen6840;

#include "common/align.h"
static __declspec(noinline) void ActivateCaller()
{
    ALIGN_PROVIDER();
    g_screen6840.Activate2();
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen6840;
    s->Slot0();
    ActivateCaller();
}
