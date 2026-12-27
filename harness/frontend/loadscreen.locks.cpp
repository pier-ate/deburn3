// Stand-ins for 0x62BD0 CCarSlots::LoadDirectory: the status locks and the local owner id.
#include "game/locks.h"
#include "gamemodes/memorytable.h"

void *volatile g_lsLockEscape[] = { g_memoryManager.m_loadingScreen, &g_memoryManager.mode };

// 0x18BB0 (game/locks.cpp), this=ECX id=EDX.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}
