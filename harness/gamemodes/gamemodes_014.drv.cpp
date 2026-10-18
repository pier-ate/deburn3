// Harness driver for src/gamemodes/gamemodes_014.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODE98
#include "gamemodes/moderules.standins.h"

C_vt_003A98A0 g_mode;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3GameMode *mode)
{
    if (mode->Slot63())
        g_sink++;
}
