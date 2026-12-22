// Stand-ins and globals for CB3GameData::Prepare (0x18B250).
#include "common/conv.h"
#include "common/align.h"
#include "world/worldenv.h"
#include "world/trafficnet.h"
#include "world/trafficlight.h"
#include "ai/airoad.h"
#include "track/texdict.h"
#include "hud/hudwidget.h"
#include "game/locks.h"
#include "core/loadqueue.h"
#include "vehicle/netsnapshot.h"
#include "camera/trackscene.h"
#include "camera/trackdata.h"

static void (*volatile g_pfp)();
volatile int g_pfSink;

CLock g_lockA;                          // 0x003FA4C4
CLock g_lockB;                          // 0x003FA004
int g_localOwnerId;                     // 0x003FA644
CFileDevice *g_fileDevice;              // 0x004AED9C
CTexDict *g_hudTextures;                // 0x004D1FE0
CSnapSession *g_session;                // 0x004D5370
CB3TrafficSystem g_trafficSystem;           // 0x006137E0
CTrafficPath g_trafficPaths[64];        // 0x0060EC2C
// h12c: the road segments (+0x2C) and the pickup state (+0x12B764) are fields of the world object.
class CB3World { public: char m_bytes[0x12B764 + 0x28]; };
CB3World g_world;                       // 0x0060EA00
const char *g_pickupNames[9] = { "a", "b", "c", "d", "e", "f", "g", "h", "i" };
int g_pickupSplineCount;                // 0x0073A160
// esc329: re-escaped g_pickupSplineCount (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_localOwnerId (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_prepare[] = { &g_lockA, &g_lockB, &g_fileDevice, &g_hudTextures,
    &g_session, &g_trafficSystem, g_trafficPaths, &g_world, g_pickupNames, &g_localOwnerId, &g_pickupSplineCount };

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

// 0x1B33A0: this=ESI, path/flags on the stack (ret 8).
CFile *g_openResult;
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CONV_STACK(path);
    CONV_STACK(flags);
    g_pfSink = m_numFiles;
    g_pfp();
    m_status = (int)path + flags;
    return g_openResult;
}
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int) { return 0; }

// 0x2DDF0: this=ESI, name on the stack (ret 4).
// esc355: the real body (track_006.cpp) over a naked _stricmp (loadscreen.wstring.cpp's); the opaque form
// came out this on the stack, ret 8 (standinaudit DIFF:regs+ret).
extern "C" __declspec(naked) int __cdecl _stricmp(const char *a, const char *b)
{
    __asm
    {
        mov     ecx, [esp + 4]
        mov     edx, [esp + 8]
    again:
        mov     al, [ecx]
        cmp     al, [edx]
        jne     done
        inc     ecx
        inc     edx
        test    al, al
        jne     again
    done:
        sbb     eax, eax
        // esc496: the CRT's _stricmp is outside LTCG, so its callers keep no XMM value across it (esc494)
        xorps   xmm0, xmm0
        xorps   xmm1, xmm1
        xorps   xmm2, xmm2
        xorps   xmm3, xmm3
        xorps   xmm4, xmm4
        xorps   xmm5, xmm5
        xorps   xmm6, xmm6
        xorps   xmm7, xmm7
        ret
    }
}
CTexture *CTexDict::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CTexture *t = entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}

// 0x17CE70: this=EAX, rec=ECX; realigns its frame.
bool CEnvChannel::Setup(const char *rec)
{
    ALIGN_NEED();
    *(const char *volatile *)&m_00[0x60] = rec;
    g_pfp();
    return true;
}

// 0x158B70 (this=ESI, base=EDX), 0x158CC0 (this=ECX, base=EDX), 0x158DE0 (this=ECX): real bodies
// (camera_005.cpp). esc355: 0x158B70 and its callee 0x158D10 (this=EAX, base=EDX) in full; the shortened
// 0x158B70 came out base=EBX (standinaudit DIFF:regs).
void CTrackSceneItem::Relocate(int base)
{
    p00 = (char *)((int)p00 + base);
    p34 = (char *)((int)p34 + base);
    p14 = (char *)((int)p14 + base);
    p18 = (char *)((int)p18 + base);
    p20 = (char *)((int)p20 + base);
    p24 = (char *)((int)p24 + base);
    p08 = (char *)((int)p08 + base);
    p0C = (char *)((int)p0C + base);
    p2C = (char *)((int)p2C + base);
    p30 = (char *)((int)p30 + base);
    p10 = (char *)((int)p10 + base);
    recs = (CSceneRec14 *)((int)recs + base);
    for (int i = 0; i < numRecs; i++) {
        CSceneRec14 &r = recs[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
        r.c = (char *)((int)r.c + base);
    }
    p04 = (char *)((int)p04 + base);
    p28 = (char *)((int)p28 + base);
    refs = (CSceneRec0C *)((int)refs + base);
    for (int i = 0; i < numRefs; i++)
        refs[i].a = (char *)((int)refs[i].a + base);
}
void CTrackScene::Relocate(int base)
{
    p2C = (char *)((int)p2C + base);
    recsA = (CSceneRec18 *)((int)recsA + base);
    for (int i = 0; i < numRecsA; i++) {
        CSceneRec18 &r = recsA[i];
        r.c = (char *)((int)r.c + base);
        r.d = (char *)((int)r.d + base);
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
    }
    recsB = (CSceneRec10 *)((int)recsB + base);
    for (int i = 0; i < numRecsB; i++) {
        CSceneRec10 &r = recsB[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
    }
    p44 = (char *)((int)p44 + base);
    items = (CTrackSceneItem *)((int)items + base);
    for (int i = 0; i < numItems; i++)
        items[i].Relocate(base);
    p54 = (char *)((int)p54 + base);
    p60 = (char *)((int)p60 + base);
    p6C = (char *)((int)p6C + base);
    p78 = (char *)((int)p78 + base);
    p84 = (char *)((int)p84 + base);
    p90 = (char *)((int)p90 + base);
    pAC = (char *)((int)pAC + base);
    p9C = (char *)((int)p9C + base);
    recsC = (CSceneRecB18 *)((int)recsC + base);
    for (int i = 0; i < numRecsC; i++) {
        CSceneRecB18 &r = recsC[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
        r.c = (char *)((int)r.c + base);
    }
}

void CTrackSplines::Relocate(int base)
{
    recs = (CSplineRec *)((int)recs + base);
    p04 = (char *)((int)p04 + base);
    for (int i = 0; i < numRecs; i++) {
        CSplineRec &r = recs[i];
        r.a = (char *)((int)r.a + base);
        r.b = (char *)((int)r.b + base);
        r.c = (char *)((int)r.c + base);
        recs[i].owner = p04;
    }
}

void CTrackData::Relocate()
{
    entries = (CTrackEntry *)((char *)this + (int)entries);
    table18 += (int)this;
    table1C += (int)this;
    table20 += (int)this;
    for (int i = 0; i < numEntries; i++) {
        CTrackEntry *e = &entries[i];
        e->a = (char *)e + (int)e->a;
        e->b += (int)e;
        e->c += (int)e;
    }
}
