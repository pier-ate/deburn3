// CB3FrontEnd: the front-end loader task at 0x004D4008 (vtable 0x3A9E7C, src/app/feloadtask.cpp;
// loads Data/Frontend.txd and Data/stagehed.bin, classes.md). CB3Game::current is compared
// with its address and CB3Game::Set2f0 stores it.
// Moved from include/frontend/fecommon.h; it was also `CThing g_thing` in include/game/raceobj.h.
#ifndef APP_FELOADER_H
#define APP_FELOADER_H

#include "app/stagebase.h"

struct CB3FrontEnd : CStageBase         // slots 5 and 6: the base's
{
    virtual void Reset();               // slot 0, 0x14760
    virtual bool Start();               // slot 1, 0x14860: the front-end load steps
    virtual void Update();              // slot 2, 0x14C80: per-frame movie/audio keep-alive
    virtual void Render();              // slot 3, 0x14D20: clears the screen; the lobby's 3D pass on the car-pick screens
    virtual void Stop();                // slot 4, 0x14D80: leaves the front end (mvploop12)
    virtual void Slot7();               // slot 7, 0x15500: stores 0x19 at +0x238
    bool LoadMovie();                   // 0x14FB0 (this on the stack)
    bool StreamReady();                 // 0x151D0 (this ESI)
    void Func_154A0();                  // 0x154A0
    void StopMovie();                   // 0x152E0 (this on the stack; inlines SetMode(1))
    char pad1C4[0x260 - 0x1C4];
};
#include "core/inobject.h"
#define g_frontEnd IN_OBJECT(g_game, 0x2ce68, CB3FrontEnd *)  // 0x004D4008

#endif
