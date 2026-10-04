// Harness driver for src/world/trackbloom.cpp.
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "core/valuedb.h"
#include "app/racetask.h"
#include "world/trackbloom.h"
#include "common/conv.h"
#include "common/pin.h"

CValueDB *g_valueDB;                    // 0x004A1E94
int       g_localOwnerId;               // 0x003FA644
int       g_3FA5F4, g_3FA154, g_3F9E34;
static void (*volatile g_fp)();
static volatile int g_sink[4];
// g_loadQueue is a member of g_race (address escapes).
extern "C" char g_loadQueueStorage[0x800];
char g_loadQueueStorage[0x800];
#pragma comment(linker, "/alternatename:?g_loadQueue@@3VCLoadQueue@@A=_g_loadQueueStorage")
void *volatile g_bloomEsc[] = { g_loadQueueStorage, &g_localOwnerId, &g_3FA5F4, &g_3FA154, &g_3F9E34 };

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

extern "C" __declspec(dllexport) void HarnessEntry(CTrackBloom *b)
{
    ResetTrackBloom(b);
}
