// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modes007.h"
#include "gamemodes/racestats.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"
#include "vehicle/netsnapshot.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"

// FUNCTION: 0x000243d0
bool C_vt_003A9B18::V01()
{
    m_4c = true;
    m_4d = true;
    if (!Func_26CC0())
        return false;
    m_4c = true;
    m_4d = false;
    return true;
}

// FUNCTION: 0x00024940
void C_vt_003A9048::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
}

// FUNCTION: 0x000247d0
int C_vt_003A9048::Slot13()
{
    CTaskView *owner = (CTaskView *)g_race.current->owner;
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

// FUNCTION: 0x00024b20
bool C_vt_003A9048::OnV53()
{
    if (g_race.current && g_race.current->owner == (CTask *)&g_race.series)
        return false;
    return g_raceState.racerPool[0].progress.lap > 0 ? true : false;
}

// FUNCTION: 0x00024b60
int C_vt_003A9048::V10()
{
    if (g_race.current && g_race.current->owner == (CTask *)&g_race.series)
        return 4;
    return 5;
}

// FUNCTION: 0x00024ee0
bool C_vt_003A9D50::V33(int id)
{
    // racerPool[0].progress + 8 (0x73B2A8) is not a named field yet.
    if (*(signed char *)((char *)g_playerCar + 0x218) == id
        && *(int *)((char *)&g_raceState.racerPool[0].progress + 8) == 2)
        return false;
    return true;
}

// FUNCTION: 0x000268a0
int C_vt_003A9170::Slot13()
{
    CTaskView *owner = (CTaskView *)g_race.current->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return 10;
        case 1:
            return 6;
        case 2:
            return 15;
        }
    }
    return 10;
}

// FUNCTION: 0x000269a0
void C_vt_003A9170::V06()
{
    g_race.state = 4;
    g_4D538C = false;
    g_752D80 = false;
    m_50 = true;
}

// FUNCTION: 0x00026a30
bool C_vt_003A9170::V09()
{
    m_51 = false;
    m_40 = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x14, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x14, 0);
    return true;
}

// FUNCTION: 0x00026b50
void C_vt_003A9170::OnV20(CRacer *racer)
{
    CRacer *other = racer->progress.opponent;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
}

// FUNCTION: 0x00026bd0
void C_vt_003A9170::ResetForRace()
{
    CGameMode::ResetForRace();
    for (int i = 0; i < g_raceState.numLocal; i++)
        g_raceState.racerPool[i].progress.startTimer = 30.0f;
}

// FUNCTION: 0x000273d0
void C_vt_003A9048::OnV21(CRacer *racer, int arg)
{
    Func_197920(&racer->progress.opponent->progress, arg);
}

// FUNCTION: 0x00024df0
void C_vt_003A9D50::ResetForRace()
{
    CGameMode::ResetForRace();
    m_4c = 0;
    for (int i = 0; i < g_raceState.numRacers; i++)
        *(int *)((char *)g_raceState.racers[i] + 0x1394) = g_raceState.numRacers - 1;
}

// FUNCTION: 0x00025930
int C_vt_003A9B18::Slot13()
{
    CTaskView *owner = *(CTaskView **)((char *)g_session + 0x1BC);
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return (((g_raceState.numLocal <= 1) - 1U) & 3) + 9;
        case 1:
            return 2;
        }
    }
    return 9;
}

// FUNCTION: 0x000276c0
bool CModeSlots::ResetSlots()
{
    for (int i = 0; i < 2; i++) {
        SModeSlot &s = m_slots[i];
        if (s.active)
            s.Release();
        s.time = -1.0f;
        s.active = false;
        s.armed = false;
        s.m_0f = false;
        s.target = 0;
    }
    return true;
}

// FUNCTION: 0x00027670
bool CModeSlots::ResetSlotsAndFlag()
{
    for (int i = 0; i < 2; i++) {
        SModeSlot &s = m_slots[i];
        if (s.active)
            s.Release();
        s.time = -1.0f;
        s.active = false;
        s.armed = false;
        s.m_0f = false;
        s.target = 0;
    }
    return m_05 = true;
}

// FUNCTION: 0x00024960
void C_vt_003A9048::OnV20(CRacer *racer)
{
    CRacer *other = racer->progress.opponent;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
    Func_197840(&racer->progress.opponent->progress);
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

// FUNCTION: 0x000269d0
bool C_vt_003A9170::V33(int id)
{
    CRacer *racer = g_raceState.racers[id];
    int state = *(int *)((char *)racer + 0x16D8);
    if (state != 1 && state != 2)
        racer->Retire(6);
    g_60EA24 = 1;
    g_audio3EBFD0 = 1.0f;
    m_44 = -1.0f;
    m_52 = false;
    return false;
}

// FUNCTION: 0x000271f0
bool C_vt_003A9B18::V09()
{
    ResetSlots();
    m_04 = false;
    m_40 = 1;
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
    }
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00026cc0 ?Func_26CC0@C_vt_003A9B18@@QAE_NXZ
bool C_vt_003A9B18::Func_26CC0()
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
    m_46 = false;
    m_45 = false;
    if (g_raceState.numRacers == 2)
        m_45 = true;
    return true;
}

// FUNCTION: 0x00027170
int C_vt_003A9770::Slot13()
{
    CTaskView *owner = *(CTaskView **)((char *)g_session + 0x1BC);
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return g_raceState.numLocal > 1 ? 11 : 7;
        case 1:
            if (*(int *)(*(char **)(g_race.series.pad + 8) + 0x38) > 1)
                return 5;
            return g_raceState.numRemote != 1 ? 0 : 3;
        }
    }
    return 7;
}

// FUNCTION: 0x000278b0 ?OnRaceEvent@C_vt_003A9048@@QAEXPAUCRacer@@0@Z (NONMATCHING callee-saved reg rotation: this=EDI/b=ESI vs orig this=ESI/b=EDI, test eax vs test al after slot 65; tried: early-return form, nested ifs, no player local, slot local vs m_slots[player] twice, condition order)
void C_vt_003A9048::OnRaceEvent(CRacer *a, CRacer *b)
{
    RecordGoals((const CRaceEvent *)a, b);
    if (b->progress.kind == 0) {
        int player = b->progress.playerIndex;
        if (a && *((char *)&g_options + 0x3B) && BothKindZero(b, a)) {
            if (m_slots[player].Check())
                m_slots[player].Activate();
        }
    }
}
