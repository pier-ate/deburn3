// Harness driver for src/vehicle/getposition.cpp.
#include "vehicle/carentity.h"

struct CSlot { char pad[0xC]; CCarEntity *car; char pad2[0x20]; };
CSlot g_slots[8];       // 0x0064B380, stride 0x30
CVec4 g_out;

void Consume(const CVec4 *a, CVec4 *b, CVec4 *c);

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(int i, CVec4 *a, CVec4 *b)
{
    // 0x13FCF6: ecx = slots[i].car; lea eax,[esp+..]; call; push eax
    CVec4 p = g_slots[i].car->GetPosition();
    Consume(&p, a, b);
    CVec4 q = g_slots[i + 1].car->GetPosition();
    Consume(&q, b, a);
}

void Consume(const CVec4 *a, CVec4 *b, CVec4 *c) { g_out = *a; *b = *c; }
#pragma inline_depth()
