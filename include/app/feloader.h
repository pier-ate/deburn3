// CB3FrontEnd: the front-end loader task at 0x004D4008 (vtable 0x3A9E7C, src/app/feloadtask.cpp;
// loads Data/Frontend.txd and Data/stagehed.bin, classes.md). CB3Game::current is compared
// with its address and CB3Game::Set2f0 stores it.
// Moved from include/frontend/fecommon.h; it was also `CThing g_thing` in include/game/raceobj.h.
#ifndef APP_FELOADER_H
#define APP_FELOADER_H

struct CB3FrontEnd
{
    void Reset();                       // 0x14760 (virtual slot 0 of 0x3A9E7C; this=ECX)
    bool LoadMovie();                   // 0x14FB0 (this on the stack)
    bool StreamReady();                 // 0x151D0 (this ESI)
    bool Start();                       // 0x14860 (virtual slot 1 of 0x3A9E7C; this=ECX): the front-end load steps
    void Slot2();                       // 0x14C80 (virtual slot 2 of 0x3A9E7C; this=ECX): per-frame movie/audio keep-alive
    void Func_154A0();                  // 0x154A0
    void StopMovie();                   // 0x152E0 (this on the stack; inlines SetMode(1))
    void Stop();                        // 0x14D80 (virtual slot 4 of 0x3A9E7C; this=ECX): leaves the front end (mvploop12)
    void Slot7();                       // 0x15500 (virtual slot 7 of 0x3A9E7C; this=ECX): stores 0x19 at +0x238
    char pad[0x260];
};
#include "core/inobject.h"
#define g_frontEnd IN_OBJECT(g_game, 0x2ce68, CB3FrontEnd *)  // 0x004D4008

#endif
