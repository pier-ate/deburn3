// C_vt_003A9048: the game's source file of row 38 of config/xcu/header_profiles.csv. Part of gamemodes_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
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
#include "gamemodes/modes007.h"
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
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/C_vt_003AB4E8.h"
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

// The file's own constants, in the game's order (row 38 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// FUNCTION: 0x00024750 ?V00@C_vt_003A9048@@UAEXXZ
void C_vt_003A9048::V00()
{
    m_slots[0].player = 0;
    m_slots[1].player = 1;
    m_05 = false;
    m_04 = false;
    m_40 = 0;
}

// FUNCTION: 0x00024770
bool C_vt_003A9048::V01()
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
int C_vt_003A9048::Slot13()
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
    ChangeState(&g_menuFlow, kState_030, 0);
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
bool C_vt_003A9048::V09()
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
void C_vt_003A9048::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
}

// q31x: slot 18 of 0x3A9528 and 0x3AA240, the same body once more; the linker folds the two.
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
    Func_197840(&car->m_racer->progress);
}

// ---- p138_tiny: tiny slot bodies shared by several mode vtables (owners: gamemodes/gamemode.h, modes007.h) ----

// FUNCTION: 0x000249b0 ?V22@CB3GameMode@@UAEXH@Z
void CB3GameMode::V22(int) {}

// FUNCTION: 0x000249c0 ?V25@C_vt_003A9048@@UAE_NHPAUCCarEntity@@0H@Z
bool C_vt_003A9048::V25(int, CCarEntity *, CCarEntity *, int) { return false; }

// FUNCTION: 0x000249d0 ?V26@C_vt_003A9048@@UAEXPAUCRacer@@@Z
void C_vt_003A9048::V26(CRacer *)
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

// FUNCTION: 0x00024a40 ?ResetForRace@C_vt_003A9048@@UAEXXZ
// The tables are indexed through the stored level field (bar.m_30), not the literal 3: that
// fixes the XMM order of the hoisted loads.
// Slot 27: the base reset, the lap source's three tuning floats, and the level-3 boost bar for
// every local racer.
void C_vt_003A9048::ResetForRace()
{
    CB3GameMode::ResetForRace();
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
bool C_vt_003A9048::V53()
{
    if (g_game.current && g_game.current->owner == (CTask *)&g_game.series)
        return false;
    return g_raceState.racerPool[0].progress.lap > 0 ? true : false;
}

// FUNCTION: 0x00024b50 ?GetBoostEarnScale@C_vt_003A9048@@UAEMXZ
float C_vt_003A9048::GetBoostEarnScale() { return krBoostEarnScale; }

// FUNCTION: 0x00024b60
int C_vt_003A9048::V10()
{
    if (g_game.current && g_game.current->owner == (CTask *)&g_game.series)
        return 4;
    return 5;
}

// ---- p142_tiny ----

// FUNCTION: 0x00024b80 ?V10@C_vt_003A93E8@@UAEHXZ
int C_vt_003A93E8::V10() { return 14; }

// FUNCTION: 0x00024b90 ?V14@CB3GameMode@@UAEHXZ
int CB3GameMode::V14() { return 0; }

// FUNCTION: 0x00024ba0 ?V31@CB3GameMode@@UAEXPAUCRacer@@H@Z
void CB3GameMode::V31(CRacer *, int) {}
