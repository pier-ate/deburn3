// Flags case: struct assignment (rep movsd, constant count) and the memcpy intrinsic with a
// variable size (shr 2 / rep movsd / and 3 / rep movsb), on globals.
// 0x2AEA0: no arguments; called once, in tail position, from a bool function.
// TARGET 0x0002aea0 ?ReceiveSnapshot@@
// TARGET 0x00190220 ?Prepare@CSnapshotBuffer@@
// TARGET 0x00018bb0 ?TryAcquire@CLock@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif
#include <string.h>

struct CLock                           // see case07 (0x18BB0, this in ECX, id in EDX)
{
    int busy, owner, limit, value;
    int TryAcquire(int id);
};

NOINL int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id) return 0;
    if (busy != 0) return 0;
    busy = -1;
    return value;
}

struct CSnapHeader                     // 0x60 bytes
{
    int  type;                         // +0x00
    int  state;                        // +0x04
    int  f08;
    char pad[0x14 - 0xc];
    unsigned size;                     // +0x14
    char pad2[0x60 - 0x18];
};

struct CSnapshotBuffer
{
    CSnapHeader hdr;                   // +0x00
    int         f60;
    unsigned    base;                  // +0x64
    unsigned    end;                   // +0x68
    unsigned    highWater;             // +0x6C
    int         f70, f74;
    void       *data;                  // +0x78
    int         f7c, f80;
    bool Prepare();                    // 0x190220, this in ESI
};

CSnapshotBuffer g_snap;                // 0x64B288
CSnapHeader    *g_inHeader;            // 0x4D5144
void           *g_inData;              // 0x4D5148
CLock           g_bufferLock;          // 0x3F9D24
int             g_localOwnerId;        // 0x3FA644

// Stand-in for 0x190220 (its first half, which is all of it): ESI is chosen for `this`
// because the call to TryAcquire clobbers ECX/EDX. With a callee that leaves ECX alone,
// LTCG passes `this` in ECX instead (interprocedural register allocation).
NOINL bool CSnapshotBuffer::Prepare()
{
    if (hdr.state != 1)
        return false;
    f80 = hdr.f08;
    if (data == 0) {
        unsigned p = g_bufferLock.TryAcquire(g_localOwnerId);
        data = (void *)p;
        int limit = g_bufferLock.limit; // loaded here, stored in member order below
        f60 = 0;
        base = p;
        f70 = limit;
        f74 = 0;
        end = p;
        highWater = p;
    }
    return true;
}

// NEAR MISS: everything matches except that the original loads the memcpy source (ESI)
// before the destination (EDI); every variant tried loads EDI first (see
// flags-investigation.md). Writing this as a CSnapshotBuffer method is worse: the harness
// passes `this` in EBX instead of folding it to the constant 0x64B288.
NOINL void ReceiveSnapshot()
{
    g_snap.hdr = *g_inHeader;
    memcpy(g_snap.data, g_inData, g_snap.hdr.size);
    g_snap.Prepare();
    unsigned e = g_snap.base + g_snap.hdr.size;   // via a local: otherwise the add's operands
    g_snap.end = e;                               // are loaded the other way round
    if (e > g_snap.highWater)
        g_snap.highWater = e;
}

struct CNet { char pad[0x48]; bool flag; };
CNet g_net;

extern "C" __declspec(dllexport) bool HarnessEntry(int t)
{
    if (t == 0) {
        g_net.flag = t + 1000 >= (int)g_inHeader->size;
        return false;
    }
    ReceiveSnapshot();
    return true;
}
