// Harness driver for src/frontend/flow/newprofile.cpp (0x68620 CB3MyBurnoutProfileCreateNewState::OnMessage).
// Shaped like CB3MyBurnoutProfileSaveState's driver (same g_memCardMaster update, SetState and Release callees).
#include "core/inobject.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/openprofile.h"
#include "frontend/newprofile.h"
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

#define g_race_2D09C IN_OBJECT(g_game, 0x2d09c, bool *)  // 0x004D423C
void *volatile g_escape1C0[] = { &g_race_2D09C };

// 0x7CD40 FeProfileScreenStart: screen=ESI (kept).
bool FeProfileScreenStart(CB3MyBurnoutProfileCreateNewPage *screen)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[0] = (int)screen;
    g_sink[1] = (int)screen;
    return g_sink[2] != 0;
}
// 0x7DEE0 FeProfileNameEntered: screen=ESI (kept).
void FeProfileNameEntered(CB3MyBurnoutProfileCreateNewPage *screen)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[3] = (int)screen;
    g_sink[4] = (int)screen;
}
// 0x7DFA0 FeProfileNameConfirm: screen=EAX.
void FeProfileNameConfirm(CB3MyBurnoutProfileCreateNewPage *screen)
{
    g_sink[5] = (int)screen;
    W4A_NEEDS_ALIGNED();
    g_clob();
}
// 0x7DBD0 ProcessNewProfileCardEvent: key=EAX, screen=ECX.
void ProcessNewProfileCardEvent(CB3MyBurnoutProfileCreateNewPage *screen, int key)
{
    g_sink[6] = key;
    g_sink[7] <<= (int)screen;
    W4A_NEEDS_ALIGNED();
    g_clob();
}
// 0x7D8B0 FeProfileMenuSetup: mode=EDI, screen=ESI (both kept).
void FeProfileMenuSetup(int mode, CB3MyBurnoutProfileCreateNewPage *screen)
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[8] = (int)screen;
    g_sink[9] = mode;
    g_sink[10] = (int)screen;
    g_sink[11] = mode;
}
// 0xD1440 Release (slot 1, called directly: this=ECX).
void CB3ProfileMessageBoxComponent::Release() { W4A_NEEDS_ALIGNED(); g_sink[15] = (int)this; g_clob(); }
void CB3ProfileMessageBoxComponent::UpdateFrame(int arg) { g_sink[16] = arg; }

CB3MyBurnoutProfileCreateNewState g_state398;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state398;
    s->OnMessage(msg, 0, b, c);
}
#include "noticechoice.state.cpp"
