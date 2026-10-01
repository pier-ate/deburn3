// Task / per-frame object interface (I05: 8 slots, no arguments; family F02).
// docs/research/classes.md section 4.3. Slot names are placeholders.
// TODO(merge): shared across subsystems; the object behind CRaceObj::current->owner (+0x1BC) is one
// of these (e.g. C_vt_003A962C at g_race+0x2E070), so CLink::owner in game/raceobj.h should be a
// CTask*.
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
