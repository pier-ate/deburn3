// (q33x) gamemodes_001.cpp defines the save flow, whose class table has this function of C_vt_003AAE48.cpp.
#include "gamemodes/saveflow.h"

static volatile int g_geSink;
void C_vt_003AAE28::Init(int context, const CStateEntry *, CStateClock *) { g_geSink = context; }
