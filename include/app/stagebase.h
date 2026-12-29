// CStageBase: the common base of the stages, the big parts of the program of which one runs at a time: the front end, the race
// for one player, split screen, online, and the car viewer. CB3Game::current (g_game+0x2E1D0, also read as g_session) is the one
// that runs, and its `mode` holds the rules of the game mode. The PS2 prototype calls this class CB3GameMode.
//
// The car viewer (vtable 0x3A9154) has only these seven slots; the front end (0x3A9E7C, app/feloader.h) and the race stages
// (CRaceStage, app/racetask.h) add slot 7. The slots have the names of the PS2 prototype.
#ifndef APP_STAGEBASE_H
#define APP_STAGEBASE_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID
#include "game/racesetup.h"             // which track, cars and files
#include "gamemodes/stagelogic.h"       // the rules of a game mode

class CChallenge;                            // gamemodes/challenge.h
class CEventRequest;                    // game/eventrequest.h

// pack(4): the ids in `setup` are 64 bits wide but the class is only 4-aligned, with no gap behind the vptr.
#pragma pack(push, 4)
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

    // Gives the car slots (g_carSlots) the cars that were chosen.
    void ApplyCars(CEventRequest *request);             // 0x5EA00 (this=EAX, request on the stack; game/eventrecords.cpp)

    int        m_id;                                    // +0x04
    SRaceSetupData setup;                               // +0x08 the race it runs (the front end has none)
    CB3StageLogic *mode;                                // +0x1B8
    CChallenge     *owner;                                   // +0x1BC the series of races this race belongs to (CB3Game::series), or 0
    bool       reset;                                   // +0x1C0 the next Prepare sets the race up anew
};
#pragma pack(pop)
typedef char CStageBase_check[(sizeof(CStageBase) == 0x1C4 && (unsigned)&((CStageBase *)0)->mode == 0x1B8) ? 1 : -1];

// The stage that runs: the same variable as g_game.current, for files that do not include game/b3game.h.
#define g_session IN_OBJECT(g_game, 0x2e1d0, CStageBase **)  // 0x004D5370

#endif
