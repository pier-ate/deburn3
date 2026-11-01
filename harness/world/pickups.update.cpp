// Stand-ins for CB3GameData::Update's callees (0x18BC90) and its globals.
#include "common/conv.h"
#include "world/worldenv.h"
#include "game/racers.h"
#include "debug/entitymgr.h"

CRaceState g_raceState;
float g_worldTime;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_raceState
void *volatile harness_escape_pickups_update[] = {&g_worldTime};
static void (*volatile g_upFp)();
volatile int g_upSink;
volatile float g_upF;

// 0x17C170: this and time on the stack, ret 8.
void CEnvSlot::Update(float time)
{
    CONV_STACK_THIS();
    CONV_STACK(time);
    g_upF = time;
    g_upFp();
    g_upSink = m_00;
}

// 0x17D0F0: this=EAX, a/b/numRacers on the stack, ret 0xC.
float *volatile g_upP;
void CEnvChannel::Update(float *a, float *b, int numRacers)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(numRacers);
    g_upSink = m_60;
    g_upFp();
    g_upP = a;
    g_upP = b;
    *a = 1.0f;
    *b = 2.0f;
    g_upSink = numRacers;
}
