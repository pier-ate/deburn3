// The plainest of the online modes (CB3OnlineSingleRaceLogic): one race from the start line to the results.
// The base class shared with the other online modes is in onlinemode.cpp.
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
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/onlinemodeglobals.h"
#include "game/b3game.h"
#include "core/rdataconst.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/memoryblock.h"
#include "score/scoreprogress.h"
#include "core/conv.h"
#include "score/combo.h"
#include "cg1/netclock.h"
#include "core/maths.h"
#include "audio/soundmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "app/racetask.h"
#include "core/textbank.h"
#include "gamemodes/modetext.h"
#include "score/boostbar.h"
#include "audio/musicplayer.h"
#include "game/eventrequest.h"
#include "hud/hudplayer_min.h"
#include "gamemodes/memorymanagerxbox.h"
#include "frontend/frontendrequest.h"           // g_frontEndRequest
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "game/snapshotin.h"                    // g_snapshotIn (0x004D5144)
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000298d0
// Shared by the online race, road rage and co-op crash. The game may have another owner now: whoever waits as owner or as guest
// changes over. A status from anyone but the new owner is dropped.
void COnlineStateMode::OnGameOwnerChanged(int, int newOwner)
{
    switch (m_state) {
    case MODE_STATE_WAIT_INIT_HOST:
        m_state = MODE_STATE_WAIT_INIT_CLIENT;
        break;
    case MODE_STATE_WAIT_INIT_CLIENT:
        if (g_netSession.IsGameOwner())
            m_state = MODE_STATE_WAIT_INIT_HOST;
        break;
    }
    m_helloSent = false;
    if (newOwner != m_statusPlayer)
        m_statusArrived = false;
}

// FUNCTION: 0x00029920
bool CB3OnlineSingleRaceLogic::Prepare()
{
    m_state = MODE_STATE_LAUNCH;
    g_frameTimerMode = TIMERMODE_KEEP_TIME;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(CAMEVENT_INTRO, 0);
    m_crashNode[0] = 0;
    m_crashNode[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x00029970
// The mode's state machine (per frame): loads the track (LAUNCH), agrees with the other players on the start time
// (PREPARE_COUNTDOWN and the two WAIT_INIT states), waits for it (WAIT_COUNTDOWN), runs the race, and sends the result.
void CB3OnlineSingleRaceLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    switch (m_state) {
    case MODE_STATE_START:
        m_state = MODE_STATE_LAUNCH;
        return;
    case MODE_STATE_LAUNCH:
        g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
        if (UpdateLaunch(false, true))
            m_state = MODE_STATE_PREPARE_COUNTDOWN;
        return;
    case MODE_STATE_PREPARE_COUNTDOWN:
        m_waitStartTime = g_audioTime;
        g_netSession.UpdateHostKeepAlive(1);
        BeginCountdownSync();
        m_state = g_netSession.IsGameOwner() ? MODE_STATE_WAIT_INIT_HOST : MODE_STATE_WAIT_INIT_CLIENT;
        return;
    case MODE_STATE_WAIT_INIT_HOST:
        if (UpdateWaitInitCountdownHost(this))
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        return;
    case MODE_STATE_WAIT_INIT_CLIENT:
        if (UpdateWaitInitCountdownClient(this))
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        return;
    case MODE_STATE_WAIT_COUNTDOWN:
        UpdateWaitCountdown();
        return;
    case MODE_STATE_RACING:
        g_musicPlayer.SetModeOol(MUSICMODE_RACE);
        if (UpdateRacing()) {
            CStateMachine &playerFlow = g_playerFlows[0];
            playerFlow.Notify(CAMEVENT_OUTRO, 0);
            g_raceState.racerPool[0].progress.watching = true;
            ReturnToFrontEndIfNeeded();
            m_state = MODE_STATE_SEND_RESULTS;
        } else {
            QuitIfRequested();
        }
        return;
    case MODE_STATE_SEND_RESULTS:
        g_pads[g_padOfPlayer1].menu.rep[kMenuAccept].held = 0;
        if (UpdateSendResults()) {
            g_keptFinishedScore = g_localFinishedScore;
            m_state = MODE_STATE_DONE;
        }
        return;
    }
}

// FUNCTION: 0x00029ae0
void COnlineRaceMode::Release()
{
    m_state = 0;
    g_frameTimerMode = TIMERMODE_CATCH_UP;
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    Construct();
}
#include "fx/fxtypes.h"                 // MultiplierKind / g_crashScore
#include "game/savegame.h"              // g_profile, ApplyProfile
