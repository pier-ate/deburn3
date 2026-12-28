// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/gamemodes/crashturnsresult.cpp. (q31x: the mode's other slots are defined in other files.)
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#include "gamemodes/moderules.standins.h"
#include "common/conv.h"
#include "gamemodes/racestats.h"

void *volatile harness_escape[] = { &g_raceState };

// 0x197750 stand-in: result=EAX (copied to EDI), progress on the stack, ret 4; uses EBX/EBP/ESI.
static void (*volatile g_fp)();
const CRaceResult *volatile g_lastResult;
void __stdcall HandleCrashStart(const CRaceResult *result, CRaceProgress *progress)
{
    CONV_STACK(progress);
    g_lastResult = result;
    g_fp();
    if (g_lastResult)
        ((char *)progress)[0x11F] = 1;
}

CB3Offline2PCrashPartyLogic g_mode;
CRaceResult   g_result;
int           g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3StageLogic *mode, CRacer *racer)
{
    mode->OnCrashStart((CCarEntity *)racer, &g_result);
    g_sink++;
}
