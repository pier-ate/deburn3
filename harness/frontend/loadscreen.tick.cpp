// Stand-ins for CFeObject::Func_636D0 (0x636D0): the globals it reads, the widget manager and menu flow as raw
// storage (classes with virtuals), CInput::ActivePadsConnected (0x17750), C_vt_003AB4B8::Slot0 (0xC2DF0)
// and CStateMachine::SetState (0x146E0).
#include "frontend/widgetmgr.h"
#include "frontend/menuflow.h"
#include "game/input.h"
#include "app/appstate.h"
#include "net/netsession_min.h"
#include "common/conv.h"

int g_screenWidth, g_screenHeight, g_safeAreaLeft, g_safeAreaRight, g_safeAreaTop;
int g_fe_4D4244, g_fe_4D537C;
char g_fe_559F8C[16];
float g_audio4AE1FC;
float g_fe_557854, g_fe_557868;
CAppState g_app;
CInput g_input;
CNetEventSink *g_netEventSink;
int g_netEventArg;
extern "C" char g_widgetMgrStorage[0x8000];
char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_menuFlowStorage[0x1000];
char g_menuFlowStorage[0x1000];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
void *volatile g_tickEscape[] = { &g_screenWidth, &g_screenHeight, &g_safeAreaLeft, &g_safeAreaRight, &g_safeAreaTop,
    &g_fe_4D4244, &g_fe_4D537C, g_fe_559F8C, &g_audio4AE1FC, &g_fe_557854, &g_fe_557868, &g_app, &g_input,
    &g_netEventSink, &g_netEventArg, g_widgetMgrStorage, g_menuFlowStorage };

static void (*volatile g_tickClob)();
static volatile int g_tickSink;
bool CInput::ActivePadsConnected() { g_tickSink = numActive; g_tickClob(); return g_tickSink != 0; }
void C_vt_003AB4B8::Slot0(int arg) { CONV_STACK(arg); g_tickSink = arg; g_tickClob(); }
void CStateMachine::SetState(CgsID id, int arg) { CONV_STACK(id); CONV_STACK(arg); g_tickSink = (int)id + arg; g_tickClob(); }
