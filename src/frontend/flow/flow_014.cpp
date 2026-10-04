// Menu-flow handlers of the TU config/tu_split.csv tu 158 (0x6B380-0x6B7A0, .CRT$XCU segment 151:
// headers H1 H2 H3 H5 H4 H6 H7). Only C_vt_003AC118::OnMessage (+0x90) is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/loadscreen.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "track/series.h"
#include "vehicle/netsnapshot.h"
#include "render/graphicsmgr.h"

// FUNCTION: 0x0006b5b0 (NONMATCHING only the call to CSeries::LoadStage 0x2D5B0 differs: the stand-in gets this in ECX, the original EDX (`mov edx,0x4d5210`); every other instruction matches; tried: stand-in shift-count ECX busy x3, ECX loaded first, stage-first orders)
// The front-end state shown while the race screens are up: ENTER opens the pause screen
// (without its slide-in when coming from state +0x400 or +0xA8) and RESULT handles the pause
// menu's choices (restart, quit to the lobby, ...).
void C_vt_003AC118::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 6:
            g_menuFlow.SetState(kState_030, 0);
            break;
        case 8:
            if (*(void **)((char *)g_session + 0x1BC) == (void *)&g_race.series
                && ((CSeries *)&g_race.series)->m_info->kind == 2) {
                ((CSeries *)&g_race.series)->LoadStage(g_race.series.stage);
                break;
            }
            // fall through
        case 7: {
            CTask *task = g_session ? *(CTask **)((char *)g_session + 0x1BC) : 0;
            if (task) {
                task->Slot6();
                break;
            }
            g_race.state = 7;
            g_raceOver = false;
            g_menuFlow.SetState(kState_018, 0);
            break;
        }
        case 11:
            g_frontEndRequest.Func_61E40();
            g_menuFlow.SetState(kState_018, 0);
            g_raceMusicId = 0x94413E09C8514CA1ui64;
            g_race.Set2f0(&g_feLoader);
            if (g_race.IsShowingReplay())
                *((char *)&g_graphicsManager + 0x63) = 1;
            break;
        case 0x4C:
            g_menuFlow.SetState(kState_400, 1);
            return;
        case 0x4D:
            g_menuFlow.SetState(kState_400, 3);
            return;
        }
        if (g_race.feLocalPlayer >= 0)
            g_race.fe2E1E4 = g_race.feLocalPlayer;
        break;

    case FLOW_MSG_ENTER: {
        bool instant = true;
        if (b == (int)&g_menuFlow + 0x400 || b == (int)&g_menuFlow + 0xA8)
            instant = false;
        g_screenMgr.m_s0054.Activate(false, instant);
        break;
    }
    }
}
