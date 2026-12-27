// Menu-flow state of the connection to Xbox Live and the lobby (CB3OnlineOpenConnectionState, g_menuFlow+0x610). +0x18 is the
// sub-state; each has its own handler for the screens' results.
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

static inline SFlowState17C *View(CB3OnlineOpenConnectionState *s)
{
    return static_cast<SFlowState17C *>(static_cast<CState *>(s));
}

// 0xFE760: the text id for an event of the lobby link.
int LobbyEventTextId(int kind);
void FlowState17C_ShowEventPrompt(CB3OnlineOpenConnectionState *state);

// FUNCTION: 0x0006ec60
// Result handler of sub-state 0.
void __stdcall FlowState17C_6EC60(int result, CB3OnlineOpenConnectionState *state)
{
    CONV_STACK(state);      // ONLY-MATCHING
    switch (result) {
    case 0x14:
        FlowState17C_ShowEventPrompt(state);
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case 1:
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
        break;
    }
}
void FlowState17C_ShowEventPrompt(CB3OnlineOpenConnectionState *state);

// FUNCTION: 0x0006ecc0
// Result handler of sub-state 1.
void FlowState17C_6ECC0(int result, CB3OnlineOpenConnectionState *state)
{
    switch (result) {
    case 1:
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
        break;
    case 3:
        g_xnetLink.CXNetLink::Disconnect();     // must be qualified, here and below: a direct call, not one through the vtable
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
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
// Result handler of sub-state 2, the event prompt.
void ConnectEventPromptResult(int result)
{
    switch (result) {
    case 3:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        g_xnetLink.CXNetLink::Disconnect();
        break;
    case 1:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        MATCH_VOLATILE int *kind = &g_xnetLink.m_18;   // ONLY-MATCHING: volatile
        if (*kind == 4 || *kind == 3 || *kind == 5) {
            reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                  // 0x4D5378
            reinterpret_cast<char *>(&g_netSession)[0x30DCB] = 1;            // 0x5A374B
        }
        g_xnetLink.CXNetLink::Disconnect();
        break;
    }
}

// FUNCTION: 0x0006ee00 ?OnMessage@CB3OnlineOpenConnectionState@@
// Message handler: msg 3 -> state 630; msg 5 -> per-sub-state result handler (result in a).
void CB3OnlineOpenConnectionState::OnMessage(int msg, int context, int a, int b)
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
            ConnectEventPromptResult(a);
            break;
        case 3:
            return;     // this case must stay, with `return`
        }
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
        break;
    }
}

// FUNCTION: 0x0006ee90
// Sub-state 2: shows the lobby event prompt (a retry prompt for the link-state events 3..5).
void FlowState17C_ShowEventPrompt(CB3OnlineOpenConnectionState *state)
{
    View(state)->m_mode = 2;
    int kind = g_xnetLink.m_18;
    if (kind != 4 && kind != 3 && kind != 5) {
        g_screenMgr.m_error.Show(0x65, LobbyEventTextId(kind), 2);
        return;
    }
    g_screenMgr.m_error.Show(0x65, LobbyEventTextId(kind), 7);
}
