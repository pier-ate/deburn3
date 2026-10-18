// Harness driver for src/gamemodes/gamemodes_004.cpp.
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#include "gamemodes/moderules.standins.h"

CB3GameMode  g_mode;
CRacerSlot g_racerSlots[8];
int        g_sink;

void CRacerSlotObject::Slot0() {}
void CRacerSlotObject::Slot1() {}
void CRacerSlotObject::Slot2() {}
void CRacerSlotObject::OnBoostRefilled() { g_sink++; }
CRacerSlotObject g_slotObject;

extern "C" __declspec(dllexport) void HarnessEntry(CB3GameMode *mode, CRacer *racer, CModeQuery *q)
{
    int v;
    mode->GetQueryValue(0, q, &v);
    g_sink += v;
    // 0x25623 / 0x256DD: racer in EDX.
    RefillBoost(racer);
    RefillBoost(racer + 1);
}
