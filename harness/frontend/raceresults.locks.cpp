// Stand-ins for 0x62BD0 CCarSlots::LoadDirectory: the status locks and the local owner id.
#include "game/memoryblock.h"
#include "gamemodes/memorymanagerxbox.h"

void *volatile g_lsLockEscape[] = { g_memoryManager.m_loadingScreen, &g_memoryManager.mode };

// 0x18BB0 (game/memorymanager.cpp), this=ECX id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}
