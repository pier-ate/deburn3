// Harness driver for src/frontend/flow/saveprofile.cpp (0x68D00 CB3MyBurnoutProfileSaveState::OnMessage).
// Shaped like CB3MyBurnoutProfileLoadState's driver (same g_memCardMaster update, SetState and Release callees).
#include "core/inobject.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/nameentryflow.h"
#include "gamemodes/savestate.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_saveFlowStorage[0x18];
char g_saveFlowStorage[0x18];
#pragma comment(linker, "/alternatename:?g_memCardMaster@@3VCStateMachine@@A=_g_saveFlowStorage")
extern "C" char g_widgetMgrStorage[0x8000];
char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[24];

#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D
void *volatile g_escape1EC[] = { &g_saveFromStart };

// 0x64500 FlowPickNext: no arguments.
__declspec(noinline) void FlowPickNext() { W4A_NEEDS_ALIGNED(); g_clob(); g_sink[0] = 1; g_clob(); }
// 0x7FC60 ProcessSavePageCardEvent: key=EAX, s=ECX.
void ProcessSavePageCardEvent(CB3MyBurnoutProfileSavePage *s, int key)
{
    g_sink[1] = key;
    g_sink[2] <<= (int)s;
    W4A_NEEDS_ALIGNED();
    g_clob();
}
// 0x7FFE0 ConfirmNameEntry: s=ESI (kept).
void ConfirmNameEntry(CB3MyBurnoutProfileSavePage *s)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[3] = (int)s;
    g_clob();
    g_sink[4] = (int)s;
}
// 0x800C0 CancelNameEntry: s=EAX.
void CancelNameEntry(CB3MyBurnoutProfileSavePage *s)
{
    g_sink[5] = (int)s;
    W4A_NEEDS_ALIGNED();
    g_clob();
}
// 0x7F040 PrepareProfileSavePage: s=ESI (kept).
bool PrepareProfileSavePage(CB3MyBurnoutProfileSavePage *s)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[6] = (int)s;
    g_clob();
    return g_sink[7] != (int)s;
}
// 0x7F9D0 ShowSaveMessage: s=ESI, kind=EDI (both kept across the calls).
void ShowSaveMessage(CB3MyBurnoutProfileSavePage *s, int kind)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[8] = (int)s;
    g_sink[9] = kind;
    g_clob();
    g_sink[10] = (int)s;
    g_sink[11] = kind;
    g_sink[17] = (int)s;
}
// 0xCDDD0 Show: this=ECX, show=AL, arg on the stack, ret 4.
void CB3OnScreenKeyboardComponent::Show(bool show, int arg)
{
    CONV_STACK(arg);
    g_sink[12] = show;
    g_sink[13] <<= (int)this;
    W4A_NEEDS_ALIGNED();
    g_sink[14] = arg;
    g_clob();
}
// 0xD1440 Release (slot 1, called directly: this=ECX).
void CB3ProfileMessageBoxComponent::Release() { W4A_NEEDS_ALIGNED(); g_sink[15] = (int)this; g_clob(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) { g_sink[16] = arg; }

CB3MyBurnoutProfileSaveState g_state368;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state368;
    s->OnMessage(msg, 0, b, c);
}
