// Stand-ins for CAIBehaviour::UpdateFlash (0x16A8C0, this=EAX) and TryAttack (0x16A950, this=ESI, result AL),
// the callees of CAIBehaviour::Update (0x169540).
#include "ai/aibehaviour.h"

static void (*volatile g_fpFlash)();
static volatile int g_sinkFlash;
static void *volatile g_keepFlash;

void CAIBehaviour::UpdateFlash()
{
    g_sinkFlash = (int)this;
    g_fpFlash();
}

bool CAIBehaviour::TryAttack()
{
    g_fpFlash();
    g_keepFlash = this;
    g_sinkFlash = (int)this + 4;
    return g_sinkFlash != 0;
}
