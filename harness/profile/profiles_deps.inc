// Stand-ins for the externals profiles.cpp gained in p78_prof (save slots, net event sink, save
// flows), for harnesses that compile profiles.cpp in as a callee (game_006, profile_003).
// profiles' own driver defines these itself.
#include "game/savegame.h"
#include "net/netsession_min.h"
const char *g_slotDefaultName = "slot";
char g_slotNameBuf[64];
const char *g_slotNames[3] = { "a", "b", "c" };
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
// Externals of CSaveJob::Setup (0x21C20).
#include "gamemodes/savestate.h"
#include <xtl.h>
#include "common/pin.h"
CSaveDevice g_saveDevice;
DWORD WINAPI XGetDiskClusterSizeA(LPCSTR p)
{
    const void *volatile esc = p;
    (void)esc;
    g_pdepFp();
    return 16384 + p[1];
}
PIN_FUNC(XGetDiskClusterSizeA);
// CSaveJob::Init (0x18650, this=ESI).
void CSaveJob::Init()
{
    m_slot = 3;
    g_pdepFp();
    m_60 = 0;
    m_5C = (void *)m_bytes;
    m_64 = 0;
}
