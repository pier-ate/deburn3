// Menu-flow state while an event is being played (CB3GameState, g_menuFlow+0x30): the pause menu's results and the
// option screens opened from it. The copy of the options from before a change is kept at +0x18.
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
#include "gamemodes/offlinemodes.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "vehicle/netsnapshot.h"

// 0x674A0: the pause menu's result handler.
void FlowOptionsResult(CB3GameState *self, int code);

// FUNCTION: 0x00067420
// Sub-state at +0x58: 0 = the pause menu's results, 1 = those of an option screen (OnOptionsResult).
void CB3GameState::OnMessage(int msg, int a, int b, int c)
{
    int &subState = *(int *)((char *)this + 0x58);
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (subState) {
        case 1:
            OnOptionsResult(msg, a, b, c);
            break;
        case 0:
            FlowOptionsResult(this, b);
            break;
        }
        break;

    case STATEMSG_UPDATE:
        if (g_game.pausedBy != -1 && g_game.resumeRequest == -1)
            g_menuFlow.SetState(kMenuStatePause, 0);
        break;

    case STATEMSG_ENTER:
        subState = 0;
        break;
    }
}

// ONLY-MATCHING: 8-aligns the caller's stack. Must stay a helper.
static __forceinline void FlowAlignObj() { CONV_ALIGN_OBJ(); }

// FUNCTION: 0x000674a0
// A result of the pause menu: 6 go on (also after the player retired), 9 retire (then on to the results), 11 leave the
// event for the front-end, 76 and 77 the sound and vibration options. The cases must stay in this order.
void FlowOptionsResult(CB3GameState *self, int code)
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
        g_menuFlow.SetState(kMenuStateOnlineEndOfRace, 0);
        break;

    case 11:
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        g_frontEndRequest.CacheSessionFlags();
        g_menuFlow.SetState(0x94413FA737AAA797ui64, 0);
        g_initialMenuState = 0x94413E09C8514CA1ui64;
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        break;

    case 76:
        *(int *)((char *)self + 0x58) = 1;
        *(SGameOptions *)((char *)self + 0x18) = g_options;
        g_screenMgr.m_myBurnoutSettingsAudio.Prepare(true);
        break;

    case 77:
        *(int *)((char *)self + 0x58) = 1;
        *(SGameOptions *)((char *)self + 0x18) = g_options;
        g_screenMgr.m_myBurnoutSettingsController.Prepare(true);
        break;

    case 64:    // the crash results' way out (0x72D92); 64 is right (the game's byte table 0x67620)
        if (g_session && *(CB3StageLogic **)((char *)g_session + 0x1B8)) {
            if ((*(CB3StageLogic **)((char *)g_session + 0x1B8))->GetOfflineGameModeType() == 6)
                ((CB3OfflineSingleCrashLogic *)*(CB3StageLogic **)((char *)g_session + 0x1B8))->EndEvent();
        }
        break;
    }
}

// FUNCTION: 0x00067670
// A result of an option screen: 1 keep the change, 3 take it back (both return to the pause menu), 6 go on with
// the event; 0x4A and 0x4B only bring the sound in line with the old or the new options.
void CB3GameState::OnOptionsResult(int msg, int a, int b, int c)
{
    int &subState = *(int *)((char *)this + 0x58);
    switch (b) {
    case 1:
        subState = 0;
        g_screenMgr.m_pause.Activate(true, false);
        break;

    case 6:
        subState = 0;
        *((bool *)&g_raceState + 0x1A09) = true;
        *((char *)&g_soundMgr + 0x6B4D) = 0;
        break;

    case 3:
        subState = 0;
        g_screenMgr.m_pause.Activate(true, false);
        // fall through
    case 0x4A:
        g_options = *(SGameOptions *)((char *)this + 0x18);
        // fall through
    case 0x4B:
        ((CGameOptions *)&g_options)->ApplySound();
        break;
    }
}
