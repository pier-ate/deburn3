// Harness driver for src/ai/ai_005.cpp.
#include "ai/aiplanner.h"
#include "ai/aibehaviour.h"
#include "ai/aicar.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "gamemodes/gamemode.h"
#include "common/conv.h"
#include "score/lapdistance.standins.h"

static void (*volatile g_fp)();
static volatile int g_s;
CRaceState g_raceState;
CRacerSlot g_racerSlots[8];
CRandom    g_aiRandom;
int  g_ai3F7290 = -1, g_ai3F72D8 = -1, g_ai3F72C0 = -1;
bool g_aiRandomSeeded;
void *volatile g_pins[] = { &g_aiRandom, &g_raceState };

// 0x175A10: this=ESI (used after calls to the end), ret AL.
bool CAIPlanner::Start175A10()
{
    g_fp();
    m_170 = 1;
    g_fp();
    m_1f3 = 1;
    return m_191;
}
// 0x16C3B0: this=ECX, ret AL.
bool CAILanePicker::Init()
{
    g_s = 1 << (int)this;
    g_fp();
    return g_s != 0;
}
// 0x1788A0: this=EAX, out=ECX, ret XMM0.
float CAIPlannerPath::Direction(CVec4 *out)
{
    g_s = (int)this;
    out->x = 1.0f;
    g_fp();
    return (float)g_s;
}

struct CAIDriverX { char pad[0x1A00]; CAIPlanner planner; };

extern "C" __declspec(dllexport) void HarnessEntry(CAIDriverX *d, int k)
{
    AIResetShared();                                    // 0x170645
    if (!d->planner.InitSteering())                     // 0x1719EB: eax = planner
        return;
    if (k == 1) d->planner.CruiseSteering();
    if (k == 2) d->planner.TargetSteering();
    if (k == 3) d->planner.UpdateAheadOfPlayer();
    if (k == 4) d->planner.UpdateAttack();
}
