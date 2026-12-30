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
#include "frontend/raceresults.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "track/series.h"
#include "vehicle/snapshotbuffer.h"
#include "render/graphicsmgr.h"
#include "frontend/crasheventpick.h"
#include "frontend/randomunlock.h"
#include "frontend/menuflow.h"
#include "frontend/toursetup.h"

// FUNCTION: 0x0006b5b0 ?OnMessage@CB3PauseState@@UAEXHHHH@Z
// Entering opens the pause menu (without its slide-in when coming from the options or the cheats). Its choices: go on, start
// the event or the stage of a series again, leave for the front-end, or an option screen.
void CB3PauseState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_RESUME:
            g_menuFlow.SetState(kMenuStateGame, 0);
            break;
        case CFrontEndShared::RESULT_RESTART_STAGE:
            if ((void *)g_game.current->owner == (void *)&g_game.series
                && ((CB3ChampionshipChallenge *)&g_game.series)->m_info->kind == CHALLENGEKIND_SERIES) {
                ((CB3ChampionshipChallenge *)&g_game.series)->LoadStage(g_game.series.stage);
                break;
            }
            // fall through
        case CFrontEndShared::RESULT_RESTART: {
            CChallenge *task = g_game.current ? g_game.current->owner : 0;
            if (task) {
                task->OnChallengeRestart();
                break;
            }
            g_game.state = GAMESTATE_START_STAGE;
            g_replayRunning = false;
            g_menuFlow.SetState(kMenuStateLoading, 0);
            break;
        }
        case CFrontEndShared::RESULT_QUIT_EVENT:
            g_frontEndRequest.CacheSessionFlags();
            g_menuFlow.SetState(kMenuStateLoading, 0);
            g_initialMenuState = kMenuStateAutoSave;
            g_game.LeaveFor(&g_frontEnd);
            if (g_game.IsCrashMode())
                g_graphicsManager.m_hudOn = 1;
            break;
        case CFrontEndShared::RESULT_SOUND_OPTIONS:
            g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, CB3MyBurnoutSettingsDetailState::SCREEN_AUDIO);
            return;
        case CFrontEndShared::RESULT_PAD_OPTIONS:
            g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, CB3MyBurnoutSettingsDetailState::SCREEN_CONTROLLERS);
            return;
        }
        if (g_game.pausedBy >= 0)
            g_game.resumeRequest = g_game.pausedBy;
        break;

    case FLOW_MSG_ENTER: {
        bool slideIn = true;
        if (b == (int)&g_menuFlow.m_myBurnoutSettingsDetail || b == (int)&g_menuFlow.m_inGameCheat)
            slideIn = false;
        g_screenMgr.m_pause.Activate(false, slideIn);
        break;
    }
    }
}
