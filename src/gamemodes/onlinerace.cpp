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
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include "core/rdataconst.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/locks.h"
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
#include "gamemodes/memorytable.h"
#include "frontend/frontendrequest.h"           // g_frontEndRequest
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "game/snapshotin.h"                    // g_snapshotIn (0x004D5144)
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000298d0
// Shared by 0x3A9528, 0x3A9EA0 and 0x3AA240. The game may have another owner now: whoever waits as owner (state 3) or as guest
// (state 4) changes over. A different selection clears the mark.
void CModeCRun::OnGameOwnerChanged(int, int selected)
{
    switch (m_state) {
    case 3:
        m_state = 4;
        break;
    case 4:
        if (g_netSession.IsGameOwner())
            m_state = 3;
        break;
    }
    m_helloSent = false;
    if (selected != m_statusPlayer)
        m_statusArrived = false;
}

// FUNCTION: 0x00029920
bool CB3OnlineSingleRaceLogic::Prepare()
{
    m_state = 1;
    g_frameTimerMode = 2;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_numCrashes[0] = 0;
    m_numCrashes[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x00029970
// Per-frame state machine of the online lobby/race mode: starts music, syncs the net clock,
// waits in the lobby, runs the race, then returns to the front end.
void CB3OnlineSingleRaceLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    switch (m_state) {
    case MODE_STATE_START:
        m_state = MODE_STATE_MUSIC_UP;
        return;
    case MODE_STATE_MUSIC_UP:
        g_musicPlayer.SetModeOol(4);
        if (UpdateLaunch(false, true))
            m_state = MODE_STATE_NET_CLOCK;
        return;
    case MODE_STATE_NET_CLOCK:
        m_waitStartTime = g_audioTime;
        g_netSession.UpdateHostKeepAlive(1);
        BeginCountdownSync();
        m_state = g_netSession.IsGameOwner() ? MODE_STATE_SYNC_OWNER : MODE_STATE_SYNC_GUEST;
        return;
    case MODE_STATE_SYNC_OWNER:
        if (UpdateWaitInitCountdownHost(this))
            m_state = MODE_STATE_LOBBY_IDLE;
        return;
    case MODE_STATE_SYNC_GUEST:
        if (UpdateWaitInitCountdownClient(this))
            m_state = MODE_STATE_LOBBY_IDLE;
        return;
    case MODE_STATE_LOBBY_IDLE:
        UpdateWaitCountdown();
        return;
    case MODE_STATE_RACING:
        g_musicPlayer.SetModeOol(5);
        if (UpdateRacing()) {
            CStateMachine &playerFlow = g_playerFlows[0];
            playerFlow.Notify(0x12, 0);
            *((char *)&g_raceState.racerPool[0] + 0x27D9) = 1;
            ReturnToFrontEndIfNeeded();
            m_state = MODE_STATE_FRONT_END_READY;
        } else {
            QuitIfRequested();
        }
        return;
    case MODE_STATE_FRONT_END_READY:
        *(short *)&g_onlinePlayers[g_onlineActivePlayer].m_pad00[0x42] = 0;
        if (UpdateSendResults()) {
            g_keptFinishedScore = g_localFinishedScore;
            m_state = MODE_STATE_DONE;
        }
        return;
    }
}

// FUNCTION: 0x00029ae0
void CModeCStated::Release()
{
    m_state = 0;
    g_frameTimerMode = 1;
    g_raceClockHeld = false;
    if (!g_racePaused && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    Construct();
}
#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile
