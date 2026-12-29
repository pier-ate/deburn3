// Harness driver for src/game/memorymanager.cpp: call sites shaped like the originals.
#include "game/memoryblock.h"
#include "game/memorymanager.h"
#include "gamemodes/savestate.h"
#include "common/pin.h"
#include "gamemodes/memorymanagerxbox.h"

// The game reaches AcquireBlock and Update as virtuals (thiscall); pin them so LTCG keeps it.
typedef int (CB3MemoryManager::*PFN_TryLock)(int, int);
PIN_METHOD(CB3MemoryManager, AcquireBlock, PFN_TryLock);
typedef void (CB3MemoryManager::*PFN_Update)();
PIN_METHOD(CB3MemoryManager, Update, PFN_Update);

__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CB3MemoryManager g_baseTable;               // p8x: only for the base's vtable, which names the targets
CMemoryBlock g_locks[4];
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CB3MemoryManager *t, int type, int i)
{
    RestartSave();                           // 0x7de28
    NotifyMenuFlow(0, 0x30);                    // 0x227c7: push 0x30; xor edx,edx
    if (g_locks[i].TryAcquire(type))            // 0x148ea
        g_sink = 1;
    if (g_memoryManager.SetMode(0))               // 0x14898: xor ecx,ecx; mov eax,0x3f9cc0
        g_sink = 2;
    g_sink = t->AcquireBlock(type, i);
    t->Update();
}

// ---- the driver of game_007.cpp until q2x (tools/filemerge.py) ----
struct CModeStatus : CB3MemoryManager
{
    char m_pad[0x99c - sizeof(CB3MemoryManager)];
    int  m_99c;
    char m_pad2[0x9ac - 0x9a0];
    int  m_9ac;

    virtual void ReleaseBlock(int type, int index)
    {
        switch (type) {
        case 30:
            if (mode == 2)
                m_9ac = kBlockGivenBack;
            else
                m_99c = kBlockGivenBack;
            return;
        }
        CB3MemoryManager::ReleaseBlock(type, index);
    }
};

CModeStatus g_status;

extern "C" __declspec(dllexport) void HarnessEntry_game_007(CB3MemoryManager *t, int type, int i)
{
    t->ReleaseBlock(type, i);
}
