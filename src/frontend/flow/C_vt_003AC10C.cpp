// C_vt_003AC10C: the game's source file of row 129 of config/xcu/header_profiles.csv. Part of flow_003.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/inobject.h"
#include "frontend/flow.h"
#include "frontend/screens_026.h"
#include "frontend/flowscreens.h"
#include "frontend/loadscreen.h"        // g_frontEndRequest (p3x: its bytes were 14 globals here)
#include "frontend/online/screens_C_vt_003ABECC.h"      // g_calculatedData
#include "game/eventrequest.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "frontend/C_vt_003AB4C0.h"
#include "vehicle/netsnapshot.h"
#include <string.h>

// FUNCTION: 0x00064500
// Picks the next menu-flow state from the request flags.
__declspec(noinline) void FlowPickNext()
{
    if (g_frontEndRequest.m_inSeries) {
        g_menuFlow.SetState(kState_260, 0);
    } else if (g_frontEndRequest.m_online) {
        g_menuFlow.SetState(kState_630, 0);
    } else if (!g_frontEndRequest.m_twoPlayers && !g_frontEndRequest.m_teams && !g_frontEndRequest.m_crashParty) {
        g_menuFlow.SetState(kState_260, 0);
    } else {
        g_menuFlow.SetState(kState_100, 0x3D);
    }
}

// The load-confirm flow state's check byte and the screen state at g_screenMgr+0x3174+4.
#define g_fe_4D423D IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D (g_game+0x2D09D)
extern CStateMachine g_saveFlowMaster;  // 0x003F9A30 (vtable 0x3AAE00)
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern const unsigned short kFeBlankText[];             // 0x0038E8A8 (screens/C_vt_003ABE4C.cpp)
static const CgsID kFlowSaveIdle   = 0x93CB4D00AA95607Fui64;    // g_saveFlow
static const CgsID kFlowMasterIdle = 0x93D12267889D607Fui64;    // g_saveFlowMaster
#define g_flowSaveScr g_screenMgr.m_s3174
#define g_flowSaveScrState (*(int *)((char *)&g_flowSaveScr + 4))   // 0x0055C508

// An empty helper called from the inner switches' empty cases (likely a trace call compiled out in retail):
// without a call there the compiler folds `switch (g_flowSaveScrState)` away, the game keeps its `sub eax,2`
// tests and the `dec eax` of cases 3 and 4 (esc413, h19c, 0x64580).
static void FlowSaveNop()
{
}

// The shared tail of results 0x31/0x32: sets state 3, tears down the message/help widgets and opens both save flows.
static __forceinline void OpenSaveFlows()
{
    g_flowSaveScrState = 3;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    if (g_widgetMgr.m_w0D08.m_active)
        g_widgetMgr.m_w0D08.Release();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = kFeBlankText;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
    g_saveFlow.SetState(kFlowSaveIdle, 0);
    g_saveFlowMaster.SetState(kFlowMasterIdle, 0);
}

// FUNCTION: 0x00064580 ?OnMessage@C_vt_003AC10C@@UAEXHHHH@Z
// Matching (h19c 19 -> 0): the three inner state switches have a case 4 like their case 3 (compiled out): two such cases
// keep the first `je` and one `dec eax`, one case alone folds both.
// History: h1l 85 -> 19: results 0x31 and 0x32 leave through `break`, not `return` (0x31's tails become the kept copy, 0x32 jumps back). Left: result 0x30 loses its `je` to the common exit and the case-3 `dec eax`: the game's case 3 holds something the compiler removes only after the branches are laid out (a real store there keeps both: 20). No change: a dead load, an if or a loop or a nested switch over FlowSaveNop, a self store, a parameter store, `__asm {}`, a default arm, either case order, if chains (51). SUPERSEDED history: all instructions match but block layout: the game keeps the first copies of the shared FlowPickNext() call (right after the case-2 SetState arm; ENTER jumps back to it) and of the open-save-flows tail (inside case 0x31; 0x32 jumps into it), we merge both at the last copy; tried: noinline FlowPickNext, goto label pickNext, OpenSaveFlows written twice (needed for the esi=3 constant), goto open; esc413 183 -> 149: results 0x30/0x31/0x32 are `switch (g_flowSaveScrState)` with cases 2 and 3 (the game's `mov eax,[g]; sub eax,2; jne` and the leftover case-3 `dec eax` that 0x31/0x32 cross-jump into), the empty cases calling FlowSaveNop() so the switch survives (173 without it); left: 0x30's `je` to the common exit and its `dec eax` (ours folds both), and the first-copy placement of FlowPickNext and of the 0x31 tails; esc511 149 -> 85: the ENTER arm as an if / else if / else chain puts FlowPickNext at the game's first copy; left: 0x32's `g_flowSaveScrState = 0x10` and OpenSaveFlows tails are kept in 0x32 and 0x31 jumps forward to them (the game keeps 0x31's, 0x32 jumps back); tried for that: both dev tests as if/else chains with no return (either polarity), no change; esc623: only 0x32 as `if (dev == 0 || dev == 0xD) OpenSaveFlows(); else state = 0x10;` (the game's 0x32 shape), identical build)
// The load-confirm flow state (g_menuFlow+0x4D8): forwards screen results to the screen at
// g_screenMgr+0x3174 and, when the memory unit check passes, opens the save flows.
void C_vt_003AC10C::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            if (g_fe_4D423D) {
                g_menuFlow.SetState(kState_368, 0);
                return;
            }
            FlowPickNext();
            return;
        case 0x31:
            switch (g_flowSaveScrState) {
            case 2: {
                int dev = g_saveDevice.m_state;
                if (dev != 0 && dev != 0xD) {
                    g_flowSaveScrState = 0x10;
                    break;
                }
                OpenSaveFlows();
                break;
            }
            case 3:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            break;          // not `return`: the copy of the 0x31 / 0x32 tails the game keeps is this one (h1l)
        case 0x30:
            switch (g_flowSaveScrState) {
            case 2:
                return;
            case 3:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            return;
        case 0x2E:
            g_flowSaveScr.Func_70400(0x2E);
            return;
        case 0x32:
            switch (g_flowSaveScrState) {
            case 2: {
                int dev = g_saveDevice.m_state;
                if (dev != 0 && dev != 0xD) {
                    g_flowSaveScrState = 0x10;
                    break;
                }
                OpenSaveFlows();
                break;
            }
            case 3:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            break;
        case 0x35:
            g_flowSaveScr.Func_70400(0x35);
            return;
        case 0x34:
            g_flowSaveScr.Func_70400(0x34);
            return;
        case 0x36:
            g_flowSaveScr.Func_70400(0x36);
            return;
        case 0x37:
            g_flowSaveScr.Func_70400(0x37);
            return;
        case 0x38:
            g_flowSaveScr.Func_70400(0x38);
            return;
        case 0x39:
            g_flowSaveScr.Func_70400(0x39);
            return;
        case 0x3C:
            g_flowSaveScr.Func_70400(0x3C);
            return;
        case 0x3B:
            g_flowSaveScr.Func_70400(0x3B);
            return;
        case 0x2F:
            g_flowSaveScr.Func_70400(0x2F);
            return;
        case 0x3A:
            g_flowSaveScr.Func_70400(0x3A);
            return;
        }
        return;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        return;

    case STATEMSG_ENTER:
        // esc511: one if / else if / else chain with no returns in the arms: its FlowPickNext() copy
        // cross-jumps back into case 2's (the game's first copy); `goto pickNext` or an arm with its
        // own `return` placed the shared copy here (149 -> 85)
        if (!g_frontEndRequest.m_countsForProfile && !g_frontEndRequest.m_newRecord)
            FlowPickNext();
        else if (g_gameMode == 4)
            g_menuFlow.SetState(kState_0C0, 0);
        else
            g_flowSaveScr.Activate();
        return;
    }
}
#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "frontend/p23_fe.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "frontend/p23_fe.h"
#include "frontend/widgetmgr.h"
