// The race series task (vtable 0x003A962C, the I05 task at g_game+0x2E070) and the stage loader
// that points the game at a track's Gamedata.bgd (config/tu_split.csv tu 51, 0x2D270-0x2D7B0).
//
// A series runs a list of stages; the task keeps each racer's points and running order.
// Placeholder names throughout.
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "track/series.h"

extern bool  g_752D32;                  // 0x00752D32
extern const char *g_gamedataName;      // 0x003EAF30 -> "Gamedata.bgd"
extern const int g_seriesPoints[];      // 0x003A49E0 points by finishing place (6 4 3 2 1)

// FUNCTION: 0x0002d270
// Series over: back to the front end.
void SeriesFinish()
{
    // CB3Game::Set2f0 (0x172F0), inlined.
    if (g_game.mode == 5) {
        g_game.thing = &g_frontEnd;
        g_game.state = 6;
    }
    ChangeState(&g_menuFlow, kStateLoading, 0);
}

// FUNCTION: 0x0002d300
void SeriesAbort()
{
    g_game.state = 7;
    g_752D32 = false;
    ChangeState(&g_menuFlow, kStateLoading, 0);
}

// The same body as the race-task base's virtual slot 6: ICF folds it into SeriesAbort, but callers pass
// `this` in ECX (a virtual keeps thiscall although the base vtable is discarded; esc56/esc227).
void CRaceTaskBase::Slot6()
{
    g_game.state = 7;
    g_752D32 = false;
    ChangeState(&g_menuFlow, kStateLoading, 0);
}

// Slots 3 and 4 are empty (ICF-folded into NullFunction, 0x20CD0).
void CSeries::Slot3()
{
}

void CSeries::Slot4()
{
}

// FUNCTION: 0x0002d380
void CSeries::Slot0()
{
    m_04 = 1;
    m_started = false;
    m_info = 0;
    m_0c = 0;
    m_stage = -1;
    m_50 = 0;
    m_54 = 0;
}

// FUNCTION: 0x0002d3a0
void CSeries::ResetStandings()
{
    for (int i = 0; i < kSeriesRacers; i++) {
        m_points[i] = 0;
        m_lastPoints[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
}

// FUNCTION: 0x0002d400
bool CSeries::Slot1()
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
    m_0c = g_seriesTable[m_stage];
    m_started = true;
    return true;
}

// FUNCTION: 0x0002d490
void CSeries::Slot2()
{
    m_info = 0;
    m_0c = 0;
    m_stage = -1;
    m_started = false;
}

// FUNCTION: 0x0002d4b0
// Restart the current stage, optionally undoing its results.
void CSeries::Restart(bool undo)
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
// (formerly not matching: formerly not matching: follows LoadStage, whose this arrives in ECX here and EDX in the original)
void CSeries::Slot5()
{
    if (m_stage < m_info->numStages - 1)
        LoadStage(m_stage + 1);
    else
        SeriesFinish();
}

// FUNCTION: 0x0002d530
// Calls Abort, the race-task base's slot 6 (a thiscall twin of SeriesAbort: `mov ecx,esi` before the
// tail jmp); its body is ICF-folded into 0x2D300.
void CSeries::Slot6()
{
    ResetStandings();
    if (m_stage > 0)
        LoadStage(0);
    else
        Abort();
}

// FUNCTION: 0x0002d560
// After a stage: retire the racers still running, then score it.
void CSeries::Slot7()
{
    switch (m_info->kind) {
    case 2:
        for (int i = 0; i < g_raceState.numRacers; i++) {
            if (*(int *)((char *)g_raceState.racers[i] + 0x10D8) == 0)
                g_raceState.racers[i]->Retire(2);
        }
        Score();
        break;
    }
}

// FUNCTION: 0x0002d5b0
// esc131: matches since the track list is the member g_game.trackList (one base symbol with
// g_game.current); as a separate global g_trackList the 8 was folded into every offset instead of
// the original's `add ecx,8` (score 20).
void CSeries::LoadStage(int stage)
{
    CLinkSetup *setup = (CLinkSetup *)((char *)g_game.current + 8);
    m_stage = stage;
    CSeriesStage *s = &m_info->stages[stage];
    setup->track = s->track;
    setup->event = s->event;
    g_game.trackList.GetTrackPath(setup->path, g_game.trackList.ids[g_game.trackList.Find(s->track)]);
    strcat(setup->path, g_gamedataName);
    ChangeState(&g_menuFlow, kStateLoading, 0);
    g_game.state = 8;
    g_752D32 = false;
}

// FUNCTION: 0x0002d6c0 ?Score@CSeries@@QAEXXZ NONMATCHING: game keeps n in a stack slot and reloads it at the sort loop head, counts the copy loop down in EBX with the racer pointer in ESI, and holds sorted in BL; ours loads g_numRacers into EBX/EDX and copies sorted through a stack slot; tried: racer load first, n guard before copy loop, sorted-after-guard, pointer-walk do-swap, index do-swap, while-countdown copy loop; suspect: the loop-counter/n stack-slot layout; best score 89)
// Adds the stage's points, then re-sorts the running order (bubble sort, most points first;
// ties keep human racers ahead).
void CSeries::Score()
{
    int n = g_raceState.numRacers;
    int i = 0;
    while (i < n) {
        CRacer *r = g_raceState.racers[i];
        m_lastPoints[i] = m_points[i];
        m_lastOrder[i] = m_order[i];
        short place = *(short *)((char *)r + 0x16D0);
        if (place > 0)
            m_points[i] += g_seriesPoints[place];
        i++;
    }
    bool sorted;
    do {
        sorted = true;
        if (n < 2)
            return;
        for (int i = 1; i < n; i++) {
            char a = m_order[i - 1];
            char b = m_order[i];
            if (m_points[a] == m_points[b]) {
                if (g_raceState.racers[b]->progress.kind != 0)
                    continue;
            } else if (m_points[a] >= m_points[b]) {
                continue;
            }
            m_order[i] = a;
            m_order[i - 1] = b;
            sorted = false;
        }
    } while (!sorted);
}

// The single-race task (vtable 0x003A987C, the I05 task at g_game+0x2E068): no stages, so
// "next" and "restart" just leave. Slot 1 (0x29800) lives elsewhere; 2-4 and 7 are empty.
class CSingleRace
{
public:
    virtual void Slot0();
    virtual void Slot1();               // 0x00029800
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();

    int m_04;
};

// FUNCTION: 0x0002d780
void CSingleRace::Slot0()
{
    m_04 = 0;
}

void CSingleRace::Slot2()
{
}

void CSingleRace::Slot3()
{
}

void CSingleRace::Slot4()
{
}

// FUNCTION: 0x0002d790
void CSingleRace::Slot5()
{
    SeriesFinish();
}

// FUNCTION: 0x0002d7a0
void CSingleRace::Slot6()
{
    SeriesAbort();
}

void CSingleRace::Slot7()
{
}

