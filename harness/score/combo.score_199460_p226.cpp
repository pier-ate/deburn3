// p226_score stand-ins for src/score/score.cpp.
#include "ai/aibehaviour.h"

static void (*volatile g_fp226)();
static volatile int g_s226, g_s226b;

// 0x16A830: this=ESI, mode=EAX, caller-pop.
void CAIBehaviour::StartHornSignal(int mode)
{
    g_s226 = mode;
    g_fp226();
    g_s226 = (int)this;
    g_s226b = (int)this;
}
