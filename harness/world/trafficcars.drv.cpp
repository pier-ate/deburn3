// Harness driver for src/world/trafficcars.cpp.
#include "world/roadnet.h"
#include "world/trafficlight.h"
#include "core/inobject.h"
#include "world/trafficsystem.h"
#include "world/trafficnode.h"
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
#include "core/matrix.h"
#include "game/memoryblock.h"
#include "physics/vehiclestats.h"

CTrafficLights g_trafficLights;
CRoadNode     *g_out[4];
int            g_sink;

CTraffic       g_traffic;

struct CWorldStub
{
    char          m_pad[0x117CC];
    CTrafficLight m_lights[32];
    char          m_pad2[0x363AF - 0x117CC - 32 * 0x18];
    unsigned char m_numLights;
};
CWorldStub g_worldStub;

extern "C" __declspec(dllexport) void HarnessEntry(CRoadNetwork *net, const CTrafficPath *j, int pos, float now,
                                                   CTraffic *traffic, CTrafficPath *path, CTrafficCar *car, int k)
{
    // 0x1A0BB0: path and car pushed, result tested.
    CTrafficCar *n = traffic->NearestNeighbour(path, car);
    if (n)
        g_sink += n->path;
    // 0x1A0DF0: param = (float)k + ...; path in EAX.
    CTrafficCar *c = path->CarNear((float)k + car->pathParam);
    if (c)
        g_sink += c->path;

    // 0x1A3532: both lookups on one junction, outputs in locals.
    int pointA, posA, pointB, posB;
    g_out[0] = net->FindLinkAtOrBefore(j, pos, &pointA, &posA);
    g_out[1] = net->FindLinkAfter(j, pos, &pointB, &posB);
    g_sink += pointA + posA + pointB + posB;

    // 0x1A2683: update every light.
    CTrafficLight *light = g_worldStub.m_lights;
    for (int i = 0; i < g_worldStub.m_numLights; i++, light++)
        light->Update(now);
}

// ---- the driver of from trafficsystem.cpp (tools/filemerge.py --move) ----
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
struct SVehicleKey { int lo, hi; };             // fx/fxtypes.h
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8 (rdataconst.h)
extern const float g_k3A3408 = 5000.0f; // 0x003A3408 (rdataconst.h; CVehicleSprings::SetDefaults, f39d)
// DrawLightGlow's (0x1A55D0) glow owner, escaped so LTCG keeps the loads.
extern struct CB3EffectsManager g_effectsManager;  // 0x005A9A00
#define g_corona IN_OBJECT(g_effectsManager, 0, char (*)[0x40])  // 0x005A9A00
void *volatile harness_escape_streak[] = { g_corona };
CMatrix AxisAlignedRotation(const CVec4 &axis, float radians);
void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref);

void __stdcall ReleaseTrafficSystem(void *traffic);   // 0x1A1E10
void UpdateTrafficSystem(void *traffic);            // 0x1A20F0 (traffic=EBX)
CVehicleStats g_vehicleStats[8];            // 0x479560
static volatile int g_unregSink;
static void (*volatile g_unregFp)();
void CVehicleStats::Unregister() { g_unregSink = (int)this; g_unregFp(); }   // 0x134DA0: this=EAX
struct CTrafficWorldView;
void __stdcall StepSectionLoad(CTrafficWorldView *world, float t);   // 0x1A3AE0
static void (*volatile g_fp)();
static volatile float g_fsink;
extern unsigned char gauTrafficSegmentLock8[];
extern unsigned char gau8NextTrafficParam[];
void *volatile harness_escape[] = { &g_laneCars };


// 0x111680: mgr=EAX, car=EBX direct (esc15 recipe: car used twice after a call, never inside the loop; the
// loop's two locals take ESI/EDI, leaving EBX for car).
static int g_rdArr[8];
static volatile int g_rdN;
// A direct call out whose body LTCG sees: like the game's callees it uses EAX/ECX/EDX but no XMM register, so a
// caller can keep XMM values across it (StepLaneSpan keeps its float constants in XMM3-6 across ReleaseCar/Remove).
int g_callOut[3];
void *volatile harness_escape_callout[] = { g_callOut };
__declspec(noinline) void HarnessCallOut() { g_callOut[0] = g_callOut[1] / g_callOut[2] << (g_callOut[0] & 31); }
void RemoveTrafficVehicle(void *mgr, CB3TrafficVehicle *car)
{
    g_sink = *(int *)mgr;
    HarnessCallOut();
    g_sink = *(int *)car;
    int *p = g_rdArr;
    for (int n = g_rdN; n; n--, p++) { HarnessCallOut(); *p = n; }
    g_sink = ((int *)car)[2];
    g_sink = ((int *)car)[3];
}
#define g_trafficVehicleIds IN_OBJECT(g_game, 0x2b268, int (*)[128][2])  // 0x004D2408
#define g_vehicleCrashValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08
void (*volatile g_addfn)(SStreamBlock *, int, CBlockOutlines *) = AddBlockOutline;
int (*volatile g_cmp)(const void *, const void *);

// A CMatrix temporary: its own noinline helper, so HarnessEntry_trafficmodels_19EBA0 keeps an unaligned frame.
static __declspec(noinline) void AxisHelper(CTrafficCar *c, CB3TrafficVehicle *d, int idx)
{
    *(CMatrix *)c = AxisAlignedRotation(*(const CVec4 *)d, (float)idx);
}

struct CTrafficWorldView;
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b);
void __stdcall UpdateRacerSection(int key, CTrafficWorldView *world, float t, int idx);
CTrafficPath *g_findLink;
float g_findDist, g_findPos;

extern "C" __declspec(dllexport) void HarnessEntry_trafficmodels_19EBA0(CTrafficCar *c, CB3TrafficVehicle *d, int side, unsigned short idx)
{
    ReleaseTrafficSystem(&g_trafficSystem);   // 0x1AAB2C: push traffic; call (ret 4)
    UpdateTrafficSystem(&g_trafficSystem);  // 0x1AA83F: traffic=EBX
    g_trafficSystem.ResetAll();   // 0x1A9CF9: this=ESI
    g_trafficSystem.Init();       // 0x1A1A1A: mov eax,esi
    StepSectionLoad((CTrafficWorldView *)&g_trafficSystem, 0.0f);   // 0x1A1B43: push 0; push esi
    g_sink += (int)g_trafficSystem.SpawnOnLink(side, idx, side + 1, side + 2, idx + 3, side + 4, g_findLink, (float)idx, g_findDist, g_findPos,
                                              (unsigned char)side, (unsigned char)idx, (unsigned char)(side + 5));
    c->UpdateFrame();
    c->UpdateSpeed(side, idx != 0, d != 0);   // 0x1A250E: this=EDI, three pushed
    c->Reset();
    g_sink += g_trafficSystem.RandomTrailerLoad();
    g_sink += (int)g_trafficSystem.TakeFreeDriver();
    g_sink += (int)g_trafficSystem.TakeFreeRoute();
    g_sink += g_trafficSystem.TestEdgeBit(side, idx);
    g_trafficSystem.QueueFreeDriver(d);
    g_trafficSystem.QueueRemoved(d);
    c->LeaveLightQueues();
    // 0x1A255D: mov ecx,ebp; call 0x19F3B0
    g_sink += c->SettleOnLane();
    // 0x1A1728: push esi; call 0x1A4260
    g_sink += g_trafficSystem.UpdateModelLoad();
    g_sink += g_trafficSystem.UpdateLoad();   // 0x1AA355: lea eax,[ebp+0x4DE0]; call; test al,al
    d->m_route->LeaveLane();   // 0x1A.. mov eax,[edi+0x114]; call
    {
        // 0x1A8EB8 (TryLink): this=EAX, the out values live in the driver (g_findLink...).
        CTrafficCar *rt = (CTrafficCar *)c;
        g_sink += rt->FindLink(&g_findLink, &g_findDist, &g_findPos, rt->exitSide, (rt->m_flags & ROUTEFLAG_PENDING) != 0);
    }
    UpdateTrafficSections((CTrafficWorldView *)&g_trafficSystem, side, idx);
    UpdateRacerSection(idx, (CTrafficWorldView *)&g_trafficSystem, (float)side, side);   // 0x1A26EC
    g_trafficSystem.FreeRoute(c);
    g_trafficSystem.ReleaseCar(d, side != 0);
    struct SVehicleKey key = { side, idx };
    g_trafficSystem.SetModelCrashValue(key, side + 1);
    CRoadNode *node = (CRoadNode *)d;
    unsigned __int64 ti = node->SpecialVehicleId();
    g_sink += (int)ti + (int)(ti >> 32);
    CSpawnEntry *sw = (CSpawnEntry *)c;
    g_sink += sw->PickColour();
    node->Clear();
    node->m_speeds[0] = node->SpecialVehicleId() != 0;
    g_sink += node->PickKind(side, (float)idx);
    g_sink += (int)node->RandomTime(side, idx, (float)side);
    g_sink += node->CanUse(side, idx, side + 3);
    unsigned char cur;
    g_sink += (int)node->NextTable(side != 0, side, (unsigned char)idx, &cur);
    g_sink += cur;
    node->FillLinks(side, idx);
    {
    }
    node->UpdateLinks(side != 0, idx, side, (float)idx, idx != 0);
    UpdateLaneLink((CTrafficPath *)node, side, c);
    AddBlockOutline((SStreamBlock *)d, side, (CBlockOutlines *)c);
    g_sink += FindBlockAt((const float *)c, (CBlockOutlines *)d);
    ((CB3TrafficSystem *)c)->DrawLightGlow(side, (const CVec4 *)d, (const CVec4 *)node, (const CTrafficRacer *)sw);
    g_fsink = TrafficCarGap((const CTrafficCar *)c, (const CTrafficCar *)d);
    g_fsink = TrafficCarJitter((const CTrafficCar *)c);
    g_fsink = CalcFormationSpeedChange(c);   // 0x19FE03: mov esi,edi
    g_sink += g_trafficSystem.StepRacerSection(side, idx);
    ((CTrafficCar *)c)->PassRoadNode((CTrafficPath *)d, side != 0, idx != 0);
    g_trafficSystem.SetModelCrashValues();
    g_sink += node->Init((const CNodeLinks *)d);
    node->AssignLinkCars(side);
    BuildRouteFrame((const CVec4 *)c, (const CMatrix *)node, (const CMatrix *)d, (CMatrix *)g_trafficVehicleIds, (const CVec4 *)g_vehicleCrashValues);
    AxisHelper(c, d, idx);
    node->RefreshTimes((float)idx, side != 0);
    StartScheduled(node, side, (float)idx);
    node->StartWholeSchedule(side);
    g_sink += (int)PickSpawnEntry(side);
    g_cmp = CompareByFloat4;
    g_cmp = CompareByKeyByte9;
    {
        // 0x1A0A75 (PassRoadNode): this=EDI, four stack arguments; last, so node is dead after the call
        unsigned char dirOut;
        g_sink += node->PickOffset(&dirOut, side, idx, (float *)g_vehicleCrashValues);
    }
}
