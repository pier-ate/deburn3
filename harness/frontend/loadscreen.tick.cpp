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
float g_timeStep;
extern float g_fe_557868;  extern float g_fe_557854;
CAppState g_app;
CInput g_input;
extern "C" char g_widgetMgrStorage[0x8000];
char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_menuFlowStorage[0x1000];
char g_menuFlowStorage[0x1000];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
void *volatile g_tickEscape[] = { &g_screenWidth, &g_screenHeight, &g_safeAreaLeft, &g_safeAreaRight, &g_safeAreaTop,
    &g_fe_4D4244, &g_fe_4D537C, g_fe_559F8C, &g_timeStep, &g_fe_557854, &g_fe_557868, &g_app, &g_input,
    g_widgetMgrStorage, g_menuFlowStorage };

static void (*volatile g_tickClob)();
static volatile int g_tickSink;
// esc356: 0x17750 this=EDX, a leaf: the real body (as C_vt_003AB4B8.drv.cpp).
bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < kNumPlayers; i++) {
        if (m_b3b[i] && pads[padOfPlayer[i]].device->port == -1)
            return false;
    }
    return true;
}
void C_vt_003AB4B8::Slot0(int arg) { CONV_STACK(arg); g_tickSink = arg << (int)this; g_tickClob(); }   // 0xC2DF0 this=ECX (esc356: shift count)
// 0x146E0: this and id on the stack, arg in EDI, ret 0xC (esc356: the modec.v02 form).
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    for (int i = 0; i < 3; i++) {
        g_tickClob();
        g_tickSink += i;
    }
    g_tickSink = arg;
    g_tickClob();
    g_tickSink ^= arg;
}
