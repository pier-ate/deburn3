// Harness driver for src/frontend/flow/loadprofile.cpp (0x68980 CB3MyBurnoutProfileLoadState::OnMessage).
// Shaped like CB3BootMemoryCardState's driver (same g_memCardMaster update and SetState calls).
#include "core/inobject.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/newprofile.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "core/textbank.h"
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
static volatile int g_sink[16];

#define g_race_2D09C IN_OBJECT(g_game, 0x2d09c, bool *)  // 0x004D423C
void *volatile g_escape200[] = { &g_race_2D09C, &g_textBank };

// 0x7E660 ProcessLoadPageCardEvent: s=ESI (kept), key=ECX.
void ProcessLoadPageCardEvent(CB3MyBurnoutProfileLoadPage *s, int key)
{
    W4A_NEEDS_ALIGNED();
    g_sink[0] = key;
    g_clob();
    g_sink[1] = (int)s;
    g_clob();
    g_sink[2] = (int)s;
}
// 0x7E0D0 PrepareProfileLoadPage: screen=ESI (kept).
bool PrepareProfileLoadPage(CB3MyBurnoutProfileLoadPage *screen)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[3] = (int)screen;
    g_clob();
    return g_sink[4] != (int)screen;
}
// 0x18790: no arguments.
void StartLoad() { W4A_NEEDS_ALIGNED(); g_clob(); g_sink[5] = 1; g_clob(); }

// 0xD1440 / 0xD5AD0 Release (slot 1, called directly: this=ECX).
void CB3ProfileMessageBoxComponent::Release() { W4A_NEEDS_ALIGNED(); g_sink[6] = (int)this; g_clob(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) { g_sink[7] = arg; }
void CB3PromptsComponent::Release() { W4A_NEEDS_ALIGNED(); g_sink[8] = (int)this; g_clob(); }
void CB3PromptsComponent::UpdateFrame(int arg) { g_sink[9] = arg; }
// 0xD0890 Open: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
bool CB3ProfileMessageBoxComponent::Open(bool flag, int a, const unsigned short *text, int b, bool c)
{
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    W4A_NEEDS_ALIGNED();
    g_sink[12] = (int)flag;
    int x = a + g_sink[10];           // two values live across the calls take ESI/EDI, so this=EBX
    int y = (int)text + c + b + g_sink[11];
    m_active = true;
    m_0B = false;
    g_clob();
    g_sink[13] = x;
    g_clob();
    g_sink[14] = (int)this;
    g_sink[15] = y + x;
    return true;
}

CB3MyBurnoutProfileLoadState g_state350;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state350;
    s->OnMessage(msg, 0, b, c);
}
