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

// 0x674A0 (not decompiled): the dialog's result handler; self=EAX, code=ECX.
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
