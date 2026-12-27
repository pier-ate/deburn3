// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/gamemodes/bothplayers.cpp. (q31x: the mode's other slots are defined in other files.)
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#include "gamemodes/moderules.standins.h"

CB3Offline2PRoadRageLogic g_mode;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CModeSlotsBase *mode, CRacer *a, CRacer *b)
{
    if (mode->UseTakedownCamera(a, b))
        g_sink++;
}
