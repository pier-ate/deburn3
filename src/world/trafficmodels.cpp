// The traffic system (CB3TrafficSystem): the pools of traffic vehicles and lane records (CTrafficCar), spawning, routes over the
// road nodes, junctions and traffic lights, and which road sections are active around the players.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorytable.h"

// The body of CTrafficCar::Reset, also expanded inline by CB3TrafficSystem::ResetAll (0x1A10E0).
static __forceinline void ResetCarFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->gapTable = 0;
    c->gapTableSlot = 0xFF;
    c->path = 0xFF;
    c->behind = 0xFF;
    c->ahead = 0xFF;
    c->speedMps = 0.0f;
    c->laneSpeed = 0.0f;
    c->gapAhead = 0.0f;
    c->pathParam = 0.0f;
    c->laneOffset = 0.0f;
    c->stepLength = 0.0f;
    c->panicSpeedChange = 0.0f;
    c->frontZ = 5.0f;
    c->rearZ = -5.0f;
    c->m_flags = flags;
    c->driverIndex = 0xFF;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->followDistance = 5.0f;
    c->type = 0;
    c->speedChange = 0.0f;
    c->m_owner = 0xFF;
    c->m_24 = 0.0f;
    c->exitSide = 0;
    c->m_48 = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}

// ---------------------------------------------------------------------------------------------
// CB3TrafficSystem

// FUNCTION: 0x001a3ea0
// Resets the traffic system: reseeds its random generator, links the 254 driver and car pool entries into free lists, and
// clears the per-racer tables, removed ring, lane mask and edge bits. The seeds must stay written through their own pointer.
void CB3TrafficSystem::Init()
{
    {
        int *seedState = &m_seedA;               // {a, b}
        seedState[1] = 0x02B9D6F8;
        seedState[0] = (int)0xFD462907;
    }
    m_nextSectionTime = 0.0f;
    m_nextSectionSlice = 0;
    m_nextSectionLap = 0;
    for (int i = 0; i < 2; i++) {
        m_spansLeft[i] = 0;
        m_racerSection[i] = 0;
    }
    m_pendingHead = (CB3TrafficVehicle *)m_drivers[0];
    m_maxDrivers = 0;
    m_numPending = 0;
    m_numNodes = 0;
    m_363AE = 0;
    m_numLights = 0;
    m_363B0 = 0;
    m_section = 0;
    m_movingForward = 1;
    for (int driverIdx = 0; driverIdx < 254; driverIdx++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)m_drivers[driverIdx];
        if (driverIdx < 253) {
            driver->m_next = (int)(driver + 1);
        } else {
            driver->m_next = 0;
            m_pendingTail = driver;
        }
    }
    m_removedHead = 0;
    m_removedTail = 0;
    for (int ringIdx = 0; ringIdx < 0x20; ringIdx++)
        m_removedRing[ringIdx] = 0;
    m_routeCursor = (CTrafficCar *)m_cars[0];
    m_pad36398 = 0;
    m_removedRingPos = 0;
    for (int carIdx = 0; carIdx < 254; carIdx++) {
        if (carIdx < 253)
            ((CTrafficCar *)m_cars[carIdx])->behind = (unsigned char)(carIdx + 1);
    }
    for (int i = 0; i < 8; i++)
        m_freeDrivers[i] = 0;
    for (int i = 0; i < 8; i++)
        m_freeRoutes[i] = 0;
    for (int i = 0; i < 8; i++)
        m_controlledGlows[i] = 0;
    for (int racer = 0; racer < 6; racer++) {
        m_numInRange[racer] = 0;
        m_numAiNearCars[racer] = 0;
        m_numNearCars[racer] = 0;
        for (int carIdx = 0; carIdx < 254; carIdx++) {
            m_racerDist[racer][carIdx] = 0.0f;
            m_racerFlag[racer][carIdx] = 0;
        }
        memset(m_aiNearCarIds[racer], 0, sizeof(m_aiNearCarIds[racer]));
        memset(m_nearCarIds[racer], 0, sizeof(m_nearCarIds[racer]));
    }
    m_laneMask = g_trafficLaneMask;
    m_sectionWindow = 0;
    for (int remaining = 0x3E80, byteIdx = 0; remaining; remaining--, byteIdx++)
        m_laneMask[byteIdx] = 0xFF;
    memset(g_edgeBits, 0, 4000);
}

// FUNCTION: 0x001a30b0
unsigned char CB3TrafficSystem::RandomLane()
{
    m_seedA = (m_seedA << 16) + (m_seedA >> 16);
    m_seedA += m_seedB;
    m_seedB += m_seedA;
    unsigned char r = (unsigned)m_seedA % 3;
    switch (r) {
    case 0:
        return m_laneChoice[0];
    case 1:
        return m_laneChoice[1];
    }
    return m_laneChoice[2];
}

// FUNCTION: 0x001a38f0
// Takes the first free vehicle from the pool, or returns 0.
CB3TrafficVehicle *CB3TrafficSystem::PopPending()
{
    CB3TrafficVehicle *d = m_pendingHead;
    if (!d)
        return 0;
    m_pendingHead = (CB3TrafficVehicle *)d->m_next;
    d->m_next = 0;
    SetSlotBit(m_freeDrivers, d->m_index);
    m_numPending++;
    d->m_flags |= 1;
    if (m_pendingHead == 0)
        m_pendingTail = 0;
    return d;
}

// FUNCTION: 0x001a3a10
CTrafficCar *CB3TrafficSystem::AdvanceRouteCursor()
{
    CTrafficCar *c = m_routeCursor;
    if (!c)
        return 0;
    m_routeCursor = GetTrafficCar(c->behind);
    c->Reset();
    SetSlotBit(m_freeRoutes, c->index);
    c->m_flags |= CARFLAG_FREE;
    return c;
}

// FUNCTION: 0x001a4150 ?TestEdgeBit@CB3TrafficSystem@@QAE_NHG@Z
// Whether a lane edge is marked as active for one of the two players: g_edgeBits holds a pair of bits per edge. Must stay
// `extern inline` (RunLink 0x1A6070 needs it), with the shift built in steps in bytes.
extern inline __declspec(noinline) bool CB3TrafficSystem::TestEdgeBit(int side, unsigned short index)
{
    if (m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    if (bits & mask)
        return true;
    return false;
}

// FUNCTION: 0x001a3970
void CB3TrafficSystem::ReleaseCar(CB3TrafficVehicle *car, bool restart)
{
    if (g_trafficFrozen2)
        QueueRemoved(car);
    else
        QueuePending(car);
    if ((!(car->m_flags & 4) || car->m_type == 8) && !(car->m_flags & 2) && restart)
        RemoveTrafficVehicle(&g_driverMgr, car);
    car->m_leader = 0;
    car->m_trailer = 0;
    ClearSlotBit(m_freeDrivers, car->m_index);
    car->m_flags &= ~1;
}

// FUNCTION: 0x001a3a80
void CB3TrafficSystem::FreeRoute(CTrafficCar *route)
{
    route->Reset();
    route->behind = m_routeCursor->index;
    m_routeCursor = route;
    ClearSlotBit(m_freeRoutes, route->index);
    route->m_flags &= ~CARFLAG_FREE;
}

// ---------------------------------------------------------------------------------------------
// Staged loading of one road section (0x1A3AE0). The state machine runs one stage per call.

// One 6-byte lane point of a section's list (read by 0x1A3470).
struct CLaneSpan
{
    short a, b;                         // +0x00, +0x02
    unsigned char path;                 // +0x04
    unsigned char kind;                 // +0x05
};
// One 0x58-byte record of the level's section table (CTrafficDataEx +0x4C/+0x50): per stage, the arrays it hangs
// onto the world's nodes, lights and lane table.
struct CLoadSection
{
    CLaneSpan     *spans;               // +0x00 stage 1: lane spans stepped one per call
    float         *nodeValues;          // +0x04 stage 2: 4 bytes each
    unsigned char *valueNode;           // +0x08 stage 2
    unsigned char *valueLink;           // +0x0C stage 2
    char          *times;               // +0x10 stage 3: 0x1C bytes each
    unsigned char *timesNode;           // +0x14
    unsigned char *timesGroup;          // +0x18
    CDistanceTable *tables;             // +0x1C stage 4
    unsigned char *tableNode;           // +0x20
    unsigned char *tableGroup;          // +0x24
    char          *laneInfos;           // +0x28 stage 5: 0x48 bytes each
    unsigned char *laneIndex;           // +0x2C
    CLightTiming  *lightTimings;        // +0x30 stage 0: 0x10 bytes each
    unsigned char *lightIndex;          // +0x34
    char          *events;              // +0x38 stage 6: 0xC bytes each (+0xA node, +0xB link)
    int            numEvents;           // +0x3C
    int            numValues;           // +0x40
    int            numTimes;            // +0x44
    int            numTables;           // +0x48
    float          carTime;             // +0x4C
    unsigned short startSlice;                // +0x50
    unsigned char  startLap;                // +0x52
    unsigned char  numSpans;            // +0x53
    unsigned char  numLaneInfos;        // +0x54
    unsigned char  numLights;           // +0x55
    char           m_pad56[2];
};
struct CLoadSectionTable
{
    char          m_pad00[0x4C];
    CLoadSection *sections;             // +0x4C
    int           numSections;          // +0x50
};
// The world as the section loader reads it.
struct CLoadWorld
{
    CLoadSectionTable *m_data;          // +0x000000
    CRoadNode          m_nodes[1];      // +0x000004 (0x118 each)
    char               m_pad11C[0x117CC - 0x11C];
    CTrafficLight      m_lights[1];     // +0x0117CC
    char               m_pad117E4[0x123CC - 0x117E4];
    CLaneEntry         m_laneEntries[1];// +0x0123CC
    char               m_pad123D4[0x363A0 - 0x123D4];
    float              m_nextSectionTime;
    unsigned short     m_nextSectionSlice;         // +0x363A4
    unsigned char      m_nextSectionLap;         // +0x363A6
    char               m_pad363A7[0x363B1 - 0x363A7];
    unsigned char      m_section;       // +0x363B1 section being loaded
    unsigned char      m_stage;         // +0x363B2
    unsigned char      m_sub;           // +0x363B3
    char               m_pad363B4[3];
    unsigned char      m_timedSections;         // +0x363B7
    unsigned char      m_scripted;         // +0x363B8
    unsigned char      m_hasEdgeBits;   // +0x363B9
    char               m_pad363BA[3];
    unsigned char      m_loadingSection;         // +0x363BD
};
struct CTrafficWorldView;
void __stdcall StepLaneSpan(CTrafficWorldView *world, const CLaneSpan *span, int a, int b, int racer);
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

// FUNCTION: 0x001a3ae0
// Hangs the arrays of the next section onto the world, one stage per call: lights, lane spans, node values, times, tables, lane
// infos, events; stage 7 goes on to the next section. Must stay: the stage stepped in both arms of case 1, and one `i` shared
// by cases 4 and 5 only.
void __stdcall StepSectionLoad(CLoadWorld *world, float t)
{
    int i;
    CLoadSection *rec = &world->m_data->sections[world->m_section];
    unsigned char stage = world->m_stage;
    switch (stage) {
    case 0 :
        if (world->m_section != 0) {
            if (world->m_hasEdgeBits) {
                world->m_stage = 2;
                return;
            }
        }
        for (int i = 0; i < rec->numLights; i++) {
            CTrafficLight *light;
            light = &world->m_lights[rec->lightIndex[i]];
            light->m_timing = &rec->lightTimings[i];
            light->m_phaseLength = *(float *) light->m_timing;
            light->m_phaseStart = t;
            light->m_phase = 2;
        }
        world->m_stage = (world->m_hasEdgeBits != 0) + 1;
        return;
    case 1 :
        if (world->m_section != 0) {
            if (world->m_sub < rec->numSpans) {
                StepLaneSpan((CTrafficWorldView *) world, &rec->spans[world->m_sub], 0, 0, 0);
                world->m_sub++;
                return;
            }
            world->m_sub = 0;
            world->m_stage = stage + 1;
        } else {
            world->m_stage = stage + 1;
        }
    case 2 :
        for (int i = 0; i < rec->numValues; i++) {
            world->m_nodes[rec->valueNode[i]].m_speeds[rec->valueLink[i]] = (int) & rec->nodeValues[i];
        }
        ++world->m_stage;
        return;
    case 3 :
        for (int i = 0; i < rec->numTimes; i++) {
            CRoadNode *node = &world->m_nodes[rec->timesNode[i]];
            node->m_times[rec->timesGroup[i]] = (float *)(rec->times + i * 0x1C);
            if (world->m_section) {
                node->RefreshTimes(t, false);
            }
        }
        world->m_stage++;
        return;
    case 4 :
        for (i = 0; i < rec->numTables; i++) {
            CRoadNode *node = &world->m_nodes[rec->tableNode[i]];
            node->m_tables[rec->tableGroup[i]] = &rec->tables[i];
            if (world->m_section) {
                node->AssignLinkCars(rec->tableGroup[i]);
            }
        }
        world->m_stage++;
        return;
    case 5 :
        for (i = 0; i < rec->numLaneInfos; i++) {
            world->m_laneEntries[rec->laneIndex[i]].m_00 = (int)(rec->laneInfos + i * 0x48);
        }
        world->m_stage++;
        return;
    case 6 :
        if (world->m_scripted) {
            for (int i = 0; i < rec->numEvents; i++) {
                char *ev = rec->events + i * 12;
                CRoadNode *node = &world->m_nodes[(unsigned char) ev[0xA]];
                node->m_schedules[(unsigned char) ev[0xB]] = (int) ev;
                if (world->m_section > 0) {
                    node->FlushLink((unsigned char) ev[0xB]);
                }
            }
        }
        world->m_stage++;
        return;
    case 7 :
        world->m_section++;
        if (!world->m_timedSections && !world->m_scripted) {
            if ((int) world->m_section < world->m_data->numSections) {
                world->m_nextSectionSlice = world->m_data->sections[world->m_section].startSlice;
                world->m_nextSectionLap = world->m_data->sections[world->m_section].startLap;
            } else {
                world->m_nextSectionLap = world->m_nextSectionSlice = 0;
            }
        } else {
            if ((int) world->m_section < world->m_data->numSections) {
                if (world->m_scripted && g_crashSceneActive) {
                    world->m_nextSectionTime = 0.1f;
                } else {
                    *(int *) & world->m_nextSectionTime = *(int *) & world->m_data->sections[world->m_section].carTime;
                }
            } else {
                world->m_nextSectionTime = -1.0f;
            }
        }
        world->m_stage = world->m_loadingSection = 0;
        return;
    }
}

// FUNCTION: 0x001a41a0
void CB3TrafficSystem::QueuePending(CB3TrafficVehicle *d)
{
    if (m_pendingHead == 0) {
        m_pendingHead = d;
        m_pendingTail = d;
        d->m_next = 0;
    } else {
        m_pendingTail->m_next = (int)d;
        d->m_next = 0;
        m_pendingTail = d;
    }
    m_numPending--;
}

// FUNCTION: 0x001a41f0
void CB3TrafficSystem::QueueRemoved(CB3TrafficVehicle *d)
{
    if (m_removedHead == 0) {
        m_removedHead = d;
        m_removedTail = d;
        d->m_next = 0;
    } else {
        m_removedTail->m_next = (int)d;
        d->m_next = 0;
        m_removedTail = d;
    }
    m_removedRing[m_removedRingPos] = 0x78;
    if (++m_removedRingPos >= 0x20)
        m_removedRingPos = 0;
}
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
#define g_trafficVehicleIds IN_OBJECT(g_game, 0x2b268, int (*)[128][2])  // 0x004D2408
#define g_laneValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08
struct SLaneKey { int lo, hi; };             // fx/fxtypes.h

// FUNCTION: 0x001a2860
void CB3TrafficSystem::SetLaneByKey(SLaneKey key, int slot)
{
    CONV_STACK_THIS();
    CONV_STACK(slot);
    for (int i = 0; i < 128; i++) {
        if (key.lo == g_trafficVehicleIds[i][0] && key.hi == g_trafficVehicleIds[i][1]) {
            ((int *)this)[0x34420 / 4 + slot] = g_laneValues[i];
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Spawning (0x1A2B20)
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"

#if 1
// ONLY-MATCHING: SpawnOnLink must call ReleaseCar through this wrapper.
static __forceinline void SpawnRelease(CB3TrafficSystem *w, CB3TrafficVehicle *car, bool restart) { w->ReleaseCar(car, restart); }
#pragma inline_depth(1)
// FUNCTION: 0x001a2b20
// Puts a new traffic vehicle on a road: takes a vehicle and a lane record from the pools, gives it the model with the id
// key0/key1, places it on the path at pathParam, and adds the vehicles behind it: one or two more of the same model for types
// 7 to 9, and one with the model e2/e3 if `mask` (its type) is set. Returns 0 if a pool is empty or a step fails.
CB3TrafficVehicle *CB3TrafficSystem::SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, CTrafficPath *path, float pathParam,
                                           float nodeValue, float timeValue, unsigned char a0, unsigned char a1, unsigned char a2)
{
    CTrafficCar *route;
    CB3TrafficVehicle *d;
    if (((unsigned char *)this)[0x363BE] != 0 || type == 0 || m_pendingHead == 0 || m_pendingHead->m_next == 0)
        return 0;
    if (type == 7) {
        if (m_numPending + 3 > m_maxDrivers)
            return 0;
    } else if (m_numPending + 2 > m_maxDrivers) {
        return 0;
    }
    d = PopPending();
    route = AdvanceRouteCursor();
    if (route == 0) {
        if (d != 0) {
            SpawnRelease(this, d, false);
            return 0;
        }
        return 0;
    }
    if (d == 0) {
        FreeRoute(route);
        return 0;
    }
    // The model table: keys at +0x34390, bodies at +0x343F0, count at +0x34450.
    for (int i = 0; i < *((signed char *)this + 0x34450); i++) {
        const int *keys = (const int *)((char *)this + 0x34390) + i * 2;
        if (key0 == keys[0] && key1 == keys[1]) {
            d->m_body = *(CTrafficBody **)((char *)this + 0x343F0 + i * 4);
            d->m_modelIndex = (unsigned char)i;
            break;
        }
    }
    if (!d->Setup(type, a2)) {
        SpawnRelease(this, d, false);
        FreeRoute(route);
        return 0;
    }
    unsigned r = ((CRandomGen *)&m_seedA)->Next();
    float side = (int)(r % 1000 - 500) * 0.0001f + 0.5f;
    route->laneSpeed = nodeValue;
    if (!((CTrafficRoute *)route)->Place(path, pathParam, side, 1)) {
        SpawnRelease(this, d, false);
        FreeRoute(route);
        return 0;
    }
    // ONLY-MATCHING: both arms do the same; the two objects are never the same.
    if ((void *)route == (void *)d)
        d->m_route = (CTrafficRoute *)route;
    else
        d->m_route = (CTrafficRoute *)route;
    d->m_speed = route->speedMps;
    route->driverIndex = d->m_index;
    route->type = (unsigned char)type;
    route->m_24 = timeValue;
    if (d->m_body != 0) {
        route->frontZ = d->m_body->boxMin.z;
        route->rearZ = d->m_body->boxMax.z;
    }
    d->m_wheelAngle = (float)(((CRandomGen *)&m_seedA)->Next() & 0xFF);     // must stay `& 0xFF`, not a cast
    d->m_17a |= 1;
    ((CTrafficCar *)d->m_route)->UpdateFrame();
    d->m_matrix = ((CTrafficFrame *)((char *)this + 0x2F430))[((CTrafficCar *)d->m_route)->index].m;
    d->m_matrix.row[3] += d->m_matrix.row[1] * d->m_wheelRadius;
    if (!(d->m_flags & 4) || type == 8)
        ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)d);
    d->m_171 = 0;
    d->m_c9 = a0;
    if (type == 7 || type == 8 || type == 9) {
        int n = (type == 7) + 1;
        CB3TrafficVehicle *cur = d;
        for (int k = 0; k < n; k++) {
            CB3TrafficVehicle *t = PopPending();
            if (t == 0) {
                SpawnRelease(this, d, false);
                FreeRoute(route);
                return 0;
            }
            t->m_body = cur->m_body;
            t->m_modelIndex = cur->m_modelIndex;
            if (!t->Setup(type, a2)) {
                SpawnRelease(this, d, false);
                SpawnRelease(this, t, false);
                FreeRoute(route);
                return 0;
            }
            cur->m_trailer = t;
            t->m_leader = (int)cur;
            t->m_speed = cur->m_speed;
            t->m_c9 = a0;
            if (t->m_body != 0)
                route->rearZ = t->m_frontHitch + (t->m_body->boxMax.z + cur->m_rearHitch);
            t->m_wheelAngle = (float)(((CRandomGen *)&m_seedA)->Next() & 0xFF);
            t->m_17a |= 1;
            t->m_matrix = cur->m_matrix;
            if (type == 8 || type == 9)
                t->m_frontHitch = t->m_rearHitch;
            if (type == 8)
                ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
            cur = t;
        }
    }
    if (mask == 0)
        return d;
    CB3TrafficVehicle *t = PopPending();
    if (t == 0) {
        SpawnRelease(this, d, true);
        FreeRoute(route);
        return 0;
    }
    for (int j = 0; j < *((signed char *)this + 0x34450); j++) {
        const int *keys = (const int *)((char *)this + 0x34390) + j * 2;
        if (e2 == keys[0] && e3 == keys[1]) {
            t->m_body = *(CTrafficBody **)((char *)this + 0x343F0 + j * 4);
            t->m_modelIndex = (unsigned char)j;
            break;
        }
    }
    if (!t->Setup(mask, a2)) {
        SpawnRelease(this, t, false);
        SpawnRelease(this, d, true);
        FreeRoute(route);
        return 0;
    }
    d->m_trailer = t;
    t->m_leader = (int)d;
    t->m_speed = d->m_speed;
    if (t->m_body != 0)
        route->rearZ = t->m_body->boxMax.z + t->m_frontHitch + d->m_rearHitch;
    CRandom *rng = (CRandom *)&m_seedA;
    rng->a = (rng->a << 16) + (rng->a >> 16);
    rng->a += rng->b;
    rng->b += rng->a;
    t->m_wheelAngle = (float)(rng->a & 0xFF);
    t->m_17a |= 1;
    t->m_matrix = d->m_matrix;
    ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
    t->m_171 = RandomLane();
    t->m_c9 = a1;
    return d;
}
#pragma inline_depth()
#endif

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

// The body of TestEdgeBit 0x1A4150, inlined in StepLink. It must return the comparison, not two constants.
static inline bool EdgeBitSet(int side, unsigned short index)
{
    if (g_trafficSystem.m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    return (bits & mask) != 0;
}

#include "physics/corona.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

extern SFxGlowOwner g_fxGlowOwner;                      // 0x005A9A00 (the corona effects object)

extern struct CB3EffectsManager g_effectsManager;  // 0x005A9A00

// FUNCTION: 0x001a33b0
// Moves the section that a racer is in one step towards the one that holds `value` (the track is a loop: the last section and
// the first are neighbours). Returns whether it moved.
bool CB3TrafficSystem::StepLaneChoice(int value, int idx)
{
    struct SSeg { int m_00, lo, hi, m_0C, m_10, m_14; };
    struct SSegData { char m_pad[0xA4]; SSeg *segs; int numSegs; };
    unsigned char &cur = ((unsigned char *)this)[0x363A7 + idx];
    SSegData *d = (SSegData *)m_data;
    unsigned char b = cur;
    SSeg *s = &d->segs[b];
    if (b == d->numSegs - 1 && value == 0) {
        cur = 0;
        return true;
    }
    if (b == 0 && value == d->segs[d->numSegs - 1].hi) {
        cur = (unsigned char)(d->numSegs - 1);
        return true;
    }
    if (value > s->hi) {
        cur = b + 1;
        return true;
    }
    if (value < s->lo) {
        cur = b - 1;
        return true;
    }
    return false;
}

#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"

// Points a link ring at its 2-byte buffer (ResetAll expands it for the four rings of every node).
static __forceinline void InitLinkRing(CLinkRing *r, unsigned char *buf)
{
    r->data = buf;
    r->capacity = 2;
}

// FUNCTION: 0x001a10e0
// Clears the whole traffic system (once, from CB3World::Construct): drivers, cars, road nodes (with their link rings), the 12
// model slots and the lane weight tables. The last values must stay written through the `weights` pointer.
void CB3TrafficSystem::ResetAll()
{
    memset(m_drivers, 0, sizeof(m_drivers));
    for (int driver = 0; 254 > driver; driver += 1) {
        ((CB3TrafficVehicle *) m_drivers[driver])->Reset();
    }
    memset(m_cars, 0, sizeof(m_cars));
    for (int car = 0; car < 254; ++car) {
        ResetCarFields((CTrafficCar *) m_cars[car]);
    }
    memset((char *) this + 4, 0, 255 * sizeof(CRoadNode));
    for (int nodeIndex = 0; nodeIndex < 255; nodeIndex++) {
        CRoadNode *node = &((CRoadNode *)((char *) this + 4))[nodeIndex];
        memset(node->m_pad94, 0, 8);
        for (int link = 0; link < 4; link++)
            InitLinkRing(&node->m_ring[link], &node->m_pad94[link * 2]);
    }
    int *values = (int *)((char *) this + 0x343F0);
    int *keys = (int *)((char *) this + 0x34390);
    for (int slot = 0; 12 > slot; slot++) {
        keys[0] = 0;
        keys[1] = 0;
        *values = 0;
        keys += 2;
        values++;
    }
    ((unsigned char *) this)[0x34450] = 0;
    *(int *)((char *) this + 0x374F8) = 1;
    *(int *)((char *) this + 0x374FC) = 1;
    float *weights = (float *)((char *) this + 0x37408);
    weights[24] = 0.225f;
    weights[25] = 0.925f;
    ((int *) weights)[-2] = 0;
    ((int *) weights)[-1] = 0;
    for (int lane = 0; lane < 8; lane++) {
        weights[lane] = 0.1f;
        weights[8 + lane] = 0.35f;
        weights[16 + lane] = 0.7f;
    }
}

// FUNCTION: 0x001a2770
// Looks up the bodies of the level's traffic models by their ids: those of the first spawn table, then the fixed ones.
// The ids must stay passed by value as SLaneKey.
void CB3TrafficSystem::SetLanesFromData()
{
#define DATA ((CTrafficDataEx *)m_data)
    int slot = 0;
    for (; slot < ((signed char *)this)[0x34450] - DATA->numFixed; slot++) {
        CSpawnEntry *e = DATA->tables[0].entries;
        SetLaneByKey(*(SLaneKey *)&e[slot].keyA, slot);
    }
    if (DATA->numFixed > 0) {
        if (DATA->fixedMask & 1) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[0], slot);
            slot++;
        }
        if (DATA->fixedMask & 2) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[1], slot);
            slot++;
        }
        if (DATA->fixedMask & 4) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[2], slot);
            slot++;
        }
        if (DATA->fixedMask & 8) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[3], slot);
            slot++;
        }
        if (DATA->fixedMask & 0x10)
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[4], slot);
    }
#undef DATA
}

// One point of a traffic path's lane table (0x12 bytes, CDistanceTable::lanePoints): per side (0..3) the
// offset into the next path and which path it leads to.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};
typedef char CheckSize_CLanePoint[sizeof(CLanePoint) == 0x12 ? 1 : -1];


// ---------------------------------------------------------------------------------------------
// Per-frame update of the traffic world's road sections (called from CB3World::Prepare, 0x1AA5C1).

// What the world's m_data (+0x00) points to for the section table (the level's traffic description).
struct CTrafficSection                  // 0x18 bytes
{
    int            m_00;
    int            lo;                  // +0x04 first value (a racer's section key) in the section
    int            hi;                  // +0x08 last value in the section
    char           m_pad0C[4];
    unsigned char *nodes;               // +0x10 indices into the world's nodes
    unsigned char  numLinks;            // +0x14
    unsigned char  numNodes;            // +0x15
    char           m_pad16[2];
};
struct CTrafficSections
{
    char              m_pad00[0xA4];
    CTrafficSection  *sections;         // +0xA4
    int               numSections;      // +0xA8 (read as a dword by the loop, as a byte by the neighbours)
};

// The world as 0x1A28B0 reads it: the node array at +0x04 (0x118 bytes each) and the per-racer section state.
struct CTrafficWorldView
{
    CTrafficSections *m_data;           // +0x00
    CRoadNode         m_nodes[1];       // +0x04
    char              m_pad11C[0x363A7 - 0x11C];
    unsigned char     m_section[2];     // +0x363A7 per local racer: the section it is in
    unsigned char     m_spansLeft[2];   // +0x363A9 per local racer: spans still to step
    char              m_pad363AB[2];
    unsigned char     m_numNodes;       // +0x363AD
    char              m_pad363AE[0x363B7 - 0x363AE];
    unsigned char     m_stepMode;       // +0x363B7
    unsigned char     m_flushMode;      // +0x363B8
    char              m_pad363B9[0x363BB - 0x363B9];
    unsigned char     m_active;         // +0x363BB
};

// 0x1A3470. The order of the parameters must stay.
void __stdcall StepLaneSpan(CTrafficWorldView *world, const CLaneSpan *span, int a, int b, int racer);

// A local racer's object: slot 6 gives the key matched against the sections' [lo, hi].
struct CRacerSlot6
{
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual int GetSectionKey();
};
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_racers IN_OBJECT(g_world, 0x12b7d0, char (*)[])  // 0x0073A1D0 (0x27E0 bytes each)

// For each local racer: finds the road section it is in and steps the lane spans of that section and of the two before it.
// Must stay: m_section[r] read again in every arm, and the copy racerIndex.
// FUNCTION: 0x001a28b0
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b)
{
    if (world->m_active) {
        if (world->m_flushMode) {
            for (int i = 0; i < world->m_numNodes; i++) {
                CRoadNode *node = &world->m_nodes[i];
                {
                    int link = 0;
                    while (link < node->m_links->numLinks) {
                        node->FlushLink(link);
                        link++;
                    }
                }
            }
            return;
        }
        if (world->m_stepMode) {
            for (int i = 0; i < world->m_numNodes; i++) {
                world->m_nodes[i].StepLinks(a, b);
            }
            return;
        }
        for (int r = 0; r < g_numLocalRacers; r++) {
            char *racer = g_racers + r * 0x27E0;
            int key = ((CRacerSlot6 *) racer)->GetSectionKey();
            CTrafficSection *list[3];
            int count = world->m_data->numSections;
            for (int k = 0; k < count; k++) {
                list[0] = &world->m_data->sections[k];
                if (key > list[0]->hi) {
                    continue;
                } else if (key < list[0]->lo) {
                    continue;
                }
                world->m_section[r] = k;
                break;
            }
            CTrafficSection *sec = list[0];
            for (unsigned char n = 0; n < sec->numNodes; n++) {
                world->m_nodes[sec->nodes[n]].RefreshTimes(0.0f, false);
            }
            unsigned char prev, prev2;
            if (world->m_section[r] == 0) {
                prev = world->m_data->numSections - 1;
                prev2 = world->m_data->numSections - 2;
            } else if (world->m_section[r] == 1) {
                prev = world->m_section[r] - 1;
                prev2 = world->m_data->numSections - 1;
            } else {
                prev = world->m_section[r] - 1;
                prev2 = world->m_section[r] - 2;
            }
            list[1] = &world->m_data->sections[prev];
            list[2] = &world->m_data->sections[prev2];
            for (int j = 0; j < 3; j++) {
                CONV_EXPOSE(j);         // ONLY-MATCHING
                CTrafficSection *s = list[j];
                world->m_spansLeft[r] = s->numLinks;
                while (world->m_spansLeft[r] > 0) {
                    int racerIndex = r;
                    StepLaneSpan(world, &((CLaneSpan *) s->m_00)[world->m_spansLeft[racerIndex] - 1], a, b, racerIndex);
                    world->m_spansLeft[r]--;
                }
            }
        }
    }
}

// The inlined copy of TestEdgeBit (0x1A4150) in UpdateRacerSection. It must return the comparison.
static __forceinline bool EdgeBitSet(const CB3TrafficSystem *tw, int side, unsigned short index)
{
    if (tw->m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    return (bits & mask) != 0;
}

// CB3TrafficVehicle::Remove (0x1A75A0) with ReleaseRoute (0x1A8C30), CB3TrafficSystem::FreeRoute (0x1A3A80) and
// CTrafficCar::Reset (0x1A0940) inside it, all inlined in StepLaneSpan.
static __forceinline void FreeRouteInline(CB3TrafficSystem *sys, CTrafficCar *route)
{
    ResetCarFields(route);
    route->behind = sys->m_routeCursor->index;
    sys->m_routeCursor = route;
    ClearSlotBit(sys->m_freeRoutes, route->index);
    route->m_flags &= ~CARFLAG_FREE;
}

static __forceinline void ReleaseRouteInline(CB3TrafficVehicle *d)
{
    if (d->m_route) {
        ((CTrafficCar *)d->m_route)->Unlink();
        d->m_route->Clear();
        FreeRouteInline(&g_trafficSystem, (CTrafficCar *)d->m_route);
        d->m_route = 0;
    }
    if (d->m_link) {
        d->m_link = 0;
        d->m_linkDist = -1.0f;
    }
}

static __forceinline void RemoveInline(CB3TrafficVehicle *d)
{
    d->m_17a |= 1;
    ReleaseRouteInline(d);
    if (g_trafficFrozen) {
        if (d->m_trailer)
            d->m_trailer->Remove();
    } else if (d->m_trailer && !(d->m_flags & 2)) {
        d->m_trailer->Remove();
    }
    g_trafficSystem.ReleaseCar(d, true);
    d->m_flags = 0;
}

// FUNCTION: 0x001a3470
// Steps one lane span [a, b] of a path (CLaneSpan: lane-edge positions, path, kind). Depending on the kind and the world's
// mode flag it either marks the span's edge-bit pairs and runs the junction links inside it (RunLink), or clears the pairs
// and releases the traffic cars standing in it. `racer` selects the bit of each pair; `a`/`b` pass through to RunLink.
void __stdcall StepLaneSpan(CTrafficWorldView *view, const CLaneSpan *span, int a, int b, int racer)
{
    CB3TrafficSystem *world = (CB3TrafficSystem *)view;
    CTrafficPath *path = &g_trafficPaths[span->path];
    int lo, hi;
    if (span->a <= span->b) {
        lo = span->a;
        hi = span->b;
    } else {
        lo = span->b;
        hi = span->a;
    }
    unsigned short first = (unsigned short)(path->laneBase + lo);
    unsigned short last = (unsigned short)(path->laneBase + hi);
    if ((span->kind == 0 && world->m_movingForward != 0) || ((span->kind == 1 || span->kind == 2) && world->m_movingForward == 0)) {
        for (unsigned short k = first; k <= last; k++) {
            unsigned short idx = k >> 2;
            unsigned char bit = (unsigned char)((k % 4) * 2) + (unsigned char)racer;
            g_edgeBits[idx] |= (unsigned char)(1 << bit);
        }
        CRoadNetwork *net = 0;
        int point, nextPoint, pos, nextPos;
        CRoadNode *node = net->FindLinkAtOrBefore((const CJunction *)path, lo, &point, &pos);
        CRoadNode *next = net->FindLinkAfter((const CJunction *)path, lo, &nextPoint, &nextPos);
        int start = lo;
        while (node->m_links->point[point] <= hi) {
            int end;                        // must stay set in each arm
            if (next) {
                int stop = next->m_links->point[nextPoint];
                end = (stop <= hi) ? stop : hi;
            } else {
                end = hi;
            }
            node->RunLink(point, start, end, racer, a, b, 1);
            if (end >= hi)
                return;
            start = end;
            point = nextPoint;
            node = next;
            next = net->FindLinkAfter((const CJunction *)path, node->m_links->point[point], &nextPoint, &nextPos);
        }
        return;
    }

    for (unsigned short k = first; k <= last; k++) {
        unsigned short idx = k >> 2;
        unsigned char bit = (unsigned char)((k % 4) * 2) + (unsigned char)racer;
        g_edgeBits[idx] &= ~(unsigned char)(1 << bit);
    }
    while (lo <= hi) {
        unsigned char id = world->m_laneMask[path->laneBase + lo];
        if (id == 0xFF)
            return;
        CTrafficCar *car = (CTrafficCar *)&world->m_cars[id];
        if (car->pathParam > (float)hi)
            return;
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)&world->m_drivers[car->driverIndex];
        lo = (int)car->pathParam;
        if ((driver->m_flags & 4) && driver->m_type != 8)
            return;
        if (driver->m_leader != 0)
            return;
        if (!EdgeBitSet(world, racer, (unsigned short)(path->laneBase + lo)))
            RemoveInline(driver);
        else
            lo++;
    }
}

// FUNCTION: 0x001a3110 ?UpdateRacerSection@@YGXHPAUCTrafficWorldView@@MH@Z
// Called per frame for each local racer idx; key = the racer's section key. Moves on to the next section when StepLaneChoice
// says so, otherwise works through the current section's lane spans, one per call, and then its road nodes.
void __stdcall UpdateRacerSection(int key, CTrafficWorldView *world, float t, int idx)
{
    CONV_STACK(world);
    CB3TrafficSystem *tw = (CB3TrafficSystem *)world;
    unsigned char prev = world->m_section[idx];
    CTrafficSection *sec;
    if (tw->StepLaneChoice(key, idx)) {
        CTrafficSections *data = world->m_data;
        if (prev != data->numSections - 1 && prev != 0)
            tw->m_movingForward = prev < world->m_section[idx];
        else if (world->m_section[idx] == 0 || world->m_section[idx] == 1)
            tw->m_movingForward = 1;
        else
            tw->m_movingForward = 0;
        sec = &data->sections[world->m_section[idx]];
        world->m_spansLeft[idx] = sec->numLinks;
        for (unsigned char n = 0; n < sec->numNodes; n++) {
            CRoadNode *node = &world->m_nodes[sec->nodes[n]];
            if (!(node->m_links->m_pad0C & 2))
                node->RefreshTimes(t, true);
        }
        return;
    }
    sec = &world->m_data->sections[world->m_section[idx]];
    if (world->m_spansLeft[idx] > 0) {
        StepLaneSpan(world, &((const CLaneSpan *)sec->m_00)[world->m_spansLeft[idx] - 1], 0, 0, idx);
        world->m_spansLeft[idx]--;
        return;
    }
    // The world's mode bytes must stay passed straight through as the bool arguments, without a test.
    for (unsigned char n = 0; n < sec->numNodes; n++) {
        CRoadNode *node = &world->m_nodes[sec->nodes[n]];
        node->UpdateLinks(*(bool *)&world->m_flushMode, idx, (*(unsigned short **)sec->m_pad0C)[n], t, *(bool *)&world->m_stepMode);
    }
    // Traffic cars that would be left ahead of the racer's span: remove them (unless scripted).
    for (int i = 0; i < sec->numLinks; i++) {
        const CLaneSpan *span = &((const CLaneSpan *)sec->m_00)[i];
        if (span->b < span->a)
            continue;
        const CTrafficPath *path = &g_trafficPaths[span->path];
        int p;
        if (!span->kind)
            p = span->b;
        else
            p = span->a;
        unsigned short laneBase = path->laneBase;
        unsigned char slot = tw->m_laneMask[laneBase + p];
        if (slot == 0xFF)
            continue;
        CTrafficCar *car = (CTrafficCar *)tw->m_cars[slot];
        if (EdgeBitSet(tw, idx, (unsigned short)((unsigned)car->pathParam + laneBase)))
            continue;
        if ((int)car->pathParam >= p + 4)
            continue;
        CB3TrafficVehicle *drv = (CB3TrafficVehicle *)tw->m_drivers[car->driverIndex];
        if (!(drv->m_flags & 4))
            drv->Remove();
    }
}

#include "core/matrix.h"
#include "core/maths.h"

// ---------------------------------------------------------------------------------------------
// Loading the traffic models

#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"

extern int g_btvLoadMark;               // 0x003F7644 (-1 until the first load step)
bool FixupLoadedModel(void *buffer);    // 0x000310F0

// The load state kept in the tail of g_trafficSystem (the world object is 0x37xxx bytes).
struct CTrafficLoadView
{
    char          m_pad0000[0x34390];
    CgsID         vehicleIds[12];       // +0x34390 vehicles whose .btv model is loaded, one after the other
    void         *buffers[24];          // +0x343F0 destination per vehicle
    signed char   count;                // +0x34450
    char          m_pad34451[0x374F0 - 0x34451];
    bool          done;                 // +0x374F0 set by the load queue when the file is in
    signed char   cur;                  // +0x374F1 vehicle being loaded
    char          m_pad374F2[2];
    int           handle;               // +0x374F4 queue handle of the pending load
    int           m_374F8;
    int           state;                // +0x374FC 1/0x18 = restart, 2 = start next, 3 = wait, 0x17 = finished
};

// FUNCTION: 0x001a4260
// Steps the state machine that streams each traffic vehicle's .btv model through the load queue; returns true once idle/finished.
bool CB3TrafficSystem::UpdateModelLoad()
{
    CONV_STACK_THIS();
    CTrafficLoadView *load = (CTrafficLoadView *)this;
    if (g_btvLoadMark == -1)
        g_btvLoadMark = 0;
    switch (load->state) {
    case 1:
    case 0x18:
        load->cur = 0;
        load->done = false;
        load->handle = 0;
        load->state = 2;
    case 2:
        if (load->cur >= load->count) {
            load->state = 0x17;
            return true;
        } else {
            int laneIndex = g_vehicleList.IndexOf(load->vehicleIds[load->cur]);
            char path[0x28];
            g_vehicleList.GetVehiclePath(path, *(CgsID *)g_trafficVehicleIds[laneIndex]);
            strcat(path, ".btv");
            load->done = false;
            int bufferSize = (g_memoryManager.mode == 2) ? g_memoryManager.m_crashTrafficModels[0].size : g_memoryManager.m_raceTrafficModels[0].size;
            load->handle = g_loadQueue.Load(path, &load->done, load->buffers[load->cur], bufferSize);
            load->state = 3;
            return false;
        }
    case 3:
        if (load->done) {
            if (load->handle)
                FixupLoadedModel(load->buffers[load->cur]);
            load->handle = 0;
            load->cur++;
            if (load->cur == load->count) {
                load->state = 0x17;
                return true;
            }
            load->state = 2;
        }
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// 0x1A13F0: the traffic load step (called from CB3World::Prepare). States (+0x374F8; ResetAll sets 1): 1/0x18 take the
// twelve model locks, 2 collects the vehicle ids of the level's spawn tables, 3 loads the traffic models
// (UpdateModelLoad) and registers their physics stats, 4 (re-run on every call, returns true) resets the
// drivers, lane records, nodes, junctions, lane entries and lights from the level's traffic data.
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

#define g_trackTable73A164 IN_OBJECT(g_world, 0x12b764, int **)  // 0x0073A164 (track data table; [2] = its point count)
extern const unsigned char g_trackVariantLanes[][3];    // 0x0039EE90 (per g_trackVariants entry)
void __stdcall StepSectionLoad(CLoadWorld *world, float t);

#define TW_AT(T, off) (*(T *)((char *)tw + (off)))

static __forceinline void TrafficLoad_AddId(CB3TrafficSystem *tw, CgsID id)
{
    TW_AT(CgsID, 0x34390 + TW_AT(signed char, 0x34450) * 8) = id;
    TW_AT(signed char, 0x34450)++;
}

// An axle back off the lane; ClearAxle below in another order. Both must stay.
static __forceinline void TrafficLoad_ClearAxle(CTrafficAxle *a)
{
    a->m_path = 0xFF;
    a->m_point = -1;
    a->m_driver = 0xFF;
    a->m_points = 0;
    a->m_quad.v[0] = 0xFFFF;
    a->m_quad.v[1] = 0xFFFF;
    a->m_quad.v[2] = 0xFFFF;
    a->m_quad.v[3] = 0xFFFF;
    a->m_pos.x = 0.0f;
    a->m_pos.y = 0.0f;
    a->m_pos.z = 0.0f;
    a->m_pos.w = 0.0f;
    a->m_dir.x = 0.0f;
    a->m_dir.y = 1.0f;
    a->m_dir.z = 0.0f;
}

// One of the six (id, ..) lists of the traffic data (pointer at +off, count at +off+4, 0x18-byte entries).
static __forceinline void TrafficLoad_AddList(CB3TrafficSystem *tw, int off)
{
    for (int i = 0; i < *(int *)((char *)tw->m_data + off + 4); i++) {
        // must stay written out here, not through TrafficLoad_AddId
        TW_AT(CgsID, 0x34390 + TW_AT(signed char, 0x34450) * 8) = *(CgsID *)(*(char **)((char *)tw->m_data + off) + i * 0x18);
        TW_AT(signed char, 0x34450)++;
    }
}

// An optional single id (mask bit at +0xB5, id at data+k*8).
static __forceinline void TrafficLoad_AddMasked(CB3TrafficSystem *tw, int bit, int off)
{
    if (*((unsigned char *)tw->m_data + 0xB5) & bit) {
        CgsID id = *(CgsID *)((char *)tw->m_data + off);
        if (id > 0)
            TrafficLoad_AddId(tw, id);
    }
}

// ONLY-MATCHING: UpdateLoad has aligned locals, so it must call these functions through wrappers.
static __forceinline bool TrafficLoad_ModelLoad(CB3TrafficSystem *tw) { return tw->UpdateModelLoad(); }
static __forceinline void TrafficLoad_Init(CB3TrafficSystem *tw) { tw->Init(); }
static __forceinline void TrafficLoad_SetLanes(CB3TrafficSystem *tw) { tw->SetLanesFromData(); }
static __forceinline void TrafficLoad_Section(CB3TrafficSystem *tw) { StepSectionLoad((CLoadWorld *)tw, 0.0f); }
static __forceinline bool TrafficLoad_NodeInit(CRoadNode *node, const CNodeLinks *links) { return node->Init(links); }
static __forceinline void TrafficLoad_RegisterStats(CVehicleStats *s, CgsID id) { s->Register(id); }

#define tw this
// FUNCTION: 0x001a13f0
// The states are described above. Must stay: m_data read again at each use, the lock taken in both arms, and the frame's fifth
// row cleared with one vector store.
bool CB3TrafficSystem::UpdateLoad()
{
    switch (TW_AT(int, 0x374F8)) {
    case 1:
    case 0x18: {
        CLock *lk = g_memoryManager.m_raceTrafficModels;
        int *held = &TW_AT(int, 0x343F0);
        for (; (int)lk < (int)(g_memoryManager.m_raceTrafficModels + 12); lk++) {
            if (*held == 0) {
                int got;
                if (g_memoryManager.mode == 2)
                    got = lk[0x4C].TryAcquire(g_memoryManager.mode);
                else
                    got = lk->TryAcquire(g_memoryManager.mode);
                *held = got;
                if (!got)
                    return false;
            }
            held++;
        }
        TW_AT(int, 0x374F8) = 2;
    }
    // fall through
    case 2:
        if (tw->m_data) {
            TrafficLoad_AddList(tw, 0x54);
            TrafficLoad_AddList(tw, 0x60);
            TrafficLoad_AddList(tw, 0x6C);
            TrafficLoad_AddList(tw, 0x78);
            TrafficLoad_AddList(tw, 0x84);
            TrafficLoad_AddList(tw, 0x90);
            TrafficLoad_AddMasked(tw, 1, 0);
            TrafficLoad_AddMasked(tw, 2, 8);
            TrafficLoad_AddMasked(tw, 4, 0x10);
            TrafficLoad_AddMasked(tw, 8, 0x18);
            TrafficLoad_AddMasked(tw, 0x10, 0x20);
        }
        TW_AT(int, 0x374F8) = 3;
        // fall through
    case 3: {
        if (!TrafficLoad_ModelLoad(tw))
            return false;
        for (int i = 0; i < TW_AT(signed char, 0x34450); i++) {
            CVehicleStats *s = &g_vehicleStats[i];
            s->m_cfg[0] = 0;
            // CVehicleSprings::SetDefaults in another order, which must stay
            s->m_springs.mass = 1000.0f;
            s->m_springs.frontSpringLength = 0.2f;
            s->m_springs.frontSpringForce = 60000.0f;
            s->m_springs.frontSpringDamping = 5000.0f;      // must stay the literal, not g_k3A3408
            s->m_springs.frontAttachHeight = 0.1f;
            s->m_springs.rearSpringLength = 0.2f;
            s->m_springs.rearSpringForce = 60000.0f;
            s->m_springs.rearSpringDamping = 5000.0f;
            s->m_springs.rearAttachHeight = 0.1f;
            TrafficLoad_RegisterStats(s, TW_AT(CgsID, 0x34390 + i * 8));
        }
        TW_AT(int, 0x374F8) = 4;
    }
        // fall through
    case 4: {
        for (int i = 0; i < 254; i++) {
            char *d = (char *)tw->m_drivers[i];
            ((CB3TrafficVehicle *)d)->Reset();
            TrafficLoad_ClearAxle(&((CTrafficAxle *)d)[0]);
            TrafficLoad_ClearAxle(&((CTrafficAxle *)d)[1]);
            ((CB3TrafficVehicle *)d)->m_index = (unsigned char)i;
        }
        for (int i = 0; i < 254; i++) {
            CVec4 *frame = &TW_AT(CVec4, 0x2F430 + i * 0x50);
            frame[0] = g_vecX;
            frame[1] = g_vecY;
            frame[2] = g_vecZ;
            frame[3] = g_vecOrigin;
            frame[4].v = _mm_setzero_ps();
            CTrafficCar *c = (CTrafficCar *)tw->m_cars[i];
            ResetCarFields(c);
            c->index = 0xFF;                         // both stores must stay
            tw->m_cars[i][0x49] = (char)i;
        }
        TrafficLoad_Init(tw);
        tw->m_sectionWindow = g_trackTable73A164[2] / 2;
        tw->m_maxDrivers = 0xFE;
        if (tw->m_data) {
            if (*(unsigned char *)((char *)tw->m_data + 0xB4) & 1) {
                CLink *cur = g_game.current;
                if (cur) {
                    CB3StageLogic *mode = cur->mode;
                    if (mode && mode->GetOfflineGameModeType() != 6 && mode->GetOnlineGameModeType() != 3 && mode->GetOnlineGameModeType() != 4)
                        mode->GetOnlineGameModeType();
                }
                TW_AT(unsigned char, 0x363B7) = 1;
            } else {
                TW_AT(unsigned char, 0x363B7) = 0;
            }
            TW_AT(unsigned char, 0x363BA) = (*(unsigned char *)((char *)tw->m_data + 0xB4) >> 1) & 1;
            if (*(unsigned char *)((char *)tw->m_data + 0xB4) & 4) {
                TW_AT(unsigned char, 0x363B8) = 1;
                // Clears m_nextEvent and m_schedules of every node. The pointer must stay on m_nextEvent; m_schedules lies 0xE0 before it.
                unsigned char *flags = ((CRoadNode *)((char *)tw + 4))->m_nextEvent;
                for (int n = 0; n < 255; n++, flags += 0x118) {
                    for (int k = 0; k < 4; k++) {
                        flags[k] = 0;
                        ((int *)(flags - 0xE0))[k] = 0;     // node->m_schedules[k]
                    }
                }
            } else {
                TW_AT(unsigned char, 0x363B8) = 0;
            }
            tw->m_hasEdgeBits = ((void *)g_game.current == (void *)&g_game.crashSetup2P);
            TW_AT(unsigned char, 0x363BE) = 0;
            TrafficLoad_SetLanes(tw);
            TW_AT(unsigned char, 0x363BD) = 1;
            TW_AT(unsigned char, 0x363B2) = 0;
            TW_AT(unsigned char, 0x363B3) = 0;
            do
                TrafficLoad_Section(tw);
            while (TW_AT(unsigned char, 0x363BD));

            // junctions (+0x116EC, 0x20 each) from the 0x58-byte records at data+0x2C
            tw->m_363B0 = *(unsigned char *)((char *)tw->m_data + 0x30);
            for (int i = 0; i < tw->m_363B0; i++) {
                char *rec = *(char **)((char *)tw->m_data + 0x2C) + i * 0x58;
                unsigned char *j = (unsigned char *)tw + 0x116EC + i * 0x20;
                *(char **)j = rec;
                j[0x14] = 0;
                *(int *)(j + 0x10) = -1;
                j[0x15] = 0xFF;
                j[0x16] = 0xFF;
                j[0x17] = 0xFF;
                j[0x18] = 0xFF;
                *(float *)(j + 4) = 0.0f;
                *(float *)(j + 8) = 0.0f;
                *(float *)(j + 0xC) = 0.0f;
                j[0x19] = 0;
                j[0x1A] = 0;
                j[0x1B] = 0;
                *(bool *)(j + 0x1C) = *(int *)(rec + 0x50) == 4;
            }
            // road nodes from the 0x10-byte link lists at data+0x3C
            tw->m_numNodes = *(unsigned char *)((char *)tw->m_data + 0x40);
            for (int i = 0; i < tw->m_numNodes; i++) {
                CRoadNode *node = (CRoadNode *)((char *)tw + 4 + i * 0x118);
                const CNodeLinks *links = (const CNodeLinks *)(*(char **)((char *)tw->m_data + 0x3C) + i * 0x10);
                if (!TrafficLoad_NodeInit(node, links))
                    return false;
                for (int k = 0; k < ((CRoadNode *)((char *)tw + 4 + i * 0x118))->m_links->numLinks; k++) {
                    unsigned char *p = (unsigned char *)&g_trafficPaths[node->m_links->path[k]];
                    p[6 + p[0x48]] = (unsigned char)i;
                    p[0x1E + p[0x48]] = (unsigned char)k;
                    p[0x48]++;
                }
            }
            // lane entries (+0x123CC) from the 8-byte records at data+0x44
            tw->m_363AE = *(unsigned char *)((char *)tw->m_data + 0x48);
            for (int i = 0; i < tw->m_363AE; i++) {
                int *info = (int *)(*(char **)((char *)tw->m_data + 0x44) + i * 8);
                TW_AT(int *, 0x123D0 + i * 8) = info;
                unsigned char *p = (unsigned char *)&g_trafficPaths[info[0]];
                p[0x36 + p[0x49]] = (unsigned char)i;
                p[0x49]++;
            }
            // lights from the 0x18-byte lane sets at data+0x34
            tw->m_numLights = *(unsigned char *)((char *)tw->m_data + 0x38);
            for (int i = 0; i < tw->m_numLights; i++) {
                CTrafficLight *l = &tw->m_lights[i];
                CLightLanes *lanes = (CLightLanes *)(*(char **)((char *)tw->m_data + 0x34) + i * 0x18);
                l->m_phase = 2;
                l->m_phaseStart = 0.0f;
                memset(l->m_queued, 0xFF, sizeof(l->m_queued));
                l->m_lanes = lanes;
                l->m_phaseLength = *(float *)l->m_timing;
            }
            for (int i = 0; i < tw->m_numLights; i++) {
                for (int k = 0; k < ((const unsigned char *)tw->m_lights[i].m_lanes)[0x14]; k++) {
                    int bit = ((const unsigned char *)tw->m_lights[i].m_lanes)[0x10 + k];
                    tw->m_controlledGlows[bit / 32] |= 1 << (bit % 32);
                }
            }
        } else {
            tw->m_363B0 = 0;
            tw->m_numNodes = 0;
            tw->m_363AE = 0;
            tw->m_numLights = 0;
        }
        int v = TrackIndexOf(*(const CgsID *)&g_raceState.f0c);
        tw->m_laneChoice[0] = g_trackVariantLanes[v][0];
        tw->m_laneChoice[1] = g_trackVariantLanes[v][1];
        tw->m_laneChoice[2] = g_trackVariantLanes[v][2];
        break;
    }
    }
    return true;
}
#undef tw
#undef TW_AT

#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#define TW_AT(T, off) (*(T *)((char *)tw + (off)))

// An axle back off the lane (ReleaseTrafficSystem expands it for both axles of every driver).
static __forceinline void ClearAxle(CTrafficAxle *a)
{
    a->m_path = 0xFF;
    a->m_point = -1;
    a->m_driver = 0xFF;
    a->m_quad.v[0] = 0xFFFF;
    a->m_quad.v[1] = 0xFFFF;
    a->m_quad.v[2] = 0xFFFF;
    a->m_quad.v[3] = 0xFFFF;
    a->m_pos.x = 0.0f;
    a->m_pos.y = 0.0f;
    a->m_pos.z = 0.0f;
    a->m_pos.w = 0.0f;
    a->m_dir.x = 0.0f;
    a->m_dir.y = 1.0f;
    a->m_dir.z = 0.0f;
    a->m_points = 0;
}

// FUNCTION: 0x001a1e10
// The traffic release (from CB3World::Release). Clears the road nodes, resets the drivers and lane records, unregisters the
// vehicle stats, frees the twelve model locks and parks the load state at 0x18. The lock pointers must stay compared as ints.
void __stdcall ReleaseTrafficSystem(void *traffic)
{
    CONV_ALIGN16_OBJ();
    CB3TrafficSystem *tw = (CB3TrafficSystem *)traffic;
    for (int node = 0; node < tw->m_numNodes; node++)
        ((CRoadNode *)((char *)tw + 4))[node].Clear();
    for (int i = 0; i < 254; i++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)tw->m_drivers[i];
        driver->Reset();
        CTrafficAxle *axle = (CTrafficAxle *)driver;
        ClearAxle(&axle[0]);
        ClearAxle(&axle[1]);
    }
    for (int i = 0; i < 254; i++)
        ResetCarFields((CTrafficCar *)tw->m_cars[i]);
    for (int i = 0; i < TW_AT(signed char, 0x34450); i++)
        g_vehicleStats[i].Unregister();
    CLock *lock = g_memoryManager.m_raceTrafficModels;
    int *modelValues = &TW_AT(int, 0x343F0);
    int *modelKeys = &TW_AT(int, 0x34390);
    for (; (int)lock < (int)(g_memoryManager.m_raceTrafficModels + 12); lock++) {
        if (g_memoryManager.mode == 2)
            lock[0x4C].busy = 2;
        else
            lock->busy = 2;
        modelKeys[0] = 0;
        modelKeys[1] = 0;
        *modelValues = 0;
        modelKeys += 2;
        modelValues++;
    }
    tw->m_data = 0;
    TW_AT(signed char, 0x34450) = 0;
    TW_AT(int, 0x374F8) = 0x18;
    TW_AT(int, 0x374FC) = 0x18;
}
#undef TW_AT

// ---------------------------------------------------------------------------------------------
// Drawing the traffic (0x1A4710) is in trafficdraw.cpp.
#include "world/worldstream.h"
#include "cg1/intersection.h"
#include "render/water.h"
#include <stdlib.h>
class CViewCamera;
#include "core/vec4init.h"
extern SVec4Init g_axisXData;  // 0x004175F0 (1, 0, 0, 0)
extern SVec4Init g_axisYData;  // 0x00417600 (0, 1, 0, 0)
extern CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
extern SVec4Init g_glowVecsData[];  // 0x00417620 (glow colours red / amber / green, then origin offsets (0,0.5,0) (0,-0.5,0))
#define TF(T, p, off) (*(T *)((char *)(p) + (off)))
// A draw list with its count right behind the array.
template <class T, int N> struct SDrawList
{
    T              e[N];
    int            n;
};
#undef TF

// ---------------------------------------------------------------------------------------------
// The traffic's update per frame.
#include "world/trafficjunction.h"
#define TW_AT(T, off) (*(T *)((char *)tw + (off)))
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
#define g_trafficFrozenView IN_OBJECT(g_game, 0x28bf0, CQuatPos *)  // 0x004CFD90 (CQuatPos; +0x10 position used as the velocity row)

typedef unsigned short (__fastcall *PFN_RacerProgress)(void *racer, int);          // vtable +0x18
typedef CVec4 *(__fastcall *PFN_RacerVelocity)(void *car, int, CVec4 *out);         // vtable +0x14
// The racer's virtual calls Update makes (the same slots as the two typedefs above).
struct CRacerCalls
{
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual CVec4 Velocity();                       // +0x14
    virtual int Progress();                         // +0x18, must stay int
};

// ONLY-MATCHING: the update has aligned locals, so it must call these functions of the file through wrappers.
static __forceinline void TrafficStepSectionLoad(void *tw, float now)
{
    StepSectionLoad((CLoadWorld *)tw, now);
}
static __forceinline void TrafficUpdateRacerSection(int key, void *tw, float now, int idx)
{
    UpdateRacerSection(key, (CTrafficWorldView *)tw, now, idx);
}
static __forceinline void TrafficUpdateNodeLinks(CRoadNode *node, bool frozen, int racer, float now, bool loading)
{
    node->UpdateLinks(frozen, racer, 0, now, loading);
}

// Removed drivers whose ring counter runs out go back to the pending queue (inlined in Update).
static __forceinline void TrafficDrainRemoved(CB3TrafficSystem *ts)
{
    char *tw = (char *)ts;
    CB3TrafficVehicle *d = ts->m_removedHead;
    if (!d)
        return;
    int k = TW_AT(unsigned char, 0x36398);
    for (;;) {
        bool moved = false;
        if (--ts->m_removedRing[k] == 0) {
            CB3TrafficVehicle *next = (CB3TrafficVehicle *)ts->m_removedHead->m_next;
            if (next) {
                ts->m_removedHead = next;
            } else {
                ts->m_removedHead = 0;
                ts->m_removedTail = 0;
            }
            d->m_next = 0;
            if (++TW_AT(unsigned char, 0x36398) >= 0x20)
                TW_AT(unsigned char, 0x36398) = 0;
            if (ts->m_pendingHead == 0) {
                ts->m_pendingHead = d;
                ts->m_pendingTail = d;
                d->m_next = 0;
            } else {
                ts->m_pendingTail->m_next = (int)d;
                d->m_next = 0;
                ts->m_pendingTail = d;
            }
            ts->m_numPending--;
            moved = true;
        }
        CB3TrafficVehicle *h = ts->m_removedHead;
        if (!h || d == ts->m_removedTail)
            return;
        if (moved) {
            d = h;
            k = TW_AT(unsigned char, 0x36398);
        } else {
            d = (CB3TrafficVehicle *)d->m_next;
            if (++k >= 0x20)
                k = 0;
        }
    }
}

// ONLY-MATCHING: a wrapper for the same reason.
static __forceinline void TrafficUpdate_Junction(CTrafficJunction *j, bool flag, float now) { j->Update(flag, now); }

// CTrafficRacer (traffic/trafficcar.h) with every field Update fills in.
struct __declspec(align(16)) CRacerViewRec
{
    CMatrix       m_matrix;             // +0x00 the car's matrix (row 3 = CTrafficRacer::pos)
    CVec4         m_pos;                // +0x40 position from the entity slot
    CVec4         m_vel;                // +0x50
    int           m_boxX, m_boxZ;           // +0x60 x and z of the physics object's +0xE80 vector
    unsigned char active;               // +0x68
    unsigned char m_hornOn;
};

// 0x1A20F0 CB3TrafficSystem::Update: drains the removed-driver ring into the pending queue, reads the
// racers' progress, decides when the section load starts (+0x363BD), builds the racers' view of themselves
// (CTrafficRacer x count), then updates the lane cars (speed, advance, settle), the drivers, junctions, lights and
// the racers' sections or the road nodes' links.
// The order of the declarations and stores must stay as it is, and so must the values read again.
// FUNCTION: 0x001a20f0
void UpdateTrafficSystem(void *traffic)
{
    char *tw = (char *)traffic;
    unsigned short progress[2];
    int racers;
    CRacerViewRec view[TRAFFIC_MAX_RACERS];
    char *list[TRAFFIC_MAX_CARS];
    if (!TW_AT(char, 0x363BB))
        return;
    TrafficDrainRemoved((CB3TrafficSystem *)tw);
    // Racer progress: the leader's when two racers drive (+0x363B9), else racer 0's.
    char *em = (char *)&g_world;
    unsigned short leadProgress;    // GAME BUG (0x1A20F0, kept for matching): unset when no racer's +0x1358 is > 0
    unsigned char leadLap;
    if (TW_AT(char, 0x363B9)) {
        char *rcs[2];
        float best = 0.0f;
        racers = 2;
        for (int r = 0; r < 2; r++) {
            char *rc = em + 0x12B7D0 + r * 0x27E0;
            rcs[r] = rc;
            unsigned short p = ((CRacerCalls *)rc)->Progress();
            progress[r] = p;
            float v = *(float *)(rc + 0x1358);
            if (v > best) {
                leadProgress = p;
                leadLap = (unsigned char)(*(unsigned char *)(rc + 0x10E4) + 1);
                best = v;
            }
        }
    } else {
        char *rc = em + 0x12B7D0;
        racers = 1;
        int p = ((CRacerCalls *)rc)->Progress();
        // ONLY-MATCHING: the three arms do the same.
        if (p > 7)
            leadProgress = p;
        else if (p > 3)
            leadProgress = p;
        else
            leadProgress = p;
        leadLap = (unsigned char)(*(unsigned char *)(rc + 0x10E4) + 1);
        progress[0] = p;
    }
    float now = g_worldTime;
    if (TW_AT(char, 0x363BD)) {
        TrafficStepSectionLoad(tw, now);
    } else if (TW_AT(char, 0x363B7)) {
        if (TW_AT(float, 0x363A0) > 0.0f && now > TW_AT(float, 0x363A0))
            TW_AT(char, 0x363BD) = 1;
    } else {
        unsigned short from = TW_AT(unsigned short, 0x363A4);
        unsigned char lap = TW_AT(unsigned char, 0x363A6);
        if ((int)lap + (int)from > 0 && leadProgress >= from
            && (int)leadProgress <= (int)(TW_AT(int, 0x36340) + from) && leadLap == lap)
            TW_AT(char, 0x363BD) = 1;
    }
    // The racers as the traffic sees them.
    int count = g_raceState.numRacers;
    for (int i = 0; i < count; i++) {
        char *car = (char *)g_raceState.racers[i];
        // The entity's position must stay read in each arm.
        const char *ent = *(char **)((char *)g_entitySlots + 0xC + i * 0x30);
        if (*(int *)(car + 0x1920) == 0) {
            CVec4 pos;
            pos = *(const CVec4 *)(ent + 0xB0);
            view[i].m_hornOn = car[0x18FD];
            const char *phys = *(char **)(car + 0x50);
            int x = *(int *)(phys + 0xE80);
            int z = *(int *)(phys + 0xE88);
            // ONLY-MATCHING: both arms do the same.
            if ((int)ent > 3)
                view[i].m_pos = pos;
            else
                view[i].m_pos = pos;
            view[i].m_boxZ = z;
            view[i].active = 1;
            view[i].m_boxX = x;
            if (g_trafficFrozenFlag) {
                view[i].m_matrix = g_trafficFrozenView.ToMatrix();
                view[i].m_vel = *(CVec4 *)((char *)&g_trafficFrozenView + 0x10);
            } else {
                view[i].m_matrix = *(CMatrix *)(car + 0x10);
                view[i].m_vel = ((CRacerCalls *)car)->Velocity();
            }
        } else {
            CVec4 pos;
            const char *phys = *(char **)(car + 0x50);      // must stay read before pos in this arm
            pos = *(const CVec4 *)(ent + 0xB0);
            int x = *(int *)(phys + 0xE80);
            int z = *(int *)(phys + 0xE88);
            view[i].active = 0;
            view[i].m_pos = pos;
            view[i].m_boxX = x;
            view[i].m_boxZ = z;
            view[i].m_hornOn = 0;
            view[i].m_matrix = *(CMatrix *)(car + 0x10);
            view[i].m_vel = ((CRacerCalls *)car)->Velocity();
        }
    }
    for (int i = 0; i < count; i++) {
        TW_AT(char, 0x36350 + i) = 0;
        TW_AT(char, 0x36356 + i) = 0;
        TW_AT(char, 0x3635C + i) = 0;
    }
    // Lane cars in use (bitmap +0x36300 over the 254 records at +0x2A4D0).
    char *laneCar = tw + 0x2A4D0;
    int n = 0;
    unsigned short word = 0;
    for (int base = 0; base < 0xFE; base += 0x20, word++) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        unsigned bits = TW_AT(unsigned, 0x36300 + word * 4);
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = laneCar;
            b <<= 1;
            laneCar += 0x50;
        } while (--j);
    }
    int hudCars = g_hudCarCount;
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->UpdateSpeed(hudCars, TW_AT(bool, 0x363B7), TW_AT(bool, 0x363B8));
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->Advance(TW_AT(bool, 0x363B8));
    for (int i = 0; i < n; i++)
        if (list[i][0x4B] & 1)
            ((CTrafficCar *)list[i])->SettleOnLane();
    // Active drivers (bitmap +0x362E0 over the records at +0x127D0, +0x363AB of them).
    char *rec = tw + 0x127D0;
    unsigned short w = 0;
    n = 0;
    unsigned bits = TW_AT(unsigned, 0x362E0);
    for (int base = 0; base < TW_AT(unsigned char, 0x363AB); base += 0x20) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = rec;
            b <<= 1;
            rec += 0x180;
        } while (--j);
        w++;
        bits = TW_AT(unsigned, 0x362E0 + w * 4);
    }
    for (int i = 0; i < n; i++)
        ((CB3TrafficVehicle *)list[i])->Update((CTrafficRacer *)view, count);
    for (int i = 0; i < n; i++)
        if (*(int *)(list[i] + 0x10C))
            ((CB3TrafficVehicle *)list[i])->UpdateTrailerPosition();
    for (int i = 0; i < TW_AT(unsigned char, 0x363B0); i++)
        TrafficUpdate_Junction((CTrafficJunction *)(tw + 0x116EC + i * 0x20), TW_AT(bool, 0x363BA), now);
    for (int i = 0; i < TW_AT(unsigned char, 0x363AF); i++)
        ((CTrafficLight *)(tw + 0x117CC + i * 0x18))->Update(now);
    if (TW_AT(char, 0x363BD))
        return;
    if (!TW_AT(char, 0x363B8) && !TW_AT(char, 0x363B7)) {
        for (int i = 0; i < racers; i++)
            TrafficUpdateRacerSection(progress[i], tw, now, i);
        return;
    }
    for (int k = 0; k < TW_AT(unsigned char, 0x363AD); k++)
        for (int i = 0; i < racers; i++)
            TrafficUpdateNodeLinks((CRoadNode *)(tw + 4 + k * 0x118), TW_AT(bool, 0x363B8), i, now,
                                   TW_AT(bool, 0x363B7));
}
#undef TW_AT

// ==== data this file owns ====
#include "core/startvalue.h"
#include "core/vec4init.h"
int g_loadMarks3F7630[5] = { -1, -1, -1, -1, -1 };       // 0x003F7630 (nothing reads them, nor those behind the next)
int g_btvLoadMark = -1;                                  // 0x003F7644
int g_loadMarks3F7648[6] = { -1, -1, -1, -1, -1, -1 };   // 0x003F7648
unsigned char g_trafficLaneMask[0x3E80];                 // 0x00494F00
unsigned char g_edgeBits[4000];                          // 0x00498D80
// ==== end of data ====
