#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
// Harness driver for src/frontend/screens/vibration.cpp.
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "frontend/widgetmgr.h"
#define FE_STANDIN_PLAY
#include "../fe_standins.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_widgetMgrStorage[0x7640];
extern char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

#include "../../common/xmmparam.h"
static volatile float g_feF[4];
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };

// 0x1B4230 CStateMachine::Notify: standard (virtual) convention; pinned.
void CStateMachine::Notify(int a, int b) { if (m_current) m_current->OnMessage(5, m_context, a, b); }
// 0x20D40 CPad::StartButton: this=ECX, edge on the stack (ret 4).
// w49v: the real body (src/app/paddriving.cpp, as soundoptions.drv.cpp does): this=ECX, 0x6F bytes.
#include "../../../src/app/paddriving.cpp"
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/carpictures.h"
#include "frontend/voptionsselect.h"
#include "frontend/menudesc.h"
// 0x141400 (this=EAX)
void CSfxPlayer::PlayVertical() { m_enabled = false; g_feClob1(); }
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_feF[2] = scale;                       // w49v: the XmmBusy5 form (as tracksetup.drv.cpp): scale=XMM5
    XmmBusy5();
    g_feF[3] = scale;
    g_feSink[6] = item + on;
    g_feClob2();
}

void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}

CB3MyBurnoutSettingsControllerPage g_padOptions;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_padOptions;
    s->Update();
    s->Release();
}

// ---- the driver of screens_022.cpp until q2x (tools/filemerge.py) ----
// 0xB9620 Open: this and mode on the stack, ret 8; holds a 16-aligned object (realign16 frame).
static float *volatile g_p16;
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    __declspec(align(16)) float a16[4] = { 0, 0, 0, 0 };
    g_p16 = a16;
    g_ssClob();
    m_style = (char)mode;
    return true;
}

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[8])  // 0x00559F8C
extern char g_vibrationTextIds[];
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45

// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    SS_NEED();
    g_ssSink[3] = (int)header;
    g_ssSink[4] = header->numRows;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[5] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[6] = (int)this;
    return true;
}
static CB3MyBurnoutSettingsControllerPage g_screen;
static volatile bool g_inX;
void *volatile g_p22Escape[] = { g_fe_559F8C, &g_screen, g_vibrationTextIds, &g_onlineActivePlayer,
                                 &g_textBank };   // esc417: the game re-reads g_textBank in the body loop

extern "C" __declspec(dllexport) void HarnessEntry_screens_022()
{
    ALIGN_PROVIDER();               // the callers (0x674A0, 0x69460) have `and esp,-8` frames
    g_screen.Prepare(g_inX);     // called from FlowOptionsResult (0x674A0) and 0x69460
}
