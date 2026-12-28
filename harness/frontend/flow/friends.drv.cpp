// Harness driver for src/frontend/flow/friends.cpp (OnMessage 0x6C920).
#include "frontend/flow.h"
#include "frontend/onlineflowscreens.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/friendslist.h"
#include "frontend/online/messagereply.h"
#include "frontend/online/reportplayer.h"
#include "frontend/online/joingame.h"
#include "frontend/online/lobbylist.h"
#include "cg1/buddyclient.h"
#include "common/conv.h"
#include "common/pin.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_widgetMgrStorage[0x8000];
char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
extern "C" int __cdecl _purecall() { return 0; }


void *volatile g_flowEscape[] = { &g_screenMgr, &g_menuFlow, g_widgetMgrStorage, g_buddyClientStorage };

static void (*volatile g_clob)();
static volatile int g_sink[24];

// 0x921A0: this=EAX.
bool CB3OnlineBuddiesMenuPage::Activate() { g_sink[0] = (int)this; g_clob(); return true; }
// 0xAF7B0: this on the stack (ret 4).
bool CB3OnlineReadMailMenuPage::Activate()
{
    CONV_STACK_THIS();
    g_sink[1] = (int)this;
    g_clob();
    return true;
}
// 0x92B30: this=EAX.
void CB3OnlineBuddiesMenuPage::OnKeyboardDone() { g_sink[2] = (int)this; g_clob(); }
// 0x92E70: this=ESI.
void CB3OnlineBuddiesMenuPage::OnKeyboardCancel()
{
    g_clob();
    g_sink[3] = (int)this;
    g_sink[4] = (int)this;
}
// 0xAF9E0: this=EBX (two other callee-saved locals take ESI/EDI).
void CB3OnlineReadMailMenuPage::SendEnteredText()
{
    int x = g_sink[17], y = g_sink[18];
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
// 0xAFBE0: this=ECX.
void CB3OnlineReadMailMenuPage::CloseKeyboard() { g_sink[7] <<= (int)this; g_clob(); }

// 0xBC490: this=ECX, out on the stack, ret 4.
bool CB3BuddyDisplayComponent::GetSelectedName(char *out)
{
    CONV_STACK(out);
    g_sink[8] <<= (int)this;
    out[0] = 0;
    g_clob();
    return true;
}
// 0x1BE240: this=ECX, name=EAX, index=EBX, text and date on the stack (ret 8).
int CBuddyClient::GetMessage(const char *name, int index, char *text, char *date)
{
    CONV_STACK(text);
    CONV_STACK(date);
    g_sink[10] = (int)name;
    g_sink[9] <<= (int)this;
    int x = g_sink[17], y = g_sink[18];
    g_clob();
    g_sink[11] = index;
    g_sink[12] = index;
    g_sink[19] = x;
    g_sink[20] = y;
    g_sink[22] = x + 2;
    g_sink[23] = y + 3;
    g_sink[13] = x + y;
    g_sink[14] = x - y;
    text[0] = 0;
    date[0] = 0;
    return 0;
}
// 0x9C360: this and four ints on the stack (ret 0x14); holds an 8-aligned object.
bool CB3OnlineJoinGamePage::Prepare(const char *a, int b, const char *c, int d)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    g_sink[13] = (int)this + (int)a + b + (int)c + d;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0x977D0: persona=EAX, this and mode on the stack (ret 8).
bool CB3OnlineFeedbackPage::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_sink[14] = (int)persona;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xADFE0: all on the stack (ret 8).
bool __stdcall OpenPlayerStats(void *list, const char *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[15] = (int)list + (int)settings;
    g_clob();
    return true;
}
// 0xA4900: all on the stack (ret 0xC).
bool CB3OnlineLobbySelectPage::Activate(int a, bool c)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(c);
    g_sink[16] = (int)this + a + c;
    g_clob();
    return true;
}

void CB3OnlineBuddiesMenuPage::Update() {}
void CB3OnlineBuddiesMenuPage::Release() {}
void CB3OnlineReadMailMenuPage::Update() {}
void CB3OnlineReadMailMenuPage::Release() {}

CB3OnlineBuddiesState g_state6F8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CB3OnlineBuddiesState *s = &g_state6F8;
    if (msg == 99) {
        // a second caller with a variable index keeps GetMessage's index parameter from folding to 0
        static char text[8], date[8];
        g_buddyClient.GetMessage((const char *)b, c, text, date);
        return;
    }
    s->OnMessage(msg, 0, b, c);
}
#include "training.state.cpp"
