// Driver for src/eaonline/netconnxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/netconnxbox.h"

static void IdleProc(void *pData, unsigned int uTick)
{
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    NetConnStartup("");
    NetConnClose();
    NetConnStatus('open', 0, 0);
    NetConnShutdown(0);
    NetConnIdleAdd(IdleProc, 0);
    NetConnIdleDel(IdleProc, 0);
    NetConnIdle();
    NetConnIdleReset();
}
