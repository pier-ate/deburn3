// C_vt_003AC118: the game's source file of row 166 of config/xcu/header_profiles.csv. Part of flow_014.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "frontend/menuflow.h"
#include "frontend/toursetup.h"

// FUNCTION: 0x0006b5b0 ?OnMessage@C_vt_003AC118@@UAEXHHHH@Z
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
            if (*(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series
                && ((CSeries *)&g_game.series)->m_info->kind == 2) {
                ((CSeries *)&g_game.series)->LoadStage(g_game.series.stage);
                break;
            }
            // fall through
        case 7: {
            CTask *task = g_session ? *(CTask **)((char *)g_session + 0x1BC) : 0;
            if (task) {
                task->Slot6();
                break;
            }
            g_game.state = 7;
            g_raceOver = false;
            g_menuFlow.SetState(kState_018, 0);
            break;
        }
        case 11:
            g_frontEndRequest.Func_61E40();
            g_menuFlow.SetState(kState_018, 0);
            g_raceMusicId = 0x94413E09C8514CA1ui64;
            g_game.Set2f0(&g_frontEnd);
            if (g_game.IsShowingReplay())
                *((char *)&g_graphicsManager + 0x63) = 1;
            break;
        case 0x4C:
            g_menuFlow.SetState(kState_400, 1);
            return;
        case 0x4D:
            g_menuFlow.SetState(kState_400, 3);
            return;
        }
        if (g_game.feLocalPlayer >= 0)
            g_game.fe2E1E4 = g_game.feLocalPlayer;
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
