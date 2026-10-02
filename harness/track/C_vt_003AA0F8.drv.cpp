// Harness driver for src/track/C_vt_003AA0F8.cpp. The task's slots are virtual; an instance
// keeps the vtable, and the calls below go through it like the game's.
#include "game/raceobj.h"

// The tournament derives from the I05 task interface (game: CTask, gamemodes/task.h, whose
// slot 1 here returns a value). Deriving matters for the layout: the members start at +4
// right after the base's vtable pointer, though the class holds __int64s.
class CTaskBase
{
public:
    virtual void Slot0() = 0;
};

class CTournament : public CTaskBase
{
public:
    virtual void Slot0();
    virtual bool Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
};

CTournament g_tournament;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CTournament *t)
{
    t->Slot0();
    if (t->Slot1())
        g_sink = 1;
    t->Slot5();
    t->Slot6();
    t->Slot7();
}
