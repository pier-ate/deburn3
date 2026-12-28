// Menu-flow state of the pause menu (CB3PauseState).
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
#include "game/b3game.h"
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

// FUNCTION: 0x0006b5b0 ?OnMessage@CB3PauseState@@UAEXHHHH@Z
// ENTER opens the pause menu (without its slide-in when coming from the options or the cheats); RESULT handles its
// choices: 6 go on, 7 start again, 8 start the stage of the series again, 11 leave for the front-end, 0x4C and
// 0x4D the option screens.
void CB3PauseState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 6:
            g_menuFlow.SetState(kMenuStateGame, 0);
            break;
        case 8:
            if ((void *)g_game.current->owner == (void *)&g_game.series
                && ((CB3ChampionshipChallenge *)&g_game.series)->m_info->kind == 2) {
                ((CB3ChampionshipChallenge *)&g_game.series)->LoadStage(g_game.series.stage);
                break;
            }
            // fall through
        case 7: {
            CTask *task = g_game.current ? g_game.current->owner : 0;
            if (task) {
                task->OnChallengeRestart();
                break;
            }
            g_game.state = GAMESTATE_START_STAGE;
            g_replayRunning = false;
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        }
        case 11:
            g_frontEndRequest.CacheSessionFlags();
            g_menuFlow.SetState(kMenuStateLoading, 0);
            g_initialMenuState = kMenuStateAutoSave;
            g_game.LeaveFor(&g_frontEnd);
            if (g_game.IsCrashMode())
                g_graphicsManager.m_hudOn = 1;
            break;
        case 0x4C:
            g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, 1);
            return;
        case 0x4D:
            g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, 3);
            return;
        }
        if (g_game.pausedBy >= 0)
            g_game.resumeRequest = g_game.pausedBy;
        break;

    case FLOW_MSG_ENTER: {
        bool instant = true;
        if (b == (int)&g_menuFlow.m_myBurnoutSettingsDetail || b == (int)&g_menuFlow.m_inGameCheat)
            instant = false;
        g_screenMgr.m_pause.Activate(false, instant);
        break;
    }
    }
}
