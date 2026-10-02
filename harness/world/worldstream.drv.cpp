// Harness driver for src/world/worldstream.cpp.
#include "world/worldstream.h"
#include "game/locks.h"
#include "game/statustable.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

CStreamPool   g_streamPool;
SStreamIndex *g_streamIndex;
int           g_streamOwner;
CWorldStream  g_streams[4];
// g_statusTable: plain storage under the CStatusTable symbol (no vtable needed).
__declspec(align(16)) char g_statusTableStorage[0x990];
#pragma comment(linker, "/ALTERNATENAME:?g_statusTable@@3UCStatusTable@@A=?g_statusTableStorage@@3PADA")
SLight        g_light;
SPackedLight  g_packed;

// The status-table lock (0x18BB0, this=ECX, id=EDX): the matched game/locks.cpp body.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}

// 0x19B440 (geometry=ECX) and 0x1B02B0 (geometry=ECX), leaves of world/cg1. A shift count homes
// the pointer in ECX.
volatile int g_one = 1;
void FixupGeometry(void *geometry)
{
    g_sink = g_one << (int)geometry;
    g_fp();
}
volatile int g_sink2;
void RegisterGeometry(void *geometry)
{
    g_sink2 = g_one << (int)geometry;
    g_fp();
}
struct CCollMesh
{
    int Query(const void *a, void *b);
};
// 0x1AF980 (this=EDI, a and b on the stack, ret 8)
volatile int g_q1, g_q2;
int CCollMesh::Query(const void *a, void *b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    int x = g_q1;
    g_fp();
    g_sink = ((int *)this)[0];
    g_q2 = ((int *)this)[1] + x;
    return g_sink;
}
// 0x1AFF70 (all on the stack, ret 0x10)
void __stdcall WalkMesh(int mesh, void *fn, void *a, void *b)
{
    CONV_STACK(mesh);
    CONV_STACK(fn);
    CONV_STACK(a);
    CONV_STACK(b);
    g_fp();
    g_sink = mesh + (int)fn + (int)a + (int)b;
}
void BlockCallback(SStreamBlock *block, int slot, void *context)
{
    g_sink = (int)block + slot + (int)context;
}

extern "C" __declspec(dllexport) void HarnessEntry(int i, int slot, char *p)
{
    UnpackLight(&g_packed, &g_light);
    g_streams[i].Reset();
    if (g_streams[i].Start(true, i))
        g_sink = 1;
    g_streams[i].Stop();
    g_sink = g_streams[i].SectionOfB(slot);
    if (g_streams[i].QueryB(slot, p, p + 4))
        g_sink = 2;
    if (g_streams[i].WalkB(slot, (void *)BlockCallback, p, p + 8))
        g_sink = 3;
    g_streams[i].ForEachB(BlockCallback, p);
    if (g_streams[i].QueueNext())
        g_sink = 4;
}
