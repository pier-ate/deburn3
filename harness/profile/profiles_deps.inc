// Stand-ins for the externals profiles.cpp gained in p78_prof (save slots, net event sink, save
// flows), for harnesses that compile profiles.cpp in as a callee (game_006, profile_003).
// profiles' own driver defines these itself.
#include "game/savegame.h"
#include "net/netsession_min.h"
const char *g_slotDefaultName = "slot";
char g_slotNameBuf[64];
extern const char *const g_slotNames[3] = { "a", "b", "c" };
char g_slotDataBuf[4];
char *g_slotData = g_slotDataBuf;
CNetEventSink *g_netEventSink;
int g_netEventArg;
static void (*volatile g_pdepFp)();
void ResetSaveFlows() { g_pdepFp(); }
void CSaveJob::Start(const unsigned short *name, int resetProfile, int slot)
{
    g_netEventArg = (int)name + resetProfile + slot + (int)this;
    g_pdepFp();
}
