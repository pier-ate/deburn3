// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/world/statictrack.cpp.
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "core/valuedb.h"
#include "app/racetask.h"
#include "world/statictrack.h"
#include "world/staticworld.h"
#include "assets/idlist.h"
#include "game/b3game.h"                // g_race.trackList
#include "game/memoryblock.h"
#include "game/racers.h"
#include "cg1/cgsid.h"
#include "common/conv.h"
#include "common/pin.h"
#include "gamemodes/memorymanagerxbox.h"

extern CValueDB *g_valueDB;             // 0x004A1E94 (defined in statictrack.vdbptr.nogl.cpp)
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
// The three lock slots are 16-byte CLocks (the unit reads ->pad at +8): give each its full size (dds1, from ddc).
// (esc694: world/statictrack.h declares them as CMemoryBlock, so no alias is needed.)
CB3Game g_game;
extern const char *g_cfgPathPrefix;
extern char g_cfgPath[];
static void (*volatile g_fp)();
static volatile int g_sink[4];
static volatile float g_gf;
// g_loadQueue is a member of g_game (address escapes).
extern "C" char g_loadQueueStorage[0x800];
char g_loadQueueStorage[0x800];
#pragma comment(linker, "/alternatename:?g_loadQueue@@3VCLoadQueue@@A=_g_loadQueueStorage")
void *volatile g_bloomEsc[] = { &g_raceState, &g_game.trackList, g_cfgPath, g_loadQueueStorage, &g_memoryManager.mode, &g_memoryManager.m_menuStaticTrack, &g_memoryManager.m_splitStaticTrack, &g_memoryManager.m_raceStaticTrack };

// 0x113F0 CLoadQueue::Cancel: this=ESI, id=EDI (both kept), calls out.
bool CLoadQueue::Cancel(int id)
{
    g_fp();
    g_sink[0] = id + m_head;
    g_fp();
    g_sink[1] = id + m_tail;
    g_sink[2] = m_nextId;
    return m_finished;
}
// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    return 0;
}

// 0x1AEE20 CValueRegistry::RegisterFloat: flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_sink[0] = flags;
    g_sink[1] = (int)group;
    g_sink[2] = (int)name;
    g_fp();
    g_sink[3] = (int)var + (int)cfg + count;
    g_gf = min + max;
}

// 0x18BB0 CMemoryBlock::TryAcquire (matched body).
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

// 0x11240 CLoadQueue::Load: everything on the stack, ret 0x14.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(done);
    CONV_STACK(buffer);
    CONV_STACK(size);
    g_sink[0] = (int)name;
    g_sink[1] = (int)done;
    g_fp();
    return (int)buffer + size + (int)this;
}

// 0x19B4E0 CStaticWorld::Relocate (this=EDI): the real one, in statictrack.world007.cpp.

extern "C" __declspec(dllexport) void HarnessEntry(CB3StaticTrack *b)
{
    ReleaseStaticTrack(b);
    g_sink[2] = PrepareStaticTrack(b);
}
