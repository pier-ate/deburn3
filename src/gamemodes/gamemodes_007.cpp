// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modes007.h"
#include "gamemodes/racestats.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"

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
