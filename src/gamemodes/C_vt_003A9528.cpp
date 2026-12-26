// C_vt_003A9528: the game's source file of row 49 of config/xcu/header_profiles.csv. Part of gamemodes_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
// online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
// gamemodes_009 (0x3A9280), gamemodes_011 (0x3A9EA0).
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
#include "net/sessionhost.h"         // IsSessionHost (esc41)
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
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "app/racetask.h"
#include "core/textbank.h"
#include "gamemodes/modetext.h"
#include "score/boostbar.h"
#include "audio/musicplayer.h"
#include "game/eventrequest.h"
#include "hud/hudplayer_min.h"
#include "gamemodes/statustable_aae48.h"
#include "frontend/frontendrequest.h"           // g_frontEndRequest
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "game/snapshotin.h"                    // k2x: g_snapshotIn (0x004D5144, was two globals)
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000298d0
// Shared by 0x3A9528, 0x3A9EA0 and 0x3AA240 (ICF): slots 3 and 4 trade places while the session
// owner flag allows it; a different selection clears the mark.
void CModeCStated::V32(int, int selected)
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
    m_51 = false;
    if (selected != m_selected)
        m_5c = false;
}

// FUNCTION: 0x00029920
bool C_vt_003A9528::V01()
{
    m_state = 1;
    g_race2E1F0 = 2;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_4c[0] = 0;
    m_4c[1] = 0;
    m_5c = false;
    m_5d = false;
    m_05 = true;
    m_selected = -1;
    return true;
}

// FUNCTION: 0x00029970
// Per-frame state machine of the online lobby/race mode: starts music, syncs the net clock,
// waits in the lobby, runs the race, then returns to the front end.
void C_vt_003A9528::V02()
{
    g_netSession.Func_FCE80(0);
    switch (m_state) {
    case MODE_STATE_START:
        m_state = MODE_STATE_MUSIC_UP;
        return;
    case MODE_STATE_MUSIC_UP:
        g_musicPlayer.SetModeOol(4);
        if (Func_2A060(false, true))
            m_state = MODE_STATE_NET_CLOCK;
        return;
    case MODE_STATE_NET_CLOCK:
        m_54 = g_audioTime;
        g_netSession.Func_FCE80(1);
        Func_2A160();
        m_state = g_netSession.IsGameOwner() ? MODE_STATE_SYNC_OWNER : MODE_STATE_SYNC_GUEST;
        return;
    case MODE_STATE_SYNC_OWNER:
        if (Func_2A180(this))
            m_state = MODE_STATE_LOBBY_IDLE;
        return;
    case MODE_STATE_SYNC_GUEST:
        if (Func_2A440(this))
            m_state = MODE_STATE_LOBBY_IDLE;
        return;
    case MODE_STATE_LOBBY_IDLE:
        Func_2A580();
        return;
    case MODE_STATE_RACING:
        g_musicPlayer.SetModeOol(5);
        if (Func_2A5D0()) {
            CStateMachine &playerFlow = g_playerFlows[0];
            playerFlow.Notify(0x12, 0);
            *((char *)&g_raceState.racerPool[0] + 0x27D9) = 1;
            ReturnToFrontEndIfNeeded();
            m_state = MODE_STATE_FRONT_END_READY;
        } else {
            Func_2B2B0();
        }
        return;
    case MODE_STATE_FRONT_END_READY:
        *(short *)&g_onlinePlayers[g_onlineActivePlayer].m_pad00[0x42] = 0;
        if (Func_2A720()) {
            g_block565064 = g_block73B8A0;
            m_state = MODE_STATE_DONE;
        }
        return;
    }
}

// FUNCTION: 0x00029ae0
void CModeCStated::V04()
{
    m_state = 0;
    g_race2E1F0 = 1;
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    V00();
}
#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile
