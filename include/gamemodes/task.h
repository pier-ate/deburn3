// CTask: the interface of a challenge, what stands above single races and decides what comes after one: a single event, a series of
// races for points (CB3ChampionshipChallenge, track/series.h, at g_game+0x2E070) or the crash tournament on one console, in which
// the players take turns (CB3TurnBasedCrashChallenge, track/tournament.cpp). CStageBase::owner (app/stagebase.h, +0x1BC) points at the one that runs, or is 0.
#ifndef GAMEMODES_TASK_H
#define GAMEMODES_TASK_H

// CTask::type
enum EChallengeType
{
    CHALLENGETYPE_SINGLE           = 0,     // a single event
    CHALLENGETYPE_SERIES           = 1,     // of the World Tour: one race or several for points
    CHALLENGETYPE_CRASH_TOURNAMENT = 2      // the players take turns
};

class CTask
{
public:
    virtual void Construct() = 0;
    virtual void Prepare() = 0;
    virtual void Release() = 0;
    virtual void Destruct() = 0;
    virtual void Update() = 0;
    virtual void OnEndOfChallenge() = 0;
    virtual void OnChallengeRestart() = 0;
    virtual void OnChallengeFinishDriving() = 0;

    int type;                           // +0x04 EChallengeType
};

#endif
