// Menu-flow state while an event is being played (CB3GameState, g_menuFlow+0x30).
// Offline a paused event goes on to CB3PauseState (pause.cpp), which handles the pause menu. An online event cannot stop:
// COnlineGameModeLogic opens the pause menu while the cars drive on, and its results and those of the option screens behind it
// come here. The crash results (screens/resulttally.cpp) send theirs here too.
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
#include "game/b3game.h"
#include "frontend/raceresults.h"
#include "frontend/online/onlinefe.h"
#include "frontend/screenmgr.h"
#include "gamemodes/offlinemodes.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "vehicle/snapshotbuffer.h"

// 0x674A0: the pause menu's result handler.
void FlowPauseMenuResult(CB3GameState *self, int code);

// FUNCTION: 0x00067420
// Offline: on to the pause menu when a player has paused (pausedBy) and nobody has asked to go on (resumeRequest). The results
// are those of the online pause menu and its option screens, and of the crash results.
void CB3GameState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (m_mode) {
        case MODE_OPTIONS:
            OnOptionsResult(msg, a, b, c);
            break;
        case MODE_PAUSE_MENU:
            FlowPauseMenuResult(this, b);
            break;
        }
        break;

    case STATEMSG_UPDATE:
        if (g_game.pausedBy != -1 && g_game.resumeRequest == -1)
            g_menuFlow.SetState(kMenuStatePause, 0);
        break;

    case STATEMSG_ENTER:
        m_mode = MODE_PAUSE_MENU;
        break;
    }
}

// ONLY-MATCHING: 8-aligns the caller's stack. Must stay a helper.
static __forceinline void FlowAlignObj() { CONV_ALIGN_OBJ(); }

// FUNCTION: 0x000674a0
// A result of the pause menu in an online event: go on, retire (then on to the results), leave the event for the
// front-end, or the sound and controller options. The cases must stay in this order.
// SetRumblePaused(true) is what stops the motors, so `false` lets them run again.
void FlowPauseMenuResult(CB3GameState *self, int code)
{
    FlowAlignObj();
    switch (code) {
    case CFrontEndShared::RESULT_RESUME:
        g_game.input.SetRumblePaused(false);
        g_game.input.rumbleOff = false;
        g_raceState.racerPool[0].progress.controlsOn = 1;
        g_soundMgr.m_quiet = 0;
        break;

    case CFrontEndShared::RESULT_RETIRE:
        g_raceState.racerPool[0].Retire(FINISH_RETIRED);
        g_menuFlow.SetState(kMenuStateOnlineEndOfRace, 0);
        break;

    case CFrontEndShared::RESULT_QUIT_EVENT:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        g_frontEndRequest.CacheSessionFlags();
        g_menuFlow.SetState(kMenuStateLoading, 0);
        g_initialMenuState = kMenuStateAutoSave;
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        break;

    case CFrontEndShared::RESULT_SOUND_OPTIONS:
        self->m_mode = CB3GameState::MODE_OPTIONS;
        *(SGameOptions *)self->m_oldOptions = g_options;
        g_screenMgr.m_myBurnoutSettingsAudio.Prepare(true);
        break;

    case CFrontEndShared::RESULT_PAD_OPTIONS:
        self->m_mode = CB3GameState::MODE_OPTIONS;
        *(SGameOptions *)self->m_oldOptions = g_options;
        g_screenMgr.m_myBurnoutSettingsController.Prepare(true);
        break;

    case CFrontEndShared::RESULT_TALLY_DONE:    // from the crash results (0x72D92); the game's byte table 0x67620 has it too
        if (g_game.current && g_game.current->mode) {
            if (g_game.current->mode->GetOfflineGameModeType() == OFFLINETYPE_CRASH)
                ((CB3OfflineSingleCrashLogic *)g_game.current->mode)->EndEvent();
        }
        break;
    }
}

// FUNCTION: 0x00067670
// A result of an option screen: keep the change or take it back (both return to the pause menu), or go on with the event; the
// two others leave the screen open and only bring the sound in line with the old or the new options.
void CB3GameState::OnOptionsResult(int msg, int a, int b, int c)
{
    switch (b) {
    case CFrontEndShared::RESULT_DONE:
        m_mode = MODE_PAUSE_MENU;
        g_screenMgr.m_pause.Activate(true, false);
        break;

    case CFrontEndShared::RESULT_RESUME:
        m_mode = MODE_PAUSE_MENU;
        g_raceState.racerPool[0].progress.controlsOn = 1;
        g_soundMgr.m_quiet = 0;
        break;

    case CFrontEndShared::RESULT_BACK:
        m_mode = MODE_PAUSE_MENU;
        g_screenMgr.m_pause.Activate(true, false);
        // fall through
    case CFrontEndShared::RESULT_OPTIONS_UNDONE:
        g_options = *(SGameOptions *)m_oldOptions;
        // fall through
    case CFrontEndShared::RESULT_OPTIONS_CHANGED:
        ((CGameOptions *)&g_options)->ApplySound();
        break;
    }
}
