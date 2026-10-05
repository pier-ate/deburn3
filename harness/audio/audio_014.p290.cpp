// p290_audi: stand-ins for the callees of CAudioGame1A90::Func_145F60 (0x145F60).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audio014.h"
#include "audio/audiogame.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"

static void (*volatile g_p290Fp)();
static volatile int g_p290Sink;

CRaceState g_raceState;
CTrafficDriver g_trafficDrivers[64];
unsigned char g_aiNearCarIds[6][25];
unsigned char g_aiNearCarCount[8];
void *volatile harness_escape_p290[] = {&g_raceState, g_trafficDrivers, g_aiNearCarIds, g_aiNearCarCount};

// 0x146FA0: this=EDI (used twice after a call), level on the stack, ret 4.
void CAmbientSlot::UpdateSlot(float level)
{
    CONV_STACK(level);
    g_p290Fp();
    g_p290Sink = m_00;
    g_p290Fp();
    g_p290Sink = m_14 + (int)level;
}

// 0x142690: this=EAX.
void CAmbientLoop::Update()
{
    g_p290Sink = m_00;
    g_p290Fp();
}

// 0x147800: driver=EAX, carId=ECX, racer=EDX, slot=ESI (used twice after a call).
void AssignAmbientSlot(CTrafficDriver *driver, int carId, int racer, CAmbientSlot *slot)
{
    g_p290Sink = (int)driver + carId + racer;
    g_p290Fp();
    g_p290Sink = slot->m_00;
    g_p290Fp();
    slot->m_00 = (int)driver;
}
