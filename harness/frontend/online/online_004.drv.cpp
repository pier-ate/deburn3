// Harness driver for src/frontend/online/online_004.cpp.
#include "frontend/online/screens_online_004.h"
#include "cg1/unicode.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
bool g_fe_57BD1C;
#define ONL_ALIGNED_CALLEE
#define ONL_LIST_NEXT
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_REL_AB558
#define ONL_REL_AB5D0
#define ONL_REL_AB4A8
#define ONL_REL_AB5D8
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_FEFREE
#define ONL_LOBBY
#define ONL_BUDDY
#define ONL_LEAVEGAME
#define ONL_MOVETOLOBBY
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABDF4::Slot1() {}    // 0x20CD0, the shared empty function
COnlineScreen3ABDF4 g_screenBDF4;
void *g_fe_554954;
void *volatile g_onlEscape4[] = { &g_fe_554954 };

// Callees in this TU that are not decompiled yet.
// 0xA80F0: this=EAX, calls out.
void COnlineScreen3ABDF4::Func_A80F0() { ONL_ALIGNED_FRAME(); m_45c = m_state; m_state = 1; g_onlClob(); }
// 0xA8330, 0xA84A0: this=EDI (kept), calls out.
void COnlineScreen3ABDF4::Func_A8330()
{
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) { g_onlClob(); g_onlSink[0] += p[i]; }
    g_onlSink[1] = p[5];
}
void COnlineScreen3ABDF4::Func_A84A0()
{
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) { g_onlClob(); g_onlSink[2] += p[i]; }
    g_onlSink[3] = p[6];
}
// 0xA71E0, 0xA7A00, 0xA8F80: this=EAX, calls out.
void COnlineScreen3ABDF4::Func_A7A00() { ONL_ALIGNED_FRAME(); g_onlSink[5] = m_state; g_onlClob(); }
void COnlineScreen3ABDF4::Func_A8F80() { ONL_ALIGNED_FRAME(); g_onlSink[6] = m_state; g_onlClob(); }
// 0xA7410, 0xA9120: this on the stack (ret 4).
void COnlineScreen3ABDF4::Func_A7410() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[7] = m_state; g_onlClob(); }
void COnlineScreen3ABDF4::Func_A9120() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[8] = m_state; g_onlClob(); }
// 0xA76D0: this=EBX (kept), calls out.
void COnlineScreen3ABDF4::Func_A76D0()
{
    ONL_ALIGNED_FRAME();
    char *p = (char *)this;
    int a = g_onlSink[9], b = g_onlSink[10];
    g_onlClob();
    g_onlSink[11] = p[1] + a + b;
    g_onlClob();
    g_onlSink[12] = p[2] + a + b;
}
// 0x1BD5F0 CLobbyClient::MoveToLobby: this=ESI (kept), calls out.
int CLobbyClient::MoveToLobby() { g_onlClob(); g_onlSink[13] = m_error; return m_busy; }
// 0x141440 CSfxPlayer::Func_141440 (this=EAX): the real body.
void CSfxPlayer::Func_141440()
{
    if (!m_started) {
        m_started = true;
        if (m_enabled)
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}
// 0xA8BA0: no arguments.
void Func_A8BA0() { g_onlClob(); }

// Callbacks are passed to the lobby API by address.
typedef bool (*PFN_NameCb)(const char *, int, int, int, int, int, int, int, COnlineScreen3ABDF4 *);
typedef bool (*PFN_RowCb)(const char *, int, bool, int, int, int, int, int, COnlineScreen3ABDF4 *);
PFN_NameCb volatile g_pinNameCb = &OnlineMenuNameCallback;
PFN_RowCb volatile g_pinRowCb = &OnlineMenuRowCallback;
void (*volatile g_pinPromptA)(char) = &OnlinePromptCallbackA;
void (*volatile g_pinPromptB)(char) = &OnlinePromptCallbackB;
void (*volatile g_pinCloseMenuWidget)() = &CloseMenuWidget;
void (*volatile g_pinCloseEntry)() = &CloseEntryWidgets;

// Callers with aligned frames (the real callees hold aligned locals: SetPromptTexts, D4700; the
// recipe is wave3-frontend-2 rule 4).
void AlignedCaller(int n)
{
    ONL_ALIGNED_FRAME();
    COnlineScreen3ABDF4 *menu = &g_screenBDF4;
    menu->PollLeavePrompt();
    menu->PollPrompt6();
    OnlinePromptCallbackA((char)n);
    OnlinePromptCallbackB((char)n);
    menu->LeaveState();
    menu->PollLobbyRequest();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    COnlineScreen3ABDF4 *menu = &g_screenBDF4;
    g_widgetMgr.m_w0D80.Func_D4700(n, 0, 3);
    FeSetPrompt(2, g_textBank->strings[n], 0, false);       // another of SetPromptTexts's callers
    menu->PollLeavePrompt();
    menu->PollPrompt6();
    OnlinePromptCallbackA((char)n);
    OnlinePromptCallbackB((char)n);
    menu->LeaveState();
    menu->PollLobbyRequest();
}

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ONL_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
    COnlineScreen3ABDF4 *menu = &g_screenBDF4;
    CScreen *s = menu;
    s->Slot0();
    menu->ResetMenu();
    menu->RestoreState();
    menu->UpdateMenu();
}
