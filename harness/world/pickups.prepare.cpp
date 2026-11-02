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
CRoadSeg g_roadSegs[64];                // 0x0060EA2C
const char *g_pickupNames[9] = { "a", "b", "c", "d", "e", "f", "g", "h", "i" };
int g_pickupSplineCount;                // 0x0073A160
// esc329: re-escaped g_pickupSplineCount (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_localOwnerId (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_prepare[] = { &g_lockA, &g_lockB, &g_fileDevice, &g_hudTextures,
    &g_session, &g_trafficSystem, g_trafficPaths, g_roadSegs, g_pickupNames, &g_localOwnerId, &g_pickupSplineCount };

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
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_pfSink = (int)name;
    g_pfp();
    return entries ? entries[0].tex : 0;
}

// 0x17CE70: this=EAX, rec=ECX; realigns its frame.
bool CEnvChannel::Setup(const char *rec)
{
    ALIGN_NEED();
    *(const char *volatile *)&m_00[0x60] = rec;
    g_pfp();
    return true;
}

// 0x158B70 (this=ESI, base=EDX), 0x158CC0 (this=ECX, base=EDX), 0x158DE0 (this=ECX): shortened real bodies.
void CTrackScene::Relocate(int base)
{
    p2C = (char *)((int)p2C + base);
    recsA = (CSceneRec18 *)((int)recsA + base);
    for (int i = 0; i < numRecsA; i++) {
        g_pfp();
        g_pfSink = i + base;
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
