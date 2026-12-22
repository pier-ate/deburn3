// Harness driver for src/world/worldstream.cpp.
#include "world/staticworld.h"
#include "cg1/math_001.h"
#include "world/worldstream.h"
#include "game/locks.h"
#include "game/statustable.h"
#include "common/conv.h"
#include "common/pin.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"

static void (*volatile g_fp)();
volatile int g_sink;

CStreamPool   g_streamPool;
SStreamIndex *g_streamIndex;
int           g_streamOwner;
// In the game both lie inside the world object (0x60EA00+...), whose address escapes: take theirs.
SStreamIndex **volatile g_streamIndexAddr = &g_streamIndex;
CWorldStream  g_streams[4];
#pragma comment(linker, "/ALTERNATENAME:?g_worldStreams@@3PAVCWorldStream@@A=?g_streams@@3PAVCWorldStream@@A")
// g_statusTable: plain storage under the CStatusTable symbol (no vtable needed).
__declspec(align(16)) char g_statusTableStorage[0x990];
#pragma comment(linker, "/ALTERNATENAME:?g_statusTable@@3UCStatusTable@@A=?g_statusTableStorage@@3PADA")
CB3Game      g_game;                   // 0x004A71A0 (current, 0x4D5370)
CLink         g_special;                // 0x004D4798
CIdList       g_vehicleList;            // 0x004D2000
CFileDevice  *g_fileDevice;             // 0x004AED9C
CFileDevice **volatile g_fileDeviceAddr = &g_fileDevice;
void CLink::V00() {}
void CLink::V01() {}
void CLink::V02() {}
void CLink::V03() {}
void CLink::V04() {}
void CLink::V05() {}
int  CLink::GetLapCount() { return 0; }
CRaceState    g_raceState;              // 0x0073A184
// 0x18CAF0 (racer=EAX): the section of a racer's stream position
// h5p: the game's body and its callee 0x1AD4A0 only read memory, so Follow keeps m_owner in a register across the call.
bool g_752D80;                          // 0x00752D80
char g_flowPool[0xC50 * 3];             // 0x004CFD70
int  g_numLocalSlots;                   // 0x00731F90
char g_localSlotPool[0x4AD0 * 2];       // 0x00667E90
void *volatile g_racerSectionEscapes[] = {&g_752D80, g_flowPool, &g_numLocalSlots, g_localSlotPool};
// 0x1AD4A0
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    if (!stream->m_18)
        return -1;
    int first = stream->m_4C - 4;
    if (first < 0)
        first += stream->m_numB;
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = stream->m_numB;
        int i = first;
        do {
            slot = i % n;
            if (BlockContains((const SBlockBounds *)((char *)stream->m_blocksB[slot] + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}
int RacerSection(CRacer *racer)
{
    char *r = (char *)racer;
    int index = *(int *)(r + 0x27D0);
    if (r[0x27D9]) {
        if (g_752D80)
            return WorldSectionAt(&g_streams[index], (const CVec4 *)(g_flowPool + index * 0xC50 + 0x30));
        return *(int *)(r + 0x18F4);
    }
    char *slot = index < g_numLocalSlots ? &g_localSlotPool[index * 0x4AD0] : 0;
    return slot[0x216];
}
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
void CMeshBatch::Relocate()
{
    g_sink = g_one << (int)this;
    g_fp();
}
volatile int g_sink2;
void CFixupHeader::Fixup()
{
    g_sink2 = g_one << (int)this;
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
    g_sink2 = x * 3 + x;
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
// 0x1B33A0: this=ESI (used after calls, never written: arrives directly in a callee-saved
// register), name/flags on the stack (pinned), callee-pop because it's a member.
CFile *g_openStreams[4];
volatile int g_numOpenStreams;
CFile *CFileDevice::OpenFile(const char *name, unsigned int flags)
{
    CONV_STACK(name);
    CONV_STACK(flags);
    g_fp();
    if (name[0] == 0 || m_04 == 0)
        return 0;
    g_fp();
    CFile *r = g_openStreams[(g_numOpenStreams + flags) & 3];
    m_status = 3;
    return r;
}
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int) { return 0; }

void BlockCallback(SStreamBlock *block, int slot, void *context)
{
    g_sink = (int)block + slot + (int)context;
}

float g_depth;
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
    g_streams[i].SampleLight(slot, (const CVec4 *)p, &g_light, g_depth);
    if (g_streams[i].QueueNext())
        g_sink = 4;
    // 0x1AD4E6: the B block's bounds (block+0x70) in EAX, the position in ECX
    SStreamBlock *block = g_streams[i].m_blocksB[slot];
    if (BlockContains((SBlockBounds *)((char *)block + 0x70), (CVec4 *)p))
        g_sink = 5;
    // 0x1AA38F / 0x1AAAF1: the pool opened and closed by the world
    if (g_streamPool.Open(g_vehicleList.ids[slot]))
        g_sink = 6;
    g_streamPool.Close();
    // 0x1AA927 / 0x1AA93D
    if (g_streams[i].Follow())
        g_sink = 7;
    g_streams[i].Link();
}
