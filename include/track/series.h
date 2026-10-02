// The race series task (vtable 0x003A962C; one instance, the I05 task at g_race+0x2E070) and its
// stage list. track/gamedata.cpp. Placeholder names.
#ifndef TRACK_SERIES_H
#define TRACK_SERIES_H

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

// The race set-up block at CRaceObj::current + 8 (placeholder; CLink in game/raceobj.h keeps
// these bytes opaque).
struct CRaceSetup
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

// CStateMachine::SetState (0x146E0), inlined by both task modules (merge item: the game must have
// it as a header inline; cg1/statemachine.h declares it out of line).
inline void FlowSetState(CStateMachine *sm, CgsID id, int arg)
{
    CState *next = sm->FindState(id);
    if (sm->m_current != next) {
        sm->OnLeave(next, arg);
        CState *prev = sm->m_current;
        sm->m_current = next;
        if (sm->m_clock) {
            sm->m_enterTime = sm->m_clock->m_time;
            if (next)
                next->m_enterTime = sm->m_clock->m_time;
        }
        sm->OnEnter(prev, arg);
    }
}

// The front-end flow's "loading" state.
const CgsID kStateLoading = 0x94413FA737AAA797ui64;     // "MFS_LOADINGS"

// Leave the series: back to the front end (0x2D270), or abandon it (0x2D300).
void SeriesFinish();
void SeriesAbort();

extern CSeriesInfo *g_seriesInfo;       // 0x00463C08
extern int          g_seriesTable[];    // 0x00463C1C


#endif
