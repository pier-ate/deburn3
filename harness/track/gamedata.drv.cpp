// Harness driver for src/track/gamedata.cpp. The series task's slots are virtual; the vtable
// (0x3A962C) references them, so a CSeries object is enough to keep them.
#include "track/series.h"
#include "game/racers.h"


CSeries g_series;
volatile int g_sink;
// CSeries::Abort's body is ICF-folded into SeriesAbort 0x2D300; something address-takes it
// (Slot6 passes this in ECX), so keep it standard thiscall.
void (CSeries::*volatile g_pinAbort)() = &CSeries::Abort;

extern "C" __declspec(dllexport) void HarnessEntry(CSeries *s, int stage, bool undo)
{
    s->Slot7();
    s->Restart(undo);                   // 0x6b9bb: mov al,..; mov edx,..
    s->LoadStage(stage);                // 0x6b634
    s->Slot5();
}
