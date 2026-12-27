// Harness driver for src/frontend/flow/lobbyroom.cpp.
#include "frontend/flow.h"
#include "frontend/online/lobbyroom.h"
#include "track/series.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "frontend/screenmgr.h"
#include "frontend/online/reportplayer.h"
#include "frontend/onlineflowscreens.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0xA6EE0: this=EAX, calls out.
bool CB3OnlineOpenLobbyPage::Open()
{
    g_sink[3] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[0] = 1;
    return true;
}
void CB3OnlineOpenLobbyPage::Update() { g_clob(); }
void CB3OnlineOpenLobbyPage::Release() {}

// Callees of 0x6EF70 (the result handler, now in src).
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
void *volatile g_flowEscape130[] = { &g_screenMgr, &g_menuFlow };
// 0xA7D50: this=EAX. 0xA7F50: this=EAX. 0xA7FA0: this=ESI.
void CB3OnlineOpenLobbyPage::OnKeyboardDone() { g_sink[4] = m_scroll; g_clob(); }
void CB3OnlineOpenLobbyPage::RestoreState() { g_sink[5] = m_state; g_clob(); }
void CB3OnlineOpenLobbyPage::LeaveState() { g_sink[6] = (int)this; g_clob(); g_sink[7] = (int)this; }
// 0x977D0: persona=EAX, this and mode on the stack (ret 8); holds an 8-aligned frame.
bool CB3OnlineFeedbackPage::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_sink[8] = (int)persona;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xADFE0: both on the stack (ret 8).
bool __stdcall OnlineListOpenOn(void *list, const char *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[9] = (int)list + (int)settings;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

CB3OnlineOpenLobbyState g_state928;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state928;
    s->OnMessage(msg, 0, b, c);
}
// SetState/FindState stand-ins shared with flow/noticechoice.
#include "noticechoice.state.cpp"
