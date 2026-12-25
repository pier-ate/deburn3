// Driver for src/eaonline/netconnidle.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced. (p4x)
#include "eaonline/netconnxbox.h"

extern "C" const char *LobbyGetMachineId(void);

static void IdleProc(void *pData, unsigned int uTick)
{
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    NetConnIdleAdd(IdleProc, 0);
    NetConnIdleDel(IdleProc, 0);
    NetConnIdle();
    NetConnIdleReset();
    LobbyGetMachineId();
}
