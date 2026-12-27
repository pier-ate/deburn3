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
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"
#include "vehicle/netsnapshot.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/racestate.h"
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
#include "app/racetask.h"
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aidriver.h"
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

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}
float g_3C84A8[3] = { 100.0f, 80.0f, 70.0f };            // 0x003C84A8

// FUNCTION: 0x00024750 ?V00@CB3OfflineBurningLapLogic@@UAEXXZ
void CB3OfflineBurningLapLogic::V00()
{
    m_slots[0].player = 0;
    m_slots[1].player = 1;
    m_05 = false;
    m_04 = false;
    m_40 = 0;
}

// FUNCTION: 0x00024770
bool CB3OfflineBurningLapLogic::V01()
{
    if (!ResetSlotsAndFlag())
        return false;
    m_04 = false;
    m_40 = 1;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0xf, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0xf, 0);
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x000247c0 ?V04@CModeSlots@@UAEXXZ
void CModeSlots::V04() { m_04 = false; m_40 = 0; m_05 = false; }

// FUNCTION: 0x000247d0
int CB3OfflineBurningLapLogic::Slot13()
{
    CTaskView *owner = (CTaskView *)g_game.current->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return 8;
        case 1:
            return 1;
        }
    }
    return 8;
}

// FUNCTION: 0x00024800 ?OnQuit@CModeSlots@@UAEXXZ
// Slot 7 (of all six slot-pair modes): back to the front end's idle state.
void CModeSlots::OnQuit()
{
    ChangeState(&g_menuFlow, kMenuStateGame, 0);
    if (CanRestart()) {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x10, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x10, 0);
    } else {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x11, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x11, 0);
        m_40 = 2;
    }
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
}

// FUNCTION: 0x000248f0
bool CB3OfflineBurningLapLogic::V09()
{
    ResetSlots();
    m_04 = false;
    m_40 = 1;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x14, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x14, 0);
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00024940
void CB3OfflineBurningLapLogic::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
}

// Slot 18 of 0x3A9528 and 0x3AA240, the same body once more; the linker folds the two.
void CModeCStated::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
}

// FUNCTION: 0x00024960
void CModeSlots::V20(CCarEntity *car)
{
    CRacer *other = car->m_racer;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
    HandleCrashReset(&car->m_racer->progress);
}

// Small functions shared by several modes (classes: gamemodes/gamemode.h, offlinemodes.h)

// FUNCTION: 0x000249b0 ?V22@CB3StageLogic@@UAEXH@Z
void CB3StageLogic::V22(int) {}

// FUNCTION: 0x000249c0 ?V25@CB3OfflineBurningLapLogic@@UAE_NHPAUCCarEntity@@0H@Z
bool CB3OfflineBurningLapLogic::V25(int, CCarEntity *, CCarEntity *, int) { return false; }

// FUNCTION: 0x000249d0 ?V26@CB3OfflineBurningLapLogic@@UAEXPAUCRacer@@@Z
// Outside a series, the drive ends after 1500 seconds.
void CB3OfflineBurningLapLogic::V26(CRacer *)
{
    if (g_session && *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series)
        return;
    if (krEventTimeLimit > 1800.0f - g_worldTime) {
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (RawField<int>(racer, 0x10D8) == 0)
                racer->Retire(1);
        }
    }
}

// FUNCTION: 0x00024a40 ?ResetForRace@CB3OfflineBurningLapLogic@@UAEXXZ
// Slot 27: the base reset, the event's three target times, and the level-3 boost bar for every local racer.
// The tables must stay indexed through bar.m_30, not the number 3.
void CB3OfflineBurningLapLogic::ResetForRace()
{
    CB3StageLogic::ResetForRace();
    g_3C84A8[0] = RawField<float>(g_735524, 0x3A8);
    g_3C84A8[1] = RawField<float>(g_735524, 0x3A4);
    g_3C84A8[2] = RawField<float>(g_735524, 0x3A0);
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *racer = &g_raceState.racerPool[i];
        CBoostBar &bar = racer->progress.boostBar;
        CSnapSession *session = g_session;
        bar.m_30 = 3;
        bar.m_size = g_boostBarSizes[bar.m_30];
        bar.m_rate = g_boostRate[bar.m_30];
        bar.m_multiplier = g_boostEarningMult[bar.m_30];
        bar.m_minFill = bar.m_rate * g_minBoostTime;
        if (session && *(void **)((char *)session + 0x1BC) == (void *)&g_game.series) {
            RawField<float *>(racer, 0x114C) = g_3C84A8;
        } else {
            RawField<float *>(racer, 0x114C) = 0;
            if (!g_raceState.pointToPoint)
                RawField<int>(racer, 0x1394) = 0;
        }
    }
}

// FUNCTION: 0x00024b20
bool CB3OfflineBurningLapLogic::V53()
{
    if (g_game.current && g_game.current->owner == (CTask *)&g_game.series)
        return false;
    return g_raceState.racerPool[0].progress.lap > 0 ? true : false;
}

// FUNCTION: 0x00024b50 ?GetBoostEarnScale@CB3OfflineBurningLapLogic@@UAEMXZ
float CB3OfflineBurningLapLogic::GetBoostEarnScale() { return krBoostEarnScale; }

// FUNCTION: 0x00024b60
int CB3OfflineBurningLapLogic::V10()
{
    if (g_game.current && g_game.current->owner == (CTask *)&g_game.series)
        return 4;
    return 5;
}

// FUNCTION: 0x00024b80 ?V10@CB3Offline2PCrashPartyLogic@@UAEHXZ
int CB3Offline2PCrashPartyLogic::V10() { return 14; }

// FUNCTION: 0x00024b90 ?V14@CB3StageLogic@@UAEHXZ
int CB3StageLogic::V14() { return 0; }

// FUNCTION: 0x00024ba0 ?V31@CB3StageLogic@@UAEXPAUCRacer@@H@Z
void CB3StageLogic::V31(CRacer *, int) {}
