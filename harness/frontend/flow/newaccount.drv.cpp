// Harness driver for src/frontend/flow/newaccount.cpp (OnMessage 0x6CC60).
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/createaccount.h"
#include "frontend/online/nameentry.h"
#include "audio/musicplayerdata.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

int g_language;                         // 0x45B9BC

void *volatile g_flowEscape[] = { &g_screenMgr, &g_menuFlow };

static void (*volatile g_clob)();
static volatile int g_sink[24];

// 0x8F080: screen on the stack (ret 4).
bool __stdcall EaDobShow(CB3CreateAccount2MenuPage *screen)
{
    CONV_STACK(screen);
    W4A_NEEDS_ALIGNED();
    g_sink[0] = (int)screen;
    g_clob();
    return true;
}
// 0x8DCA0: screen and flag on the stack (ret 8).
bool __stdcall EaFormShow(CB3CreateAccount1MenuPage *screen, bool flag)
{
    CONV_STACK(screen);
    CONV_STACK(flag);
    W4A_NEEDS_ALIGNED();
    g_sink[1] = (int)screen + flag;
    g_clob();
    return true;
}
// 0x90FC0: this=EBX, a and b on the stack (ret 8); reaches an 8-aligned frame.
bool CB3OnlineDupNameMenuPage::Activate(bool a, bool b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    int x = g_sink[17], y = g_sink[18];
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[3] = (int)this;
    g_sink[4] = (int)this;
    g_sink[19] = x;
    g_sink[20] = y;
    g_sink[22] = x + 2;
    g_sink[23] = y + 3;
    g_sink[13] = x + y;
    g_sink[14] = x - y;
    return true;
}
// 0x91F10: this=EBX (two other callee-saved locals take ESI/EDI).
void CB3OnlineDupNameMenuPage::ConfirmName()
{
    int x = g_sink[17], y = g_sink[18];
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[5] = (int)this;
    g_sink[6] = (int)this;
    g_sink[19] = x;
    g_sink[20] = y;
    g_sink[22] = x + 2;
    g_sink[23] = y + 3;
    g_sink[13] = x + y;
    g_sink[14] = x - y;
}
// 0x92140: this=EAX.
void CB3OnlineDupNameMenuPage::CloseKeyboard() { g_sink[7] = (int)this; W4A_NEEDS_ALIGNED(); g_clob(); }
// 0x90C50: this=EAX.
void CB3CreateAccount2MenuPage::OnKeyboardDone() { g_sink[8] = (int)this; W4A_NEEDS_ALIGNED(); g_clob(); }
// 0x90EB0: this=EAX.
void CB3CreateAccount2MenuPage::FinishEmail() { g_sink[9] = (int)this; W4A_NEEDS_ALIGNED(); g_clob(); }
// 0x8EEC0: this=EAX.
void CB3CreateAccount1MenuPage::OnKeyboardCancel() { g_sink[10] = (int)this; W4A_NEEDS_ALIGNED(); g_clob(); }
// 0x8E8D0: this=EAX.
void CB3CreateAccount1MenuPage::OnKeyboardDone() { g_sink[11] = (int)this; W4A_NEEDS_ALIGNED(); g_clob(); }

CB3OnlineCreateAccountState g_state830;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state830;
    s->OnMessage(msg, 0, b, c);
}
#include "training.state.cpp"
