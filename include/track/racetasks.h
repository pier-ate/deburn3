// The race tasks next to CSeries (track/series.h), members of g_game: the single race (vtable 0x3A987C, g_game+0x2E068) and the tournament
// (vtable 0x3AA0F8, g_game+0x2E0D0). Bodies in track/gamedata.cpp and track/C_vt_003AA0F8.cpp; game/gameobj.cpp constructs both (q28x: moved
// here from their files). Placeholder names.
#ifndef TRACK_RACETASKS_H
#define TRACK_RACETASKS_H

#include "core/defs.h"       // CgsID

// The single-race task: no stages, so "next" and "restart" just leave. Slots 2-4 and 7 are empty.
class CSingleRace
{
public:
    virtual void Slot0();               // 0x0002D780 reset
    virtual bool Slot1() { return true; }   // start (folded into the modes' `return true`, 0x00029800)
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();               // 0x0002D790 next
    virtual void Slot6();               // 0x0002D7A0 restart
    virtual void Slot7();

    int m_04;
};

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

    void Clear();                       // slots 0 and 2 (inline)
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

#endif
