// The tournament task (vtable 0x003AA0F8): rounds of races on a fixed list of events, with
// running totals and a running order (config/tu_split.csv tu 52, 0x2D7B0-0x2DD30).
// Placeholder names throughout.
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "track/series.h"
#include "track/lapcounter.h"

enum { kTourRounds = 5, kTourRaces = 8 };

// The tournament derives from the I05 task interface (game: CTask, gamemodes/task.h, whose
// slot 1 here returns a value). Deriving matters for the layout: the members start at +4
// right after the base's vtable pointer, though the class holds __int64s.
class CTaskBase
{
public:
    virtual void Slot0() = 0;
};

class CTournament : public CTaskBase
{
public:
    virtual void Slot0();               // 0x0002D7B0 reset (also slot 2)
    virtual bool Slot1();               // 0x0002D880 start
    virtual void Slot2();
    virtual void Slot3();               // NullFunction
    virtual void Slot4();               // NullFunction
    virtual void Slot5();               // 0x0002D9F0 next race
    virtual void Slot6();               // 0x0002DAB0 restart
    virtual void Slot7();               // 0x0002D8F0 race finished

    void LoadRace();                    // 0x0002DB60 (this on the stack, ret 4)

    int   m_04;                         // +0x04
    CgsID m_events[kTourRounds];        // +0x08
    CgsID m_tracks[kTourRounds];        // +0x30
    int   m_score[kTourRaces];          // +0x58 this race's score, by race
    int   m_total[kTourRaces];          // +0x78
    char  m_count[kTourRaces];          // +0x98
    char  m_order[kTourRaces];          // +0xA0
    char  m_lastOrder[kTourRaces];      // +0xA8
    unsigned char m_round;              // +0xB0
    unsigned char m_race;               // +0xB1
    unsigned char m_numRounds;          // +0xB2
    unsigned char m_numRaces;           // +0xB3
    bool  m_started;                    // +0xB4
};

#define g_raceOver IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
#define g_tourTrack IN_OBJECT(g_eventRequest, 0xe8, CgsID *)  // 0x00463BD8
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64
#define g_fe_463B70 IN_OBJECT(g_eventRequest, 0x80, int *)  // 0x00463B70
#define g_tourRaceIds IN_OBJECT(g_fe_463B70, 0, CgsID (*)[])  // 0x00463B70
#define g_tourRaceArgs IN_OBJECT(g_eventRequest, 0xc0, int (*)[])  // 0x00463BB0

// Link-only escape (p572/p587), no image bytes. The request escapes by itself since it is one object (o4x), but without this
// name every symbol number behind it moves by one and 0xB4B10 and 0xF31E0 lose their load order in the whole-program link.
__declspec(selectany) void *volatile g_linkEscapeTour[] = { &g_tourPairs };

// Per-racer results the tournament reads (racer +0x1768 score, +0x1758 count; placeholder).
static inline int &RacerScore(CRacer *r) { return *(int *)((char *)r + 0x1768); }
static inline char &RacerCount(CRacer *r) { return *((char *)r + 0x1758); }

// FUNCTION: 0x0002d7b0
void CTournament::Slot0()
{
    m_04 = 2;
    m_started = false;
    for (int r = 0; r < kTourRounds; r++) {
        m_events[r] = 0;
        m_tracks[r] = 0;
    }
    for (int i = 0; i < kTourRaces; i++) {
        m_score[i] = 0;
        m_total[i] = 0;
        m_count[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
    m_round = 0;
    m_race = 0;
    m_numRounds = 0;
    m_numRaces = 0;
}

// FUNCTION: 0x0002d880
bool CTournament::Slot1()
{
    if (m_started)
        return true;
    for (int i = 0; i < kTourRaces; i++) {
        m_score[i] = 0;
        m_total[i] = 0;
        m_count[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
    m_round = 0;
    m_race = 0;
    m_started = true;
    return true;
}

void CTournament::Slot2()
{
    Slot0();
}

void CTournament::Slot3()
{
}

void CTournament::Slot4()
{
}

// FUNCTION: 0x0002d8f0
// Scores the race (both players' results in split screen), then re-sorts the running order.
void CTournament::Slot7()
{
    bool split = g_game.current && g_game.current == &g_special;
    m_score[m_race] = RacerScore(&g_raceState.racerPool[0]);
    m_count[m_race] += RacerCount(&g_raceState.racerPool[0]);
    if (split) {
        m_score[m_race] += RacerScore(&g_raceState.racerPool[1]);
        m_count[m_race] += RacerCount(&g_raceState.racerPool[1]);
    }
    m_total[m_race] += m_score[m_race];
    unsigned char races = m_numRaces;
    if (split)
        races >>= 1;
    if (m_race + 1 >= races) {
        bool sorted;
        do {
            sorted = true;
            for (int i = 1; races > i; i++) {
                long b = m_order[i];
                char a = m_order[i - 1];
                if (m_total[a] < m_total[b]) {
                    m_order[i] = a;
                    m_order[i - 1] = b;
                    sorted = false;
                }
            }
        } while (!sorted);
    }
}

// FUNCTION: 0x0002d9f0
void CTournament::Slot5()
{
    unsigned char races;
    if (g_game.current && g_game.current == &g_special)
        races = m_numRaces >> 1;
    else
        races = m_numRaces;
    if (++m_race >= races) {
        for (int i = 0; i < kTourRaces; i++)
            m_lastOrder[i] = m_order[i];
        if (++m_round < m_numRounds) {
            m_race = 0;
        } else {
            SeriesFinish();
            return;
        }
    }
    LoadRace();
}

// FUNCTION: 0x0002dab0
void CTournament::Slot6()
{
    m_round = 0;
    m_race = 0;
    for (int i = 0; i < kTourRaces; i++) {
        m_score[i] = 0;
        m_total[i] = 0;
        m_count[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
    g_tourEvent = m_events[m_round];
    g_tourTrack = m_tracks[m_round];
    LoadRace();
}

// FUNCTION: 0x0002db60
void CTournament::LoadRace()
{
    CLinkSetup *setup = (CLinkSetup *)((char *)g_game.current + 8);
    setup->event = m_events[m_round];
    setup->track = m_tracks[m_round];
    g_tourEvent = setup->event;
    g_tourTrack = setup->track;
    g_game.trackList.GetTrackPath(setup->path, g_game.trackList.ids[g_game.trackList.Find(m_tracks[m_round])]);
    strcat(setup->path, g_gameDataFile);
    if (g_tourPairs) {
        unsigned char k = m_race * 2;
        setup->raceId[0] = g_tourRaceIds[k];
        setup->raceArg[0] = g_tourRaceArgs[k];
        k++;
        setup->raceId[1] = g_tourRaceIds[k];
        setup->raceArg[1] = g_tourRaceArgs[k];
    } else {
        setup->raceId[0] = g_tourRaceIds[m_race];
        setup->raceArg[0] = g_tourRaceArgs[m_race];
    }
    ChangeState(&g_menuFlow, kStateLoading, 0);
    g_game.state = 8;
    g_raceOver = false;
}
