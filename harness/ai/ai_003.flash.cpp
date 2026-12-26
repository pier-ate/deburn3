// Stand-ins for CAIBehaviour::UpdateFlash (0x16A8C0, this=EAX) and TryAttack (0x16A950, this=ESI, result AL),
// the callees of CAIBehaviour::Update (0x169540).
#include "ai/aibehaviour.h"
#include "ai/aituning.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_worldTime

static void (*volatile g_fpFlash)();
static volatile int g_sinkFlash;
static void *volatile g_keepFlash;
