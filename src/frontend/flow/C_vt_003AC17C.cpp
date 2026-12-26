// Menu-flow state C_vt_003AC17C (g_menuFlow+0x610) (config/tu_split.csv tu 169, 0x6EC60-0x6EEE0,
// .CRT$XCU segment 162: headers H1 H2 H3 H5 H4 H6 H7). The Xbox Live lobby-link flow: +0x18 is the
// sub-state. OnMessage (0x6EE00, not decompiled yet) dispatches the result code to the
// per-sub-state handlers below.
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
#include "frontend/screenmgr.h"
#include "frontend/online/screens_xblserver.h"
#include "cg1/xnetlink.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "core/conv.h"

struct SFlowState17C : CState
{
    int m_mode;                         // +0x18
};

static inline SFlowState17C *View(C_vt_003AC17C *s)
{
    return static_cast<SFlowState17C *>(static_cast<CState *>(s));
}

// 0xFE760: lobby event text id (kind in EAX).
int LobbyEventTextId(int kind);
void FlowState17C_ShowEventPrompt(C_vt_003AC17C *state);

// FUNCTION: 0x0006ec60
// Result handler of the first sub-state: result=EAX, state on the stack (ret 4).
void __stdcall FlowState17C_6EC60(int result, C_vt_003AC17C *state)
{
    CONV_STACK(state);
    switch (result) {
    case 0x14:
        FlowState17C_ShowEventPrompt(state);
        break;
    case 3:
        g_menuFlow.SetState(kState_0C0, 0);
        break;
    case 1:
        g_menuFlow.SetState(kState_630, 0);
        break;
    }
}
void FlowState17C_ShowEventPrompt(C_vt_003AC17C *state);

// FUNCTION: 0x0006ecc0
// Result handler of the second sub-state: result=EAX, state=ESI.
void FlowState17C_6ECC0(int result, C_vt_003AC17C *state)
{
    switch (result) {
    case 1:
        g_menuFlow.SetState(kState_630, 0);
        break;
    case 3:
        g_xnetLink.CXNetLink::Disconnect();     // q17x: qualified (here and below): g_xnetLink is a place in g_netSession, so VC does not know its class for sure and would call by vtable
        g_menuFlow.SetState(kState_0C0, 0);
        break;
    case 0x14:
        FlowState17C_ShowEventPrompt(state);
        break;
    case 0x1C:
        reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                      // 0x4D5378
        reinterpret_cast<char *>(&g_netSession)[0x30DCB] = 1;                // 0x5A374B
        break;
    case 0x29:
        g_xnetLink.CXNetLink::Disconnect();
        View(state)->m_mode = 0;
        break;
    }
}

// FUNCTION: 0x0006ed80
// Result handler of the last sub-state: result=EAX.
void FlowState17C_6ED80(int result)
{
    switch (result) {
    case 3:
        g_menuFlow.SetState(kState_0C0, 0);
        g_xnetLink.CXNetLink::Disconnect();
        break;
    case 1:
        g_menuFlow.SetState(kState_0C0, 0);
        MATCH_VOLATILE int *kind = &g_xnetLink.m_18;   // MATCH_VOLATILE: only form found (plain loses 0x6ED80)
        if (*kind == 4 || *kind == 3 || *kind == 5) {
            reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                  // 0x4D5378
            reinterpret_cast<char *>(&g_netSession)[0x30DCB] = 1;            // 0x5A374B
        }
        g_xnetLink.CXNetLink::Disconnect();
        break;
    }
}

// FUNCTION: 0x0006ee00 ?OnMessage@C_vt_003AC17C@@
// Message handler: msg 3 -> state 630; msg 5 -> per-sub-state result handler (result in a).
void C_vt_003AC17C::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case 5:
        switch (View(this)->m_mode) {
        case 0:
            FlowState17C_6EC60(a, this);
            break;
        case 1:
            FlowState17C_6ECC0(a, this);
            break;
        case 2:
            FlowState17C_6ED80(a);
            break;
        case 3:
            return;     // a non-empty arm keeps label 3, so 4 labels -> jump table (esc22 S02)
        }
        break;
    case 3:
        g_menuFlow.SetState(kState_630, 0);
        break;
    }
}

// FUNCTION: 0x0006ee90
// Sub-state 2: shows the lobby event prompt (a retry prompt for the link-state events 3..5).
// state=EAX.
void FlowState17C_ShowEventPrompt(C_vt_003AC17C *state)
{
    View(state)->m_mode = 2;
    int kind = g_xnetLink.m_18;
    if (kind != 4 && kind != 3 && kind != 5) {
        g_screenMgr.m_s0F0C.Show(0x65, LobbyEventTextId(kind), 2);
        return;
    }
    g_screenMgr.m_s0F0C.Show(0x65, LobbyEventTextId(kind), 7);
}
