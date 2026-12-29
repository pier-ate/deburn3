// The mode in which a player drives alone against the clock (CB3OfflineBurningLapLogic), with a full-sized boost bar that fills three times as
// fast; also small functions that the other offline modes share.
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

const float krStartCountdown = 4.5f;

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
#include "core/inobject.h"
#include "gamemodes/offlinemodes.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "race/playerflow.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "world/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/playercars.h"
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
#include "app/racetask.h"
#include "world/eventmarkers.h"         // CEventHeader
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/b3aicar.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "core/conv.h"
#include <string.h>

// The file's own constants, in the game's order.
const float krBoostEarnScale = 3.0f;
const float krEventTimeLimit = 300.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants38(float r) { return r * krStartCountdown; }

// 0x003C84A8 the lap times in seconds for bronze, silver and gold. OnWorldPrepared
// overwrites all three with those of the event.
float g_lapMedalTimes[3] = { 100.0f, 80.0f, 70.0f };

// FUNCTION: 0x00024750 ?Construct@CB3OfflineBurningLapLogic@@UAEXXZ
void CB3OfflineBurningLapLogic::Construct()
{
    m_takedownCameras[0].player = 0;
    m_takedownCameras[1].player = 1;
    m_worldPrepared = false;
    m_finished = false;
    m_state = 0;
}

// FUNCTION: 0x00024770
bool CB3OfflineBurningLapLogic::Prepare()
{
    if (!ResetSlotsAndFlag())
        return false;
    m_finished = false;
    m_state = RACEMODE_START;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(CAMEVENT_INTRO, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(CAMEVENT_INTRO, 0);
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x000247c0 ?Release@CModeSlots@@UAEXXZ
void CModeSlots::Release() { m_finished = false; m_state = 0; m_worldPrepared = false; }

// FUNCTION: 0x000247d0
int CB3OfflineBurningLapLogic::GetTitleType()
{
    CChallenge *owner = g_game.current->owner;
    if (owner) {
        switch (owner->type) {
        case CHALLENGETYPE_SINGLE:
            return EVENTTITLE_TIME_ATTACK;
        case CHALLENGETYPE_SERIES:
            return EVENTTITLE_BURNING_LAP;
        }
    }
    return EVENTTITLE_TIME_ATTACK;
}

// FUNCTION: 0x00024800 ?OnIntroFinished@CModeSlots@@UAEXXZ
// Slot 7 (of all six modes that are not crash), called by their Update as soon as the world is ready: the event begins. The menus go
// to their state for the game, the cameras show the rolling start, and the race clock runs. (All six have HasRollingStart: the other arm
// never runs.)
void CModeSlots::OnIntroFinished()
{
    ChangeState(&g_menuFlow, kMenuStateGame, 0);
    if (HasRollingStart()) {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(CAMEVENT_ROLLING_START, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(CAMEVENT_ROLLING_START, 0);
    } else {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(CAMEVENT_IN_GAME, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(CAMEVENT_IN_GAME, 0);
        m_state = RACEMODE_RUN;
    }
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
}

// FUNCTION: 0x000248f0
bool CB3OfflineBurningLapLogic::StartReplay()
{
    ResetSlots();
    m_finished = false;
    m_state = RACEMODE_START;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(CAMEVENT_REPLAY, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(CAMEVENT_REPLAY, 0);
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00024940
void CB3OfflineBurningLapLogic::OnCrashStart(CCarEntity *car, const CRaceResult *result)
{
    HandleCrashStart(result, &car->m_racer->progress);
}

// The online race's and the online road rage's (slot 18 of 0x3A9528 and 0x3AA240), the same body once more; the linker folds the two.
void COnlineRaceMode::OnCrashStart(CCarEntity *car, const CRaceResult *result)
{
    HandleCrashStart(result, &car->m_racer->progress);
}

// FUNCTION: 0x00024960
void CModeSlots::OnPostCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (racer->progress.kind == RACERKIND_PLAYER) {
        int player = racer->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
    HandleCrashReset(&car->m_racer->progress);
}

// Small functions shared by several modes (classes: gamemodes/gamemode.h, offlinemodes.h)

// FUNCTION: 0x000249b0 ?OnPropHit@CB3StageLogic@@UAEXPAUCCarEntity@@@Z
void CB3StageLogic::OnPropHit(CCarEntity *) {}

// FUNCTION: 0x000249c0 ?OnRaceCarCollision@CB3OfflineBurningLapLogic@@UAE_NHPAUCCarEntity@@0M@Z
bool CB3OfflineBurningLapLogic::OnRaceCarCollision(int, CCarEntity *, CCarEntity *, float) { return false; }

// FUNCTION: 0x000249d0 ?OnRaceCarStartNewLap@CB3OfflineBurningLapLogic@@UAEXPAUCRacer@@@Z
// Outside a series there is no last lap, but the drive ends with the first lap that is finished after 1500 seconds.
void CB3OfflineBurningLapLogic::OnRaceCarStartNewLap(CRacer *)
{
    if (g_session && g_session->owner == (CChallenge *)&g_game.series)
        return;
    if (krEventTimeLimit > 1800.0f - g_worldTime) {
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (racer->progress.finishReason == FINISH_NONE)
                racer->Retire(FINISH_FINISHED);
        }
    }
}

// FUNCTION: 0x00024a40 ?OnWorldPrepared@CB3OfflineBurningLapLogic@@UAEXXZ
// Slot 27: the base reset, the event's three target times, and the level-3 boost bar for every local racer. The targets count only
// in a series; outside one the player may drive as many laps as they like (numLaps 0) on a circuit.
// The tables must stay indexed through bar.m_level, not the number 3.
void CB3OfflineBurningLapLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    g_lapMedalTimes[MEDAL_BRONZE] = g_currentEvent->m_medalLimits[CEventHeader::LIMIT_BRONZE];
    g_lapMedalTimes[MEDAL_SILVER] = g_currentEvent->m_medalLimits[CEventHeader::LIMIT_SILVER];
    g_lapMedalTimes[MEDAL_GOLD] = g_currentEvent->m_medalLimits[CEventHeader::LIMIT_GOLD];
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        CBoostBar &bar = racer->progress.boostBar;
        CStageBase *session = g_session;
        bar.m_level = 3;
        bar.m_size = g_boostBarSizes[bar.m_level];
        bar.m_rate = g_boostRate[bar.m_level];
        bar.m_multiplier = g_boostEarningMult[bar.m_level];
        bar.m_minFill = bar.m_rate * g_minBoostTime;
        if (session && session->owner == (CChallenge *)&g_game.series) {
            racer->progress.lapTimeTargets = g_lapMedalTimes;
        } else {
            racer->progress.lapTimeTargets = 0;
            if (!g_raceState.pointToPoint)
                racer->progress.numLaps = 0;
        }
    }
}

// FUNCTION: 0x00024b20
bool CB3OfflineBurningLapLogic::CanEndEarly()
{
    if (g_game.current && g_game.current->owner == (CChallenge *)&g_game.series)
        return false;
    return g_raceState.racerPool[0].progress.lap > 0 ? true : false;
}

// FUNCTION: 0x00024b50 ?GetBoostEarnScale@CB3OfflineBurningLapLogic@@UAEMXZ
float CB3OfflineBurningLapLogic::GetBoostEarnScale() { return krBoostEarnScale; }

// FUNCTION: 0x00024b60
int CB3OfflineBurningLapLogic::GetHUDType()
{
    if (g_game.current && g_game.current->owner == (CChallenge *)&g_game.series)
        return HUDTYPE_SERIES_BURNING_LAP;
    return HUDTYPE_SINGLE_BURNING_LAP;
}

// FUNCTION: 0x00024b80 ?GetHUDType@CB3Offline2PCrashPartyLogic@@UAEHXZ
int CB3Offline2PCrashPartyLogic::GetHUDType() { return HUDTYPE_SPLIT_CRASH; }

// FUNCTION: 0x00024b90 ?GetAIMode@CB3StageLogic@@UAEHXZ
int CB3StageLogic::GetAIMode() { return 0; }

// FUNCTION: 0x00024ba0 ?OnRaceCarFinished@CB3StageLogic@@UAEXPAUCRacer@@H@Z
void CB3StageLogic::OnRaceCarFinished(CRacer *, int) {}
