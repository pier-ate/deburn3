// Harness driver for src/profile/profiles.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "game/savegame.h"
#include "net/netsession_min.h"
#include "gamemodes/savestate.h"
#include <xtl.h>
#include "common/pin.h"
#include "game/c_vt_003aae18.h"

CRaceObj g_race;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile int g_sink;
C_vt_003AAE18 g_vt_3AAE18;         // keeps the vtable (slot 0 = 0x21D50) alive

// 0x18250 StopRumble: mov edi,eax; ...; call 0x21b40; pop edi; ret
void StopRumbleLike(CInput *in)
{
    in->stop[0] = true;
    in->OutputRumble();
}

const char *g_slotDefaultName;
char g_slotNameBuf[64];
const char *g_slotNames[3] = { "a", "b", "c" };
char *g_slotData;
CNetEventSink *g_netEventSink;
int g_netEventArg;
const char *g_nm;
CSaveJob g_job;
CSaveDevice g_saveDevice;
static void (*volatile g_fpS)();
DWORD WINAPI XGetDiskClusterSizeA(LPCSTR p)
{
    const void *volatile esc = p;
    (void)esc;
    g_fpS();
    return 16384 + p[1];
}
PIN_FUNC(XGetDiskClusterSizeA);
void CSaveJob::Init()
{
    m_slot = 3;
    g_fpS();
    m_60 = 0;
    m_5C = (void *)m_bytes;
    m_64 = 0;
}

const unsigned short *g_wname;
char *CopySlotName(const char **name);
void *volatile g_profEscape[] = { &g_slotDefaultName, &g_slotData, &g_job };

extern "C" __declspec(dllexport) void HarnessEntry(CInput *in, int x)
{
    StopRumbleLike(in);
    g_sink = x;
    g_race.input.OutputRumble();
    g_sink = (int)CopySlotName(&g_nm);
    g_job.StartSlot(x, g_wname, 1);
    g_job.Setup();
}
