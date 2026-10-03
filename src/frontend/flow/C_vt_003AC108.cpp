// Menu-flow state C_vt_003AC108 (g_menuFlow+0x6D8) (config/tu_split.csv tu 172, 0x6F350-0x6FC90,
// .CRT$XCU segment 165: headers H1 H2 H3 H5 H4 H6 H7). The online vehicle-pick flow: +0x18 is
// the sub-state of the screen being shown, +0x19 the pick being made. These are the per-sub-state
// result handlers called from OnMessage (0x6F900, not decompiled yet).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow_p15.h"

struct SFlowState108 : CState
{
    char m_mode;                        // +0x18
    char m_pick;                        // +0x19
};

static inline SFlowState108 *View(C_vt_003AC108 *s)
{
    return static_cast<SFlowState108 *>(static_cast<CState *>(s));
}

static inline COnlineScreenSelection *SelectionScreen()
{
    return reinterpret_cast<COnlineScreenSelection *>(&g_screenMgr.m_sC9C0);
}

static inline COnlineScreen3AC084 *VehicleScreenA()
{
    return reinterpret_cast<COnlineScreen3AC084 *>(&g_screenMgr.m_s6E20);
}

// FUNCTION: 0x0006f760
bool FlowState108_6F760(int result)
{
    if (result != 0x24) {
        g_menuFlow.SetState(kState_5B0, 0);
        return true;
    }
    g_menuFlow.SetState(kState_6F8, 1);
    return true;
}

// FUNCTION: 0x0006f700
bool FlowState108_6F700(int result, C_vt_003AC108 *state)
{
    switch (result) {
    case 0x2c:
        View(state)->m_pick = 4;
        OnlineListOpenOn(&g_screenMgr.m_sBDA0, (char *)&g_screenMgr.m_s6E40 + 4);
        View(state)->m_mode = 8;
        return true;
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<COnlineScreen3ABDEC *>(&g_screenMgr.m_s6DBC)->Activate();
        break;
    }
    return true;
}

// FUNCTION: 0x0006f620
bool FlowState108_6F620(int result, C_vt_003AC108 *state)
{
    switch (result) {
    case 0x2c:
        View(state)->m_pick = 5;
        OnlineListOpenOn(&g_screenMgr.m_sBDA0, (char *)&g_screenMgr.m_s6E40 + 4);
        View(state)->m_mode = 8;
        return true;
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    case 3:
        View(state)->m_mode = 2;
        reinterpret_cast<COnlineScreen6E20 *>(&g_screenMgr.m_s6E20)->Open(SelectionScreen()->m_08);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f690
bool FlowState108_6F690(int result, C_vt_003AC108 *state)
{
    switch (result) {
    case 0x2c:
        View(state)->m_pick = 6;
        OnlineListOpenOn(&g_screenMgr.m_sBDA0, (char *)&g_screenMgr.m_s6E40 + 4);
        View(state)->m_mode = 8;
        return true;
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    case 3:
        View(state)->m_mode = 3;
        reinterpret_cast<COnlineScreen3AC084 *>(&g_screenMgr.m_s9500)->Activate(SelectionScreen()->m_10);
        break;
    }
    return true;
}

// FUNCTION: 0x0006f470
bool FlowState108_6F470(C_vt_003AC108 *state, int result)
{
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    case 3:
        View(state)->m_mode = 0;
        reinterpret_cast<COnlineScreen3ABDEC *>(&g_screenMgr.m_s6DBC)->Activate();
        return true;
    }
    if (SelectionScreen()->m_04 == 1) {
        View(state)->m_mode = 2;
        reinterpret_cast<COnlineScreen6E20 *>(&g_screenMgr.m_s6E20)->Open(SelectionScreen()->m_08);
        return true;
    }
    View(state)->m_mode = 3;
    reinterpret_cast<COnlineScreen3AC084 *>(&g_screenMgr.m_s9500)->Activate(SelectionScreen()->m_10);
    return true;
}

// FUNCTION: 0x0006f500 (NONMATCHING the game computes pos-1 (movzx/dec edx) before loading and pushing the vehicle id, then branches on it (je) between `push 5`/`push 6`; here the dec/branch sits before the loads; tried: if/else, switch(pos) case 1, ternary arg, mode local, if(pos==1) first)
bool FlowState108_6F500(int result, C_vt_003AC108 *state)
{
    switch (result) {
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    case 3:
        SelectionScreen()->Func_B2520();
        View(state)->m_mode = 1;
        return true;
    }
    if (VehicleScreenA()->m_list.pos != 1) {
        OnlineSettingsOpen(&g_screenMgr.m_s6E40, 5, SelectionScreen()->m_08);
        View(state)->m_mode = 5;
        return true;
    }
    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 6, SelectionScreen()->m_08);
    View(state)->m_mode = 5;
    return true;
}
