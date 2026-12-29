// CChallenge: the interface of a challenge, what stands above single races and decides what comes after one: a single event, a series of
// races for points (CB3ChampionshipChallenge, track/series.h, at g_game+0x2E070) or the crash tournament on one console, in which
// the players take turns (CB3TurnBasedCrashChallenge, track/tournament.cpp). CStageBase::owner (app/stagebase.h, +0x1BC) points at the
// one that runs, or is 0.
#ifndef GAMEMODES_CHALLENGE_H
#define GAMEMODES_CHALLENGE_H

// CChallenge::type
enum EChallengeType
{
    CHALLENGETYPE_SINGLE           = 0,     // a single event
    CHALLENGETYPE_SERIES           = 1,     // of the World Tour: one race or several for points
    CHALLENGETYPE_CRASH_TOURNAMENT = 2      // the players take turns
};

class CChallenge
{
public:
    virtual void Construct() = 0;
    virtual void Prepare() = 0;                 // before each event (CStageBase::Prepare)
    virtual void Release() = 0;                 // when the stage is left, not between its races: forgets the series or the tournament
    virtual void Destruct() = 0;
    virtual void Update() = 0;                  // per frame; empty in all three
    virtual void OnEndOfChallenge() = 0;        // the results have been seen: loads the next race or turn, or goes back to the menus
    virtual void OnChallengeRestart() = 0;      // "restart": from the first race or turn
    virtual void OnChallengeFinishDriving() = 0;    // an event is over: counts its points or scores

    int type;                           // +0x04 EChallengeType
};

#endif
