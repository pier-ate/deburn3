// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/gamemodes/gamemodes_006.cpp. (q31x: the mode's other slots are defined in other files.)
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#include "gamemodes/moderules.standins.h"

C_vt_003A9B18 g_mode;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CModeSlotsBase *mode, CRacer *a, CRacer *b)
{
    if (mode->BothKindZero(a, b))
        g_sink++;
}
