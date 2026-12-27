// CTask: the interface of an object that runs a part of the game each frame, such as a race or a tournament (8 virtual
// functions without arguments; docs/research/classes.md section 4.3). CLink::owner (game/raceobj.h, +0x1BC) is one,
// e.g. C_vt_003A962C at g_game+0x2E070.
#ifndef GAMEMODES_TASK_H
#define GAMEMODES_TASK_H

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
};

#endif
