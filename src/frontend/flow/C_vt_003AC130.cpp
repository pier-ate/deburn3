// Menu-flow state C_vt_003AC130 (g_menuFlow+0x928) (config/tu_split.csv tu 170, 0x6EEE0-0x6F0E0,
// .CRT$XCU segment 163: headers H1 H2 H3 H5 H4 H6 H7). Drives the online lobby menu screen
// (g_screenBDF4); m_data[0] (+0x18) is the sub-state of the screen.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "frontend/flow.h"
#include "frontend/frontendrequest.h"
#include "frontend/online/screens_online_004.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "frontend/flow_p15.h"

struct SFlowState130 : CState
{
    int m_mode;                         // +0x18
};

// 0x6EF70: this=ECX, result code=EAX; handles result code in mode 0.
void FlowState130_Mode0Result(int result, C_vt_003AC130 *state);

// Same body as PromptResult, written twice in the source (the linker folds them into 0x6F0C0).
void __stdcall FlowState130_PromptResult2(int result, C_vt_003AC130 *state)
{
    CONV_STACK(state);
    switch (result) {
    case 1:
    case 3:
        static_cast<SFlowState130 *>(static_cast<CState *>(state))->m_mode = 0;
        g_screenBDF4.Open();
        break;
    }
}
void FlowState130_Mode0Result(int result, C_vt_003AC130 *state);
void __stdcall FlowState130_PromptResult(int result, C_vt_003AC130 *state);

// FUNCTION: 0x0006eee0
void C_vt_003AC130::OnMessage(int msg, int a, int b, int c)
{
    SFlowState130 *self = static_cast<SFlowState130 *>(static_cast<CState *>(this));
    switch (msg) {
    case FLOW_MSG_ENTER:
        // q17x: 0x6EF32 reads 0x463D4B. It was written as byte 0x12F of g_seriesTable, which lies in another object of ours.
        if (g_frontEndRequest.m_onlinePending) {
            g_menuFlow.SetState(kState_260, 0);
            return;
        }
        self->m_mode = 0;
        g_screenBDF4.Open();
        break;

    case FLOW_MSG_RESULT:
        switch (self->m_mode) {
        case 0:
            FlowState130_Mode0Result(b, this);
            break;
        case 1:
            FlowState130_PromptResult(b, this);
            break;
        case 2:
            FlowState130_PromptResult2(b, this);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006ef70
// The lobby menu's result codes while the menu itself is up (mode 0): picks the next flow state
// or opens one of the prompts (modes 1 and 2).
void FlowState130_Mode0Result(int result, C_vt_003AC130 *state)
{
    SFlowState130 *self = static_cast<SFlowState130 *>(static_cast<CState *>(state));
    switch (result) {
    case 1:
        switch (g_screenBDF4.m_list.pos) {
        case 1:
            g_menuFlow.SetState(kState_5F0, 0);
            break;
        case 0:
            g_menuFlow.SetState(kState_5D0, 0);
            break;
        }
        break;
    case 3:
        g_menuFlow.SetState(kState_5B0, 0);
        break;
    case 27:
        g_screenBDF4.Func_A7D50();
        break;
    case 25:
        g_screenBDF4.LeaveState();
        break;
    case 26:
        g_screenBDF4.RestoreState();
        break;
    case 36:
        g_menuFlow.SetState(kState_6F8, 0);
        break;
    case 42:
        self->m_mode = 1;
        reinterpret_cast<COnlineScreen3ABE04 *>(&g_screenMgr.m_s6BE0)
            ->Activate(reinterpret_cast<const unsigned short *>(g_screenBDF4.m_name), 2);
        break;
    case 44:
        self->m_mode = 2;
        OnlineListOpenOn(&g_screenMgr.m_sBDA0, g_screenBDF4.m_name);
        break;
    }
}

// FUNCTION: 0x0006f0c0
// Result handler for the modes 1 and 2: the prompt closes, back to the menu (code 1 or 3).
// result=EAX, state on the stack (ret 4).
void __stdcall FlowState130_PromptResult(int result, C_vt_003AC130 *state)
{
    CONV_STACK(state);
    switch (result) {
    case 1:
    case 3:
        static_cast<SFlowState130 *>(static_cast<CState *>(state))->m_mode = 0;
        g_screenBDF4.Open();
        break;
    }
}
