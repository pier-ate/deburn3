// p289_vehi stand-ins for 0x18CBC0.
#include "game/locks.h"
#include "app/feloadtask.h"
#include "cg1/audioengine.h"
#include "world/worldstream.h"

static void (*volatile g_fp289)();
CLock g_lockOwner2;                     // 0x003FA4D4
CLock g_lockOther;                      // 0x003FA014
CFeStreamBuffer *g_memHookOwner;        // 0x004A1ED8
SOnlineMemHooks g_defaultMemHooks;      // 0x004A1BC0
SStreamIndex *g_streamIndex;            // 0x007397B4

// 0x18BB0: this=ECX, id=EDX.
// esc77: the game's leaf body (src/game/locks.cpp, MATCH); the old g_fp289 stand-in took this=EAX/id=ESI.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}
// 0x1C9600: this=ESI.
void CFeStreamBuffer::Release()
{
    __asm xor edi, edi
    g_fp289();
}
// 0x1E0E00
extern "C" SOnlineMemHooks *GetOnlineMemHooks()
{
    g_fp289();
    return &g_defaultMemHooks;
}
void *volatile harness_escape289[] = { &g_lockOwner2, &g_lockOther, &g_memHookOwner, &g_defaultMemHooks };
