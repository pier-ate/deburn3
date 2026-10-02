// Harness driver for src/app/discerror.cpp.
#include "game/raceobj.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x217A6: lea esi,[ebx+0x706C]; call 0x218A0; mov edx,esi; call 0x18110
    CInput *in = &g_race.input;
    in->InitDevices();
    in->ResetMenus();
}
