// p289_vehi stand-ins for 0x18CBC0.
#include "game/locks.h"
#include "app/feloadtask.h"
#include "cg1/audioengine.h"
#include "world/worldstream.h"

static void (*volatile g_fp289)();
extern CLock g_lockOwner2;                     // 0x003FA4D4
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
// esc357: the game body's shape (cg1/audio/audioengine.cpp: owner compare, free, field stores through this);
// the `__asm xor edi, edi` form left this unused (audit regs[-]).
// esc653: the game's body itself (owner guard on g_memHookOwner, hook-table copy, g_onlineFree): 0x18CBC0's
// arena destructor inlines it at the late exits (guard only; buf is known 0, the zeroing stores are dead).
void (*g_onlineFree)(void *mem);        // 0x007593D8
void CFeStreamBuffer::Release()
{
    int *v = (int *)this;
    if (this == g_memHookOwner) {
        *GetOnlineMemHooks() = g_defaultMemHooks;
        g_memHookOwner = 0;
    }
    if (v[1]) {
        g_onlineFree((void *)v[1]);
        v[1] = 0;
    }
    v[2] = 0;
    v[3] = 0;
    v[4] = 0;
    *(char *)this = 0;
}
// 0x1E0E00: the game's body is `mov eax, 0x7593D4; ret`, the live hook table: an object other than the
// g_defaultMemHooks it is overwritten from.
static SOnlineMemHooks g_liveHooks289;  // 0x007593D4
extern "C" SOnlineMemHooks *GetOnlineMemHooks()
{
    g_fp289();
    return &g_liveHooks289;
}
// g_defaultMemHooks not escaped (esc281): the game only reads it (four 16-byte copies), never takes its address;
// escaped, any store through a pointer may write it, so `*GetOnlineMemHooks() = g_defaultMemHooks` loaded and
// stored one dword at a time instead of the game's pipelined copy (0x18CBC0 +0x327).
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_memHookOwner
// esc653: g_streamIndex escaped: the game keeps 0x18CBC0's `idx` copy in a spill slot ([esp+0x18]) across the
// run-list stores instead of re-reading the global (ours rematerialised it from 0x7397B4 when unescaped).
// esc653: g_localOwnerId escaped too: the game re-reads it after TryAcquire (`mov eax,[0x3FA644]`) where an
// unescaped one is CSE'd into EBX for the whole function (199 -> 280 without it).
extern int g_localOwnerId;              // 0x003FA644 (defined in vehiclemodel.drv.cpp)
void *volatile harness_escape289[] = { &g_lockOwner2, &g_lockOther, &g_streamIndex, &g_localOwnerId };
