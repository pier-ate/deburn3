// CTask: the interface of an object that runs a part of the game each frame, such as a race or a tournament (8 virtual
// functions without arguments; docs/research/classes.md section 4.3). CLink::owner (game/raceobj.h, +0x1BC) is one,
// e.g. C_vt_003A962C at g_game+0x2E070.
#ifndef GAMEMODES_TASK_H
#define GAMEMODES_TASK_H

class CTask
{
public:
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
    virtual void Slot4() = 0;
    virtual void Slot5() = 0;
    virtual void Slot6() = 0;
    virtual void Slot7() = 0;
};

#endif
