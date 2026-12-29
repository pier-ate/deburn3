// CB3ChampionshipChallenge: the task of every World Tour event. A Grand Prix is a series of races with points for the places; any
// other event has one stage. It decides what follows each race (one instance, g_game.series, vtable 0x003A962C); also the list of
// stages. src/track/championshipchallenge.cpp.
#ifndef TRACK_SERIES_H
#define TRACK_SERIES_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID
#include "frontend/menuflow.h"

enum { kSeriesRacers = 6 };

// One race of a series.
struct CSeriesStage                     // 0x20 bytes
{
    CgsID track;                        // +0x00
    CgsID event;                        // +0x08
    char  pad10[4];
    int   kind;                         // +0x14 OFFLINETYPE_CRASH (game/gamemodes.h) = a crash event
    char  pad18[8];
};

// An event as the game's data lists it, with the races it is made of. The same record as CChallengeInfo in assets/progressiondata.h.
struct CSeriesInfo
{
    CgsID         id;                   // +0x00
    int           type;                 // +0x08 how many names the id is made of (0x66C40)
    char          pad0C[0x30 - 0x0C];
    int           kind;                 // +0x30 (2 = points series)
    CSeriesStage *stages;               // +0x34
    int           numStages;            // +0x38
};

struct CRacer;

// The base class of the series (vtable 0x3A962C) and the single race (0x3A987C). Only the slot the game calls by name is declared:
// slot 6, which restarts the race, the same code as SeriesRestart 0x2D300. It must stay virtual, for CB3ChampionshipChallenge::OnChallengeRestart 0x2D530 and CB3SingleChallenge::OnChallengeRestart
// 0x2D7A0, which end in it.
class CRaceTaskBase
{
public:
    virtual void OnChallengeRestart();               // 0x0002D300 (shared with SeriesRestart)
};

// It holds the standings between the races; the points and the order before the last race (m_last...) are kept so that restarting
// the race can take its result back.
class CB3ChampionshipChallenge
{
public:
    virtual void Construct();               // 0x0002D380 reset
    virtual bool Prepare();               // 0x0002D400 start
    virtual void Release();               // 0x0002D490 stop
    virtual void Destruct();               // NullFunction
    virtual void Update();               // NullFunction
    virtual void OnEndOfChallenge();               // 0x0002D510 next stage
    virtual void OnChallengeRestart();               // 0x0002D530 restart series
    virtual void OnChallengeFinishDriving();               // 0x0002D560 stage finished

    void ResetStandings();              // 0x0002D3A0 (this=EAX)
    void Restart(bool undo);            // 0x0002D4B0 (undo=AL, this=EDX)
    void LoadStage(int stage);          // 0x0002D5B0 (stage=EAX, this=EDX)
    void Abort() { ((CRaceTaskBase *)this)->CRaceTaskBase::OnChallengeRestart(); }   // the base's slot 6, this=ECX
    void Score();                       // 0x0002D6C0 (this on the stack, ret 4)

    int          m_type;                  // +0x04 CHALLENGETYPE_SERIES (gamemodes/challenge.h)
    CSeriesInfo *m_info;                // +0x08 the event picked on the map
    CSeriesStage *m_firstStage;         // +0x0C the stage at the start, one of g_seriesTable
    int          m_stage;               // +0x10 the stage being played, from 0; -1 = none
    int          m_points[kSeriesRacers];       // +0x14 by racer index
    int          m_lastPoints[kSeriesRacers];   // +0x2C
    char         m_order[kSeriesRacers];        // +0x44 racer index by position
    char         m_lastOrder[kSeriesRacers];    // +0x4A
    int          m_totalPoints;                  // +0x50 the player's burnout points in all stages (added up in frontend/loadscreen.cpp)
    int          m_totalTakedowns;                  // +0x54 the same for the takedowns
    bool         m_started;             // +0x58 Prepare has run since the start of the event
};

// The front-end flow's "loading" state.
const CgsID kStateLoading = 0x94413FA737AAA797ui64;     // "MFS_LOADINGS"

// The series is over, back to the front end (0x2D270); or run the same race again (0x2D300).
void SeriesFinish();
void SeriesRestart();

extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_seriesInfo IN_OBJECT(g_eventRequest, 0x118, CSeriesInfo **)  // 0x00463C08
#define g_seriesTable IN_OBJECT(g_eventRequest, 0x12c, CSeriesStage *(*)[])  // 0x00463C1C


#endif
