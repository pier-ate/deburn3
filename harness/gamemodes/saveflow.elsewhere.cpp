// (q33x) saveflow.cpp defines the save flow, whose class table has this function of gamemode.cpp.
#include "gamemodes/saveflow.h"

static volatile int g_geSink;
void CB3MemCardMasterFSM::Init(int context, const CStateEntry *, CStateClock *) { g_geSink = context; }
