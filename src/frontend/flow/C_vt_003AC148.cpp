// Menu-flow state C_vt_003AC148 (g_menuFlow+0x30) (config/tu_split.csv tu 131, 0x67420-0x67760,
// .CRT$XCU segment 124: headers H1 H2 H3 H5 H4 H6 H7). Not yet decompiled: 0x674A0.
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
#include "game/racers.h"
#include "audio/soundmgr.h"
#include "input/options.h"
#include "game/savegame.h"
#include "game/input.h"
#include "game/raceobj.h"
#include "frontend/loadscreen.h"
#include "frontend/online/onlinefe.h"
#include "frontend/screenmgr.h"
#include "gamemodes/modes007.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "vehicle/netsnapshot.h"

// 0x674A0: the dialog's result handler; self=EAX, code=ECX.
void FlowOptionsResult(C_vt_003AC148 *self, int code);

// FUNCTION: 0x00067420
// (esc311: matches again once 0x674A0's CVec2 sits in a call-free forceinline helper: a CVec2 in
// 0x674A0's own body re-homed the shared callees' register params - SetState's EDI arg, FindState's
// EBX this - on the stack, and this function then tail-jumped into SetState.)
// Sub-state at +0x58: 0 = waiting for the options dialog's result, 1 = result handled through slot 1.
void C_vt_003AC148::OnMessage(int msg, int a, int b, int c)
{
    int &subState = *(int *)((char *)this + 0x58);
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (subState) {
        case 1:
            Slot1(msg, a, b, c);
            break;
        case 0:
            FlowOptionsResult(this, b);
            break;
        }
        break;

    case STATEMSG_UPDATE:
        if (g_game.feLocalPlayer != -1 && g_game.fe2E1E4 == -1)
            g_menuFlow.SetState(kState_090, 0);
        break;

    case STATEMSG_ENTER:
        subState = 0;
        break;
    }
}

static __forceinline void FlowAlignObj() { CONV_ALIGN_OBJ(); }

// FUNCTION: 0x000674a0
// esc515 15 -> MATCH: the driver's 0x82FC0 stand-in ends with a call to a noinline EDI-param callee (the game's
// `mov edi,0x5509AC; call 0xD3AF0`), so it writes EDI and takes this in EAX like the game.
// History (was NONMATCHING frame/alignment): the game has an and esp,-8 frame (push ecx, ebx saved; the switch dispatch runs after the pushes) and our build has no frame; CONV_ALIGN_OBJ() in a call-free forceinline helper (esc311: 204 -> 180; directly in the body it scored 196 but re-homed SetState/FindState's register params on the stack and cost 0x67420 its match) does not realign it; tried: CONV_ALIGN_NEED() at top (204), CONV_ALIGN_NEED() in each W arm (204, worse), ALIGN_NEED in driver stand-ins for 0x828F0/0x82FC0 (no change); suspect: provider count is 3 (self + 0x828F0 + 0x82FC0), needs a 4th W callee (0x146E0 SetState is ALIGNED in alignscan, not tested as W); best score 196; esc513: frame back, 15, see below)
// esc504: the driver's 0x828F0 stand-in now takes this in EBX as the game (two locals across its calls take ESI/EDI):
// 174 -> 145. Tried: CONV_ALIGN_OBJ() in the body with the two SetState calls through a forceinline wrapper (172:
// still no `and esp,-8`, and 0x828F0's EBX this re-homed again). Left: the frame, and g_raceMusicId's two halves
// stored high first (game low first).
// esc513 145 -> 15: the frame came from the driver's 0x828F0 stand-in using W4A_NEEDS_ALIGNED() (escaping CVec2 + shared
// aligned leaf) instead of ALIGN_NEED(); FlowAlignObj() is still needed (without it 145: two W are enough, self + 0x828F0).
// Then the case 76/77 arms before case 65 (the game's block order) and one g_raceMusicId store before the mode test
// (low half first). Left: 0x82FC0's stand-in takes this in ESI where the game passes EAX (its own frame copies it to EDI).
// Result of the options dialog (code = the button / message id).
void FlowOptionsResult(C_vt_003AC148 *self, int code)
{
    FlowAlignObj();
    switch (code) {
    case 6:
        g_game.input.SetRumbleEnabled(false);
        *((bool *)&g_game + 0x7BE8) = false;
        *((bool *)&g_raceState + 0x1A09) = true;
        *((char *)&g_soundMgr + 0x6B4D) = 0;
        break;

    case 9:
        g_raceState.racerPool[0].Retire(3);
        g_menuFlow.SetState(kState_178, 0);
        break;

    case 11:
        g_menuFlow.m_state630.m_82 = false;
        g_frontEndRequest.Func_61E40();
        g_menuFlow.SetState(0x94413FA737AAA797ui64, 0);
        g_raceMusicId = 0x94413E09C8514CA1ui64;
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        break;

    case 76:
        *(int *)((char *)self + 0x58) = 1;
        *(SGameOptions *)((char *)self + 0x18) = g_options;
        g_screenMgr.m_s185C.Func_828F0(true);
        break;

    case 77:
        *(int *)((char *)self + 0x58) = 1;
        *(SGameOptions *)((char *)self + 0x18) = g_options;
        g_screenMgr.m_s22C0.Func_82FC0(true);
        break;

    case 64:    // the crash results' fade code (0x72D92); the byte table 0x67620[64 - 6] = 3 (65 was a draft slip the
                // harness can't see: the index table is data after the function; the PC port froze after Crash totals)
        if (g_session && *(CB3GameMode **)((char *)g_session + 0x1B8)) {
            if ((*(CB3GameMode **)((char *)g_session + 0x1B8))->V36() == 6)
                ((C_vt_003A9170 *)*(CB3GameMode **)((char *)g_session + 0x1B8))->Func_26C20();
        }
        break;
    }
}

// FUNCTION: 0x00067670
void C_vt_003AC148::Slot1(int msg, int a, int b, int c)
{
    int &subState = *(int *)((char *)this + 0x58);
    switch (b) {
    case 1:
        subState = 0;
        g_screenMgr.m_s0054.Activate(true, false);
        break;

    case 6:
        subState = 0;
        *((bool *)&g_raceState + 0x1A09) = true;
        *((char *)&g_soundMgr + 0x6B4D) = 0;
        break;

    case 3:
        subState = 0;
        g_screenMgr.m_s0054.Activate(true, false);
        // fall through
    case 0x4A:
        g_options = *(SGameOptions *)((char *)this + 0x18);
        // fall through
    case 0x4B:
        ((CGameOptions *)&g_options)->ApplySound();
        break;
    }
}
