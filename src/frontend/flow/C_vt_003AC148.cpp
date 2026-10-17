// Menu-flow state C_vt_003AC148 (g_menuFlow+0x30) (config/tu_split.csv tu 131, 0x67420-0x67760,
// .CRT$XCU segment 124: headers H1 H2 H3 H5 H4 H6 H7). Not yet decompiled: 0x674A0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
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
        if (g_race.feLocalPlayer != -1 && g_race.fe2E1E4 == -1)
            g_menuFlow.SetState(kState_090, 0);
        break;

    case STATEMSG_ENTER:
        subState = 0;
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

// FUNCTION: 0x000674a0 (NONMATCHING frame/alignment: the game has an and esp,-8 frame (push ecx, ebx saved; callees 0x828F0/0x82FC0 hold aligned objects) and our build has no frame; the self/code convention and the stand-ins for 0x828F0/0x82FC0/0x26C20 are not yet shaped; tried: one build only (switch layout and case bodies line up)
// Result of the options dialog (code = the button / message id).
void FlowOptionsResult(C_vt_003AC148 *self, int code)
{
    switch (code) {
    case 6:
        g_race.input.SetRumbleEnabled(false);
        *((bool *)&g_race + 0x7BE8) = false;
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
        if (g_race.mode == 5) {
            g_raceMusicId = 0x94413E09C8514CA1ui64;
            g_race.thing = &g_feLoader;
            g_race.state = 6;
        } else
            g_raceMusicId = 0x94413E09C8514CA1ui64;
        break;

    case 65:
        if (g_session && *(CGameMode **)((char *)g_session + 0x1B8)) {
            if ((*(CGameMode **)((char *)g_session + 0x1B8))->V36() == 6)
                ((C_vt_003A9170 *)*(CGameMode **)((char *)g_session + 0x1B8))->Func_26C20();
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
    }
}
