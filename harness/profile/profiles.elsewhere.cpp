// (q33x) profiles.cpp's save slot name (records.cpp defines it) and the two functions of other files that are in the class tables of its
// save-flow master.
#include "gamemodes/savestate.h"
#include "gamemodes/saveflow.h"

extern const char *g_slotDefaultName;
extern char g_slotNameBuf[32];
const char *g_slotDefaultName;
char g_slotNameBuf[32];

static volatile int g_peSink;
void CB3MemCardSlaveFSM::Init(int context, const CStateEntry *, CStateClock *) { g_peSink = context; }
void CB3MCSlaveFormattingState::OnMessage(int msg, int, int, int) { g_peSink = msg; }
