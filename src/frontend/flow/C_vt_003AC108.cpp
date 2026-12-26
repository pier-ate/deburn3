// Menu-flow state C_vt_003AC108 (g_menuFlow+0x6D8) (config/tu_split.csv tu 172, 0x6F350-0x6FC90,
// .CRT$XCU segment 165: headers H1 H2 H3 H5 H4 H6 H7). The online vehicle-pick flow: +0x18 is
// the sub-state of the screen being shown, +0x19 the pick being made. These are the per-sub-state
// result handlers called from OnMessage (0x6F900, not decompiled yet).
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 184 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants184(float r) { return r * krPopupWidth; }
#include "frontend/flow_p15.h"
#include "net/netsession_min.h"

// The per-sub-state handlers below stay out of line in the game (called from OnMessage only).
__declspec(noinline) bool FlowState108_6F760(int result);
__declspec(noinline) bool FlowState108_6F700(int result, C_vt_003AC108 *state);
__declspec(noinline) bool FlowState108_6F620(int result, C_vt_003AC108 *state);
__declspec(noinline) bool FlowState108_6F690(int result, C_vt_003AC108 *state);
__declspec(noinline) bool FlowState108_6F470(C_vt_003AC108 *state, int result);
__declspec(noinline) bool FlowState108_6F500(int result, C_vt_003AC108 *state);
__declspec(noinline) bool FlowState108_6F350(int result, C_vt_003AC108 *state);
__declspec(noinline) bool FlowState108_6F590(int result, C_vt_003AC108 *state);
__declspec(noinline) bool FlowState108_6F7A0(int result, C_vt_003AC108 *state);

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

static inline COnlineScreen3AC084 *VehicleScreenB()
{
    return reinterpret_cast<COnlineScreen3AC084 *>(&g_screenMgr.m_s9500);
}

static inline COnlineScreen3ABDEC *MenuScreen()
{
    return reinterpret_cast<COnlineScreen3ABDEC *>(&g_screenMgr.m_s6DBC);
}

// FUNCTION: 0x0006f350
bool FlowState108_6F350(int result, C_vt_003AC108 *state)
{
    switch (result) {
    default:
        switch (MenuScreen()->m_list.pos) {
        case 0:
            OnlineSettingsOpen(&g_screenMgr.m_s6E40, 0, 0);
            View(state)->m_mode = 4;
            return true;
        case 1:
            OnlineSettingsOpen(&g_screenMgr.m_s6E40, 1, 0);
            View(state)->m_mode = 4;
            return true;
        case 2:
            OnlineSettingsOpen(&g_screenMgr.m_s6E40, 2, 0);
            View(state)->m_mode = 4;
            return true;
        case 3:
            OnlineSettingsOpen(&g_screenMgr.m_s6E40, 3, 0);
            View(state)->m_mode = 4;
            return true;
        case 4:
            OnlineSettingsOpen(&g_screenMgr.m_s6E40, 4, 0);
            View(state)->m_mode = 4;
            return true;
        case 5:
            SelectionScreen()->Func_B2520();
            View(state)->m_mode = 1;
            return true;
        }
        break;
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    case 3:
        g_menuFlow.SetState(kState_5B0, 0);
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

// FUNCTION: 0x0006f500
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
    int p = VehicleScreenA()->m_list.pos - 1;
    CgsID v = SelectionScreen()->m_08;
    if (p != 0)
        OnlineSettingsOpen(&g_screenMgr.m_s6E40, 5, v);
    else
        OnlineSettingsOpen(&g_screenMgr.m_s6E40, 6, v);
    View(state)->m_mode = 5;
    return true;
}

// FUNCTION: 0x0006f590
bool FlowState108_6F590(int result, C_vt_003AC108 *state)
{
    switch (result) {
    case 3:
        SelectionScreen()->Func_B2520();
        View(state)->m_mode = 1;
        return true;
    case 0x24:
        g_menuFlow.SetState(kState_6F8, 1);
        return true;
    }
    int p = VehicleScreenB()->m_list.pos - 1;
    CgsID v = SelectionScreen()->m_10;
    if (p != 0)
        OnlineSettingsOpen(&g_screenMgr.m_s6E40, 7, v);
    else
        OnlineSettingsOpen(&g_screenMgr.m_s6E40, 8, v);
    View(state)->m_mode = 6;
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

// FUNCTION: 0x0006f7a0
bool FlowState108_6F7A0(int result, C_vt_003AC108 *state)
{
    if (result != 0x24) {
        View(state)->m_mode = View(state)->m_pick;
        switch (View(state)->m_pick) {
        case 6: {
            CgsID v = SelectionScreen()->m_10;
            switch (VehicleScreenB()->m_list.pos) {
            case 1:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 8, v);
                return true;
            case 0:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 7, v);
                return true;
            }
            break;
        }
        case 5: {
            CgsID v = SelectionScreen()->m_08;
            switch (VehicleScreenA()->m_list.pos) {
            case 1:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 6, v);
                return true;
            case 0:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 5, v);
                return true;
            }
            break;
        }
        case 4:
            switch (MenuScreen()->m_list.pos) {
            case 0:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 0, 0);
                return true;
            case 1:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 1, 0);
                return true;
            case 2:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 2, 0);
                return true;
            case 3:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 3, 0);
                return true;
            case 4:
                OnlineSettingsOpen(&g_screenMgr.m_s6E40, 4, 0);
                return true;
            }
            break;
        }
    } else {
        g_menuFlow.SetState(kState_6F8, 1);
    }
    return true;
}

// FUNCTION: 0x0006f900
// Message handler. msg 0 resets the sub-state, 2 closes the rank query, 3 is "state entered"
// (b points at the message: its +8 is the entered state's id) and opens the screen for the
// sub-state, 5 forwards the result code to the per-sub-state handler.
void C_vt_003AC108::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case 0:
        View(this)->m_mode = 0;
        return;
    case 3:
        if (*(const CgsID *)(b + 8) == kState_6F8) {
            if (!g_netSession.m_lobby.OpenRankQuery("PS2.en"))
                goto error;
            switch (View(this)->m_mode) {
            case 1:
                SelectionScreen()->Func_B2520();
                return;
            case 2:
                reinterpret_cast<COnlineScreen6E20 *>(&g_screenMgr.m_s6E20)->Open(SelectionScreen()->m_08);
                return;
            case 3:
                VehicleScreenB()->Activate(SelectionScreen()->m_10);
                return;
            case 4:
                switch (MenuScreen()->m_list.pos) {
                case 1:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 1, 0);
                    return;
                case 2:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 2, 0);
                    return;
                case 3:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 3, 0);
                    return;
                case 4:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 4, 0);
                    return;
                default:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 0, 0);
                    return;
                }
            case 5: {
                CgsID v = SelectionScreen()->m_08;
                switch (VehicleScreenA()->m_list.pos) {
                case 1:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 6, v);
                    break;
                default:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 5, v);
                    break;
                }
                return;
            }
            case 6: {
                CgsID v = SelectionScreen()->m_10;
                switch (VehicleScreenB()->m_list.pos) {
                case 1:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 8, v);
                    break;
                default:
                    OnlineSettingsOpen(&g_screenMgr.m_s6E40, 7, v);
                    break;
                }
                return;
            }
            case 8:
                OnlineListOpenOn(&g_screenMgr.m_sBDA0, (char *)&g_screenMgr.m_s6E40 + 4);
                return;
            case 7:
                return;
            default:
                goto activate;
            }
        }
        if (!g_netSession.m_lobby.OpenRankQuery("PS2.en")) {
        error:
            View(this)->m_mode = 7;
            g_screenMgr.m_s0F0C.Show(0x81, 0x44F, 2);
            return;
        }
        View(this)->m_mode = 0;
    activate:
        MenuScreen()->Activate();
        return;
    case 2:
        g_netSession.m_lobby.CloseRankQuery();
        return;
    case 5:
        switch (View(this)->m_mode) {
        case 0:
            FlowState108_6F350(b, this);
            return;
        case 1:
            FlowState108_6F470(this, b);
            return;
        case 2:
            FlowState108_6F500(b, this);
            return;
        case 3:
            FlowState108_6F590(b, this);
            return;
        case 4:
            FlowState108_6F700(b, this);
            return;
        case 5:
            FlowState108_6F620(b, this);
            return;
        case 6:
            FlowState108_6F690(b, this);
            return;
        case 7:
            FlowState108_6F760(b);
            return;
        case 8:
            FlowState108_6F7A0(b, this);
            return;
        }
        return;
    }
}
