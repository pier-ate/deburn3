// What comes after a race: CB3ChampionshipChallenge (vtable 0x003A962C, at g_game+0x2E070) runs a World Tour event, in a Grand Prix a
// list of stages with points for each racer and a running order, and points the game at the next track's Gamedata.bgd;
// CB3SingleChallenge goes back to the front end.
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
#include "core/inobject.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "track/series.h"

#define g_replayRunning IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
extern const int g_seriesPointTab[6];   // 0x003A49E4 points by finishing place (6 4 3 2 1 0)
#define g_seriesPoints (g_seriesPointTab - 1)   // places count from 1; 0x3A49E0 itself is a float constant

// FUNCTION: 0x0002d270
// Series over: back to the front end.
void SeriesFinish()
{
    // CB3Game::LeaveFor (0x172F0), inlined.
    if (g_game.mode == GAMESTATE_RUN) {
        g_game.nextTask = &g_frontEnd;
        g_game.state = GAMESTATE_LEAVE_STAGE;
    }
    ChangeState(&g_menuFlow, kStateLoading, 0);
}

// Restarts the race that was just run.
// FUNCTION: 0x0002d300
void SeriesRestart()
{
    g_game.state = GAMESTATE_START_STAGE;
    g_replayRunning = false;
    ChangeState(&g_menuFlow, kStateLoading, 0);
}

// The same body once more; the linker folds it into SeriesRestart.
void CRaceTaskBase::OnChallengeRestart()
{
    g_game.state = GAMESTATE_START_STAGE;
    g_replayRunning = false;
    ChangeState(&g_menuFlow, kStateLoading, 0);
}

// Slots 3 and 4 are empty (the linker folds them into NullFunction, 0x20CD0).
void CB3ChampionshipChallenge::Destruct()
{
}

void CB3ChampionshipChallenge::Update()
{
}

// FUNCTION: 0x0002d380
void CB3ChampionshipChallenge::Construct()
{
    m_type = 1;                         // CHALLENGETYPE_SERIES
    m_started = false;
    m_info = 0;
    m_firstStage = 0;
    m_stage = -1;
    m_totalPoints = 0;
    m_totalTakedowns = 0;
}

// FUNCTION: 0x0002d3a0
// No points for anybody, and the order in which the racers stand in the race.
void CB3ChampionshipChallenge::ResetStandings()
{
    for (int i = 0; i < kSeriesRacers; i++) {
        m_points[i] = 0;
        m_lastPoints[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
}

// FUNCTION: 0x0002d400
// Runs before each stage. Before the first one it clears the standings; only the first time it takes the event that the player
// has picked on the map from the event request.
bool CB3ChampionshipChallenge::Prepare()
{
    if (m_stage <= 0) {
        m_stage = 0;
        for (int i = 0; kSeriesRacers > i; i++) {
            m_lastPoints[i] = m_points[i] = 0;
            m_order[i] = i;
            m_lastOrder[i] = i;
        }
    }
    if (m_started)
        return true;
    {
        long i = 0;
        if (i < kSeriesRacers) {
            do {
                m_lastPoints[i] = m_points[i] = 0;
                m_order[i] = i;
                m_lastOrder[i] = i;
                i++;
            } while (i < kSeriesRacers);
        }
    }
    m_info = g_seriesInfo;
    m_firstStage = g_seriesTable[m_stage];
    m_started = true;
    return true;
}

// FUNCTION: 0x0002d490
void CB3ChampionshipChallenge::Release()
{
    m_info = 0;
    m_firstStage = 0;
    m_stage = -1;
    m_started = false;
}

// FUNCTION: 0x0002d4b0
// Restart the current stage, optionally undoing its results.
void CB3ChampionshipChallenge::Restart(bool undo)
{
    if (undo) {
        for (int i = 0; i < kSeriesRacers; i++) {
            m_points[i] = m_lastPoints[i];
            m_order[i] = m_lastOrder[i];
        }
    }
    LoadStage(m_stage);
}

// FUNCTION: 0x0002d510
// The next stage, or back to the front end after the last one.
void CB3ChampionshipChallenge::OnEndOfChallenge()
{
    if (m_stage < m_info->numStages - 1)
        LoadStage(m_stage + 1);
    else
        SeriesFinish();
}

// FUNCTION: 0x0002d530
// Restarts the series from its first stage. Abort is the base class's slot 6 (the linker folds it into 0x2D300).
void CB3ChampionshipChallenge::OnChallengeRestart()
{
    ResetStandings();
    if (m_stage > 0)
        LoadStage(0);
    else
        Abort();
}

// FUNCTION: 0x0002d560
// After a race of a Grand Prix: retire the racers still running, then score it. The other events have no standings.
void CB3ChampionshipChallenge::OnChallengeFinishDriving()
{
    switch (m_info->kind) {
    case 2:                             // CHALLENGEKIND_SERIES, for points
        for (int i = 0; i < g_raceState.numRacers; i++) {
            if (g_raceState.racers[i]->progress.finishReason == FINISH_NONE)
                g_raceState.racers[i]->Retire(FINISH_OUT);
        }
        Score();
        break;
    }
}

// FUNCTION: 0x0002d5b0
// Starts loading the given stage of the series: puts the stage's track and event into the race set-up, builds the path of the
// track's gamedata file and switches the menu flow and the game to the loading state.
void CB3ChampionshipChallenge::LoadStage(int stage)
{
    SRaceSetupData *setup = &g_game.current->setup;
    m_stage = stage;
    CChallengeStage *stageInfo = &m_info->stages[stage];
    setup->track = stageInfo->track;
    setup->event = stageInfo->event;
    g_game.trackList.GetTrackPath(setup->trackPath, g_game.trackList.ids[g_game.trackList.Find(stageInfo->track)]);
    strcat(setup->trackPath, g_gameDataFile);
    ChangeState(&g_menuFlow, kStateLoading, 0);
    g_game.state = GAMESTATE_NEXT_TRACK;
    g_replayRunning = false;
}

// FUNCTION: 0x0002d6c0 ?Score@CB3ChampionshipChallenge@@QAEXXZ
// Adds the stage's points, then re-sorts the running order (bubble sort, most points first;
// ties put the human racer ahead). Two human racers with the same points would be swapped for ever; a Grand Prix has only one.
// The pointer `p` and the locals of the sort must stay.
void CB3ChampionshipChallenge::Score()
{
    int n = g_raceState.numRacers;
    for (int i = 0; i < n; i++) {
        CRacer *r = g_raceState.racers[i];
        m_lastPoints[i] = m_points[i];
        m_lastOrder[i] = m_order[i];
        short place = r->progress.finalScore.rank;
        if (place > 0)
            m_points[i] += g_seriesPoints[place];
    }
    bool sorted;
    do {
        sorted = true;
        for (int j = 1; j < n; j++) {
            char *p = &m_order[j];
            char a = p[-1];
            int pa = m_points[a];
            int b = p[0];
            int pb = m_points[b];
            if (pa == pb) {
                if (g_raceState.racers[b]->progress.kind != RACERKIND_PLAYER)
                    continue;
            } else if (pa >= pb) {
                continue;
            }
            p[0] = a;
            p[-1] = b;
            sorted = false;
        }
    } while (!sorted);
}

#include "track/racetasks.h"            // CB3SingleChallenge

// FUNCTION: 0x0002d780
void CB3SingleChallenge::Construct()
{
    m_type = 0;                         // CHALLENGETYPE_SINGLE
}

void CB3SingleChallenge::Release()
{
}

void CB3SingleChallenge::Destruct()
{
}

void CB3SingleChallenge::Update()
{
}

// FUNCTION: 0x0002d790
void CB3SingleChallenge::OnEndOfChallenge()
{
    SeriesFinish();
}

// FUNCTION: 0x0002d7a0
void CB3SingleChallenge::OnChallengeRestart()
{
    SeriesRestart();
}

void CB3SingleChallenge::OnChallengeFinishDriving()
{
}

