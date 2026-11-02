// Harness driver for src/frontend/screens/C_vt_003AC0D0.cpp.
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "frontend/widgetmgr.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

bool  g_feFlag_55927E;
bool  g_fe_5A3759;
float g_fe_572104[8];

// 0x1B4230 CStateMachine::Notify: standard (virtual) convention; pinned.
void CStateMachine::Notify(int a, int b) { if (m_current) m_current->OnMessage(5, m_context, a, b); }
// 0x20D40 CPad::Button12: this=ECX, edge on the stack (ret 4).
static void (*volatile g_clob20D40)();
int CPad::Button12(bool edge)
{
    CONV_STACK(edge);
    g_feSink[4] = (int)this;            // esc366 tried `1 << (int)this`: this=ECX (SAME) but 0x83270 389 unchanged
    g_clob20D40();
    return g_feSink[5] + edge;
}
// 0x141400 (this=EAX)
void CSfxPlayer::Func_141400() { m_enabled = false; g_feClob1(); }
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_feClob2();
    g_feSink[6] = item + on + (int)scale;   // esc352: scale on the stack (game XMM5); XmmBusy5 forms: 389 (still stack), 393 (XMM0)
}

void CStateMachine::Init(int, const CStateEntry *, CStateClock *) {}
void CStateMachine::Shutdown() {}
void CStateMachine::Update() {}
void CStateMachine::OnLeave(CState *, int) {}
void CStateMachine::OnEnter(CState *, int) {}

C_vt_003AC0D0 g_padOptions;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_padOptions;
    s->Slot0();
    s->Slot1();
}
