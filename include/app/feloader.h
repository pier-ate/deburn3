// CB3FrontEnd: the stage that runs the front end (the menus), at 0x004D4008 (vtable 0x3A9E7C, src/app/feloadtask.cpp). It
// loads Data/Frontend.txd and Data/stagehed.bin and plays the movies. CB3Game::current points at it while the menus run.
#ifndef APP_FELOADER_H
#define APP_FELOADER_H

#include "app/stagebase.h"

struct CB3FrontEnd : CStageBase         // slots 5 and 6: the base's
{
    virtual void Reset();               // slot 0, 0x14760
    virtual bool Start();               // slot 1, 0x14860: the front-end load steps
    virtual void Update();              // slot 2, 0x14C80: runs the open movie and its sound
    virtual void Render();              // slot 3, 0x14D20: clears the screen; the lobby's 3D pass on the car-pick screens
    virtual void Stop();                // slot 4, 0x14D80: leaves the front end
    virtual void StartReplay();               // slot 7, 0x15500: stores 0x19 at +0x238
    bool LoadMovie();                   // 0x14FB0 (this on the stack)
    bool StreamReady();                 // 0x151D0 (this ESI)
    void CloseMovie();                  // 0x154A0
    void StopMovie();                   // 0x152E0 (this on the stack; inlines SetMode(1))
    // The movie's own fields are in SFeLoaderData (app/feloadtask.h).
    char pad1C4[0x22C - 0x1C4];
    unsigned m_movieClock;              // +0x22C ms, the movie's CXmvMovie::m_frameClock
    char pad230[2];
    bool m_worldMapMoving;                         // +0x232 (0x004D423A) the movie's CXmvMovie::m_62; the world map sets it while its pictures move
    char pad233;
    bool m_profileResetPending;         // +0x234 (0x004D423C) no profile has been loaded or made yet: the main menu goes back to the search for a saved game
    bool m_saveFromStart;               // +0x235 (0x004D423D) the autosave was left from its first step
    char pad236[0x238 - 0x236];
    int  m_loadState;                   // +0x238 step of Start and Stop
    int  m_movieState;                  // +0x23C (0x004D4244) step of the movie; 0x18: closed
    int  m_movieNumber;                 // +0x240 (0x004D4248) which movie
    char pad244[0x260 - 0x244];
};
typedef char CB3FrontEnd_check[(sizeof(CB3FrontEnd) == 0x260 && (unsigned)&((CB3FrontEnd *)0)->m_movieNumber == 0x240) ? 1 : -1];
#include "core/inobject.h"
#define g_frontEnd IN_OBJECT(g_game, 0x2ce68, CB3FrontEnd *)  // 0x004D4008

#endif
