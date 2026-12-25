// Stand-ins for 0x62BD0 CCarSlots::Func_62BD0: the status locks and the local owner id.
#include "game/locks.h"

extern CLock g_lsTexLocks[];                  // 0x003F9D34..0x003F9DB4
int g_localOwnerId;                     // 0x003FA644
void *volatile g_lsLockEscape[] = { g_lsTexLocks, &g_localOwnerId };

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
