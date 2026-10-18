// Harness driver for src/gamemodes/gamemodes_010.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#include "gamemodes/moderules.standins.h"

C_vt_003A9280 g_mode;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3GameMode *mode)
{
    if (mode->Slot63())
        g_sink++;
}
