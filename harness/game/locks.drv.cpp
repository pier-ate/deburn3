// Harness driver for src/game/locks.cpp: call sites shaped like the originals.
#include "game/locks.h"
#include "game/statustable.h"
#include "common/pin.h"

// The game reaches TryLock and Update as virtuals (thiscall); pin them so LTCG keeps it.
typedef int (CStatusTable::*PFN_TryLock)(int, int);
PIN_METHOD(CStatusTable, TryLock, PFN_TryLock);
typedef void (CStatusTable::*PFN_Update)();
PIN_METHOD(CStatusTable, Update, PFN_Update);

CStatusTable g_statusTable;             // 0x3F9CC0
CLock g_locks[4];
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CStatusTable *t, int type, int i)
{
    SwitchSaveFlow();                           // 0x7de28
    NotifyMenuFlow(0, 0x30);                    // 0x227c7: push 0x30; xor edx,edx
    if (g_locks[i].TryAcquire(type))            // 0x148ea
        g_sink = 1;
    if (g_statusTable.SetMode(0))               // 0x14898: xor ecx,ecx; mov eax,0x3f9cc0
        g_sink = 2;
    g_sink = t->TryLock(type, i);
    t->Update();
}
