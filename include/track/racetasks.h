// The race tasks next to CB3ChampionshipChallenge (track/series.h), members of g_game: the single race (vtable 0x3A987C, g_game+0x2E068) and the tournament
// (vtable 0x3AA0F8, g_game+0x2E0D0). Bodies in track/championshipchallenge.cpp and track/tournament.cpp; game/gameobj.cpp constructs both.
#ifndef TRACK_RACETASKS_H
#define TRACK_RACETASKS_H

#include "core/defs.h"       // CgsID

// The single-race task: no stages, so "next" goes back to the front end and "restart" runs the race again. Slots 2-4 and 7 are empty.
class CB3SingleChallenge
{
public:
    virtual void Construct();               // 0x0002D780 reset
    virtual bool Prepare() { return true; }   // start (0x00029800)
    virtual void Release();
    virtual void Destruct();
    virtual void Update();
    virtual void OnEndOfChallenge();               // 0x0002D790 next
    virtual void OnChallengeRestart();               // 0x0002D7A0 restart
    virtual void OnChallengeFinishDriving();

    int m_type;
};

enum { kTourRounds = 5, kTourPlayers = 8 };

// The tournament's base class: the task interface (CChallenge, gamemodes/challenge.h, whose slot 1 here returns a value). It must be derived,
// so that the members start at +4, right behind the vtable pointer, though the class holds __int64s.
class CTaskBase
{
public:
    virtual void Construct() = 0;
};

// The crash tournament on one console: in each round (one crash junction) every player has a turn, and the totals decide.
// With two players at once a turn is a pair of them. LoadRace loads the next turn.
class CB3TurnBasedCrashChallenge : public CTaskBase
{
public:
    virtual void Construct();               // 0x0002D7B0 reset (also slot 2)
    virtual bool Prepare();               // 0x0002D880 start
    virtual void Release();
    virtual void Destruct();               // NullFunction
    virtual void Update();               // NullFunction
    virtual void OnEndOfChallenge();               // 0x0002D9F0 next turn
    virtual void OnChallengeRestart();               // 0x0002DAB0 restart the whole tournament
    virtual void OnChallengeFinishDriving();               // 0x0002D8F0 turn finished

    void Clear();                       // slots 0 and 2 (inline)
    void LoadRace();                    // 0x0002DB60 (this on the stack, ret 4)

    int   m_type;                         // +0x04 CHALLENGETYPE_ (gamemodes/challenge.h), as in all these classes
    CgsID m_events[kTourRounds];        // +0x08
    CgsID m_tracks[kTourRounds];        // +0x30
    int   m_score[kTourPlayers];          // +0x58 the score of the last turn, by player (or pair), like the next two
    int   m_total[kTourPlayers];          // +0x78 the score of all rounds
    char  m_carsCrashed[kTourPlayers];          // +0x98 cars crashed in all rounds; no reader found
    char  m_order[kTourPlayers];          // +0xA0 player by position, the highest total first
    char  m_lastOrder[kTourPlayers];      // +0xA8 the same before the round now played
    unsigned char m_round;              // +0xB0 from 0
    unsigned char m_player;               // +0xB1 whose turn it is, from 0; with two at once the pair
    unsigned char m_numRounds;          // +0xB2
    unsigned char m_numPlayers;           // +0xB3 people, not pairs
    bool  m_started;                    // +0xB4 Prepare has run since the reset
};

// The one instance. CB3Game declares the same memory as crashTournament, with the shorter type of track/crashtournament.h.
#include "core/inobject.h"
#define g_turnBasedChallenge IN_OBJECT(g_game, 0x2e0d0, CB3TurnBasedCrashChallenge *)   // 0x004D5270

#endif
