// CB3ChampionshipChallenge: a series of races with points for the places, probably a Grand Prix. It decides what follows each race
// (one instance, g_game.series, vtable 0x003A962C); also its list of stages. src/track/gamedata.cpp.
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
    int   kind;                         // +0x14 6 = a crash event
    char  pad18[8];
};

// An event as the game's data lists it, with the races it is made of. The same record as CVehicle in assets/vehicledb.h.
struct CSeriesInfo
{
    CgsID         id;                   // +0x00
    int           type;                 // +0x08 how many names the id is made of (0x66C40)
    char          pad0C[0x30 - 0x0C];
    int           kind;                 // +0x30 (2 = points series)
    CSeriesStage *stages;               // +0x34
    int           numStages;            // +0x38
};

// The set-up of the race at CB3Game::current + 8 (CStageBase::Setup in app/stagebase.h). game/eventrequest.h's SRaceSetupData is the
// same record. The cars: [0] and [1] the local players', from [2] on the AI's, from [7] on those of the online opponents.
struct CLinkSetup
{
    CgsID track;                        // +0x00 (link +0x08)
    CgsID cars[12];                     // +0x08
    CgsID event;                        // +0x68 (link +0x70) the crash event
    int   colours[12];                  // +0x70 of the cars
    char  padA0[0xAC - 0xA0];           // the counts of the cars
    char  path[0x80];                   // +0xAC (link +0xB4) "tracks/US/C1_V1/Gamedata.bgd"
};

struct CRacer;

// The base class of the series (vtable 0x3A962C) and the single race (0x3A987C). Only the slot the game calls by name is declared:
// slot 6 "abandon", the same code as SeriesAbort 0x2D300. It must stay virtual, for CB3ChampionshipChallenge::OnChallengeRestart 0x2D530 and CB3SingleChallenge::OnChallengeRestart
// 0x2D7A0, which end in it.
class CRaceTaskBase
{
public:
    virtual void OnChallengeRestart();               // 0x0002D300 (shared with SeriesAbort)
};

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

    int          m_type;                  // +0x04
    CSeriesInfo *m_info;                // +0x08
    int          m_event;                  // +0x0C
    int          m_stage;               // +0x10
    int          m_points[kSeriesRacers];       // +0x14
    int          m_lastPoints[kSeriesRacers];   // +0x2C
    char         m_order[kSeriesRacers];        // +0x44 racer index by position
    char         m_lastOrder[kSeriesRacers];    // +0x4A
    int          m_totalPoints;                  // +0x50
    int          m_totalTakedowns;                  // +0x54
    bool         m_started;             // +0x58
};

// The front-end flow's "loading" state.
const CgsID kStateLoading = 0x94413FA737AAA797ui64;     // "MFS_LOADINGS"

// Leave the series: back to the front end (0x2D270), or abandon it (0x2D300).
void SeriesFinish();
void SeriesAbort();

extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_seriesInfo IN_OBJECT(g_eventRequest, 0x118, CSeriesInfo **)  // 0x00463C08
#define g_seriesTable IN_OBJECT(g_eventRequest, 0x12c, int (*)[])  // 0x00463C1C


#endif
