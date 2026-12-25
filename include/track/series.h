// The race series task (vtable 0x003A962C; one instance, the I05 task at g_game+0x2E070) and its
// stage list. track/gamedata.cpp. Placeholder names.
#ifndef TRACK_SERIES_H
#define TRACK_SERIES_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID
#include "frontend/menuflow.h"

enum { kSeriesRacers = 6 };

struct CSeriesStage                     // 0x20 bytes
{
    CgsID track;                        // +0x00
    CgsID event;                        // +0x08
    char  pad10[0x10];
};

struct CSeriesInfo
{
    char          pad00[0x30];
    int           kind;                 // +0x30 (2 = points series)
    CSeriesStage *stages;               // +0x34
    int           numStages;            // +0x38
};

// The race set-up block at CB3Game::current + 8 (placeholder; CLink in game/raceobj.h keeps
// these bytes opaque). esc131: was `struct CRaceSetup`, renamed because that name is the set-up
// class of game/eventrequest.h, which game/raceobj.h now includes (g_game.crashSetup2P).
struct CLinkSetup
{
    CgsID track;                        // +0x00 (link +0x08)
    CgsID raceId[2];                    // +0x08 (tournament races)
    char  pad18[0x68 - 0x18];
    CgsID event;                        // +0x68 (link +0x70)
    int   raceArg[2];                   // +0x70
    char  pad78[0xAC - 0x78];
    char  path[0x80];                   // +0xAC (link +0xB4) "tracks/US/C1_V1/Gamedata.bgd"
};

struct CRacer;

// The race-task base the series (vtable 0x3A962C) and single-race (0x3A987C) tasks share; only the slot
// the game calls by name is declared. Never instantiated, so its vtable is discarded, but its slot 6
// "abandon" (body ICF-folded into SeriesAbort 0x2D300) stays virtual and so keeps thiscall: CSeries::Slot6
// 0x2D530 sets ECX (`mov ecx,esi`) before the tail jmp, and CSingleRace::Slot6 0x2D7A0 is a forwarder
// override (`jmp 0x2D300`). esc227: as a plain member, LTCG dropped the unused `this` in the final link.
class CRaceTaskBase
{
public:
    virtual void Slot6();               // 0x0002D300 (shared with SeriesAbort)
};

class CSeries
{
public:
    virtual void Slot0();               // 0x0002D380 reset
    virtual bool Slot1();               // 0x0002D400 start
    virtual void Slot2();               // 0x0002D490 stop
    virtual void Slot3();               // NullFunction
    virtual void Slot4();               // NullFunction
    virtual void Slot5();               // 0x0002D510 next stage
    virtual void Slot6();               // 0x0002D530 restart series
    virtual void Slot7();               // 0x0002D560 stage finished

    void ResetStandings();              // 0x0002D3A0 (this=EAX)
    void Restart(bool undo);            // 0x0002D4B0 (undo=AL, this=EDX)
    void LoadStage(int stage);          // 0x0002D5B0 (stage=EAX, this=EDX)
    void Abort() { ((CRaceTaskBase *)this)->CRaceTaskBase::Slot6(); }   // the base's slot 6, this=ECX
    void Score();                       // 0x0002D6C0 (this on the stack, ret 4)

    int          m_04;                  // +0x04
    CSeriesInfo *m_info;                // +0x08
    int          m_0c;                  // +0x0C
    int          m_stage;               // +0x10
    int          m_points[kSeriesRacers];       // +0x14
    int          m_lastPoints[kSeriesRacers];   // +0x2C
    char         m_order[kSeriesRacers];        // +0x44 racer index by position
    char         m_lastOrder[kSeriesRacers];    // +0x4A
    int          m_50;                  // +0x50
    int          m_54;                  // +0x54
    bool         m_started;             // +0x58
};

// CStateMachine::SetState is inlined by both task modules: ChangeState in cg1/statemachine.h.

// The front-end flow's "loading" state.
const CgsID kStateLoading = 0x94413FA737AAA797ui64;     // "MFS_LOADINGS"

// Leave the series: back to the front end (0x2D270), or abandon it (0x2D300).
void SeriesFinish();
void SeriesAbort();

extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_seriesInfo IN_OBJECT(g_eventRequest, 0x118, CSeriesInfo **)  // 0x00463C08
#define g_seriesTable IN_OBJECT(g_eventRequest, 0x12c, int (*)[])  // 0x00463C1C


#endif
