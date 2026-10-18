// Harness driver for src/gamemodes/gamemodes_006.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#include "gamemodes/moderules.standins.h"

CGameModeB g_mode;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3GameMode *mode, CRacer *a, CRacer *b)
{
    if (mode->BothKindZero(a, b))
        g_sink++;
}
