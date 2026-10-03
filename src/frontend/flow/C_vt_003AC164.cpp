// Menu-flow state C_vt_003AC164 (g_menuFlow+0x5B0) (config/tu_split.csv tu 167, 0x6E730-0x6EBF0,
// .CRT$XCU segment 160: headers H1 H2 H3 H5 H4 H6 H7). Result handlers of the online sub-screens
// the state shows; +0x18 is the sub-state. OnMessage (0x6E730) is not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow_p15.h"
#include "common/conv.h"

struct SFlowState164 : CState
{
    int m_mode;                         // +0x18
};

static inline SFlowState164 *View(C_vt_003AC164 *s)
{
    return static_cast<SFlowState164 *>(static_cast<CState *>(s));
}

// FUNCTION: 0x0006ea50
// Result handler: result=EAX, state on the stack (ret 4).
void __stdcall FlowState164_6EA50(int result, C_vt_003AC164 *state)
{
    CONV_STACK(state);
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        break;
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<COnlineScreen3ABDFC *>(&g_screenMgr.m_s4BC0)->Activate();
        break;
    case 1:
    {
        // The loaded value is both remembered in the flow and passed as SetState's argument (EDI).
        int value = *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_screenMgr.m_s7D70) + 4);
        *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_menuFlow) + 0x6AC) = value;
        g_menuFlow.SetState(kState_928, value);
        break;
    }
    }
}

// FUNCTION: 0x0006eba0
// Result handler: result=EAX, state on the stack (ret 4).
void __stdcall FlowState164_6EBA0(int result, C_vt_003AC164 *state)
{
    CONV_STACK(state);
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        break;
    case 1:
    case 3:
        View(state)->m_mode = 2;
        OnlineFriendsActivate(&g_screenMgr.m_sD020);
        break;
    }
}
