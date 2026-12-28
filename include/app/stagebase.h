// The common base of the stages, the big parts of the program of which one runs at a time: the front end, the race for one
// player, split screen, online, and the car viewer. CB3Game::current (declared as CLink there) is the one that runs. The car viewer
// (vtable 0x3A9154) has only these seven slots; the front end (0x3A9E7C) and the races (CTaskLink, app/racetask.h) add slot 7.
#ifndef APP_STAGEBASE_H
#define APP_STAGEBASE_H

class CTaskMode;
class CTask;

class CStageBase
{
public:
    virtual void Reset() = 0;                           // slot 0
    virtual bool Start() = 0;                           // slot 1: one step of loading; called every frame until it returns true
    virtual void Update() = 0;                          // slot 2
    virtual void Render() = 0;                          // slot 3
    virtual void Stop() = 0;                            // slot 4
    virtual bool IsFinished() { return false; }         // slot 5, 0x00023C10
    virtual int  GetLapCount() { return 3; }            // slot 6, 0x00017740

    char       pad004[0x1B8 - 4];
    CTaskMode *mode;                                    // +0x1B8 the rules of the game mode (CB3StageLogic, gamemodes/gamemode.h, is the same class)
    CTask     *owner;                                   // +0x1BC the series of races this race belongs to, or 0
    bool       reset;                                   // +0x1C0
};

#endif
