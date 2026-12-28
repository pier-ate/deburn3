// CStageBase: the common base of the stages, the big parts of the program of which one runs at a time: the front end, the race
// for one player, split screen, online, and the car viewer. CB3Game::current (g_game+0x2E1D0, also read as g_session) is the one
// that runs, and its `mode` holds the rules of the game mode. The PS2 prototype calls this class CB3GameMode.
//
// The car viewer (vtable 0x3A9154) has only these seven slots; the front end (0x3A9E7C, app/feloader.h) and the race stages
// (CRaceStage, app/racetask.h) add slot 7. The slots have the names of the PS2 prototype.
#ifndef APP_STAGEBASE_H
#define APP_STAGEBASE_H

#include "core/defs.h"                  // CgsID
#include "gamemodes/stagelogic.h"       // the rules of a game mode

class CTask;                            // gamemodes/task.h

class CStageBase
{
public:
    virtual void Construct() = 0;                       // slot 0
    // slot 1: one step of loading; called every frame until it returns true. The base's (0x17450, game/gameobj.cpp) starts the
    // race the stage was set up for. It must stay virtual, although no vtable holds it: the overrides call it qualified.
    virtual bool Prepare();
    virtual void Update() = 0;                          // slot 2
    virtual void Render() = 0;                          // slot 3
    virtual void Release() = 0;                         // slot 4
    virtual bool StartReplay() { return false; }        // slot 5, 0x23C10: starts the replay; false = there is none
    virtual int  GetNumLaps() { return 3; }             // slot 6 (+0x18), 0x17740

    // +0x08: the track, the cars and the files of the race (track/series.h). Not a member: its __int64 would make the class
    // 8-aligned, pad the vptr to 8 bytes and move every field. The same holds for the id.
    __forceinline struct CLinkSetup *Setup() { return (struct CLinkSetup *)(pad004 + 8 - 4); }
    // +0x70: the crash event's id (passed to FindCrashEventIndex by 0x73AE0).
    CgsID      VehicleId() const { return *(const CgsID *)(pad004 + 0x70 - 4); }

    char       pad004[0x1B8 - 4];
    CB3StageLogic *mode;                                // +0x1B8
    CTask     *owner;                                   // +0x1BC the series of races this race belongs to (CB3Game::series), or 0
    bool       reset;                                   // +0x1C0 the next Prepare sets the race up anew
};

#endif
