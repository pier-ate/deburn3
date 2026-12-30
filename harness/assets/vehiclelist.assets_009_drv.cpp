// The driver of assets_009.cpp before the merge (q22x): call sites of FindCrashEventChallengeGroup 0x157850.
#include "assets/progressiondata.h"

static volatile int g_sink009;
CChallengeGroup *FindCrashEventChallengeGroup(int index);

struct CRaceCarSlot { char pad[0x495]; char car; };

extern "C" __declspec(dllexport) void HarnessEntry_assets_009(CRaceCarSlot *c, int other)
{
    // 0x1e3a9: push (char)car; call; push other; mov edi,eax; call; add esp,8
    CChallengeGroup *a = FindCrashEventChallengeGroup(c->car);
    CChallengeGroup *b = FindCrashEventChallengeGroup(other);
    g_sink009 = a == b;
}
