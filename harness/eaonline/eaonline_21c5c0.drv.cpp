// Driver for src/eaonline/eaonline_21c5c0.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/eaonline_21c5c0.h"

static void EaTestCb(void *pArg) { (void)pArg; }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    EaLockT lk;
    EaLock(0);
    EaLock(&lk);
    EaUnlock(0);
    EaUnlock(&lk);
    EaCallbackAdd(EaTestCb, &lk);
    EaCallbackRemove(EaTestCb, &lk);
    EaNetSync();
    EaNetPoll();
    EaNetThread();
    EaNetStart(1);
    EaNetStop();
}
