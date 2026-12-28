// The traffic system (CB3TrafficSystem): its pools of vehicles and of lane records (CTrafficCar, the place of a vehicle on its
// lane), putting new vehicles on the road, loading their models, and the update of everything each frame.
//
// Two different things are called a section. A CLoadSection is a set of figures (how many vehicles, how fast, the times of the
// lights) that holds from a certain point of the race on. A CTrafficSection is a stretch of the track: only the stretch
// around each local player and the two before it have traffic. "Lane" also has a second meaning in some names: the money
// that a model is worth in a crash (SetModelCrashValue) and the load of a trailer (RandomLane).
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
#include "core/rdataconst.h"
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
    c->carInFront = 0xFF;
    c->carFollowing = 0xFF;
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
    c->flow = 0.0f;
    c->exitSide = 0;
    c->exitOffset = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}

// ---------------------------------------------------------------------------------------------
// CB3TrafficSystem

// FUNCTION: 0x001a3ea0
// Makes the traffic system empty for a new race: sets the random generator to its fixed start, links all 254 vehicles and 254
// lane records into the lists of free ones, and clears what is known per racer and which car is where on the lanes.
// The seeds must stay written through their own pointer.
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
    m_freeHead = (CB3TrafficVehicle *)m_drivers[0];
    m_maxDrivers = 0;
    m_numUsedDrivers = 0;
    m_numNodes = 0;
    m_numLaneEntries = 0;
    m_numLights = 0;
    m_numJunctions = 0;
    m_section = 0;
    m_movingForward = 1;
    for (int driverIdx = 0; driverIdx < 254; driverIdx++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)m_drivers[driverIdx];
        if (driverIdx < 253) {
            driver->m_next = driver + 1;
        } else {
            driver->m_next = 0;
            m_freeTail = driver;
        }
    }
    m_removedHead = 0;
    m_removedTail = 0;
    for (int ringIdx = 0; ringIdx < 0x20; ringIdx++)
        m_removedRing[ringIdx] = 0;
    m_routeCursor = (CTrafficCar *)m_cars[0];
    m_removedRingHead = 0;
    m_removedRingPos = 0;
    for (int carIdx = 0; carIdx < 254; carIdx++) {
        if (carIdx < 253)
            ((CTrafficCar *)m_cars[carIdx])->carInFront = (unsigned char)(carIdx + 1);
    }
    for (int i = 0; i < 8; i++)
        m_usedDrivers[i] = 0;
    for (int i = 0; i < 8; i++)
        m_usedRoutes[i] = 0;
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
// No lane: which load a new trailer carries, one of the three that belong to this track (CB3TrafficVehicle::m_payload).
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
// Takes the first free vehicle from the pool, or returns 0. m_numUsedDrivers counts those in use.
CB3TrafficVehicle *CB3TrafficSystem::TakeFreeDriver()
{
    CB3TrafficVehicle *d = m_freeHead;
    if (!d)
        return 0;
    m_freeHead = d->m_next;
    d->m_next = 0;
    SetSlotBit(m_usedDrivers, d->m_index);
    m_numUsedDrivers++;
    d->m_flags |= 1;
    if (m_freeHead == 0)
        m_freeTail = 0;
    return d;
}

// FUNCTION: 0x001a3a10
// Takes the first free lane record, or returns 0. Free ones are linked by `carInFront`. m_usedRoutes and
// CARFLAG_USED mark the records in use, as m_usedDrivers does for the vehicles.
CTrafficCar *CB3TrafficSystem::AdvanceRouteCursor()
{
    CTrafficCar *c = m_routeCursor;
    if (!c)
        return 0;
    m_routeCursor = GetTrafficCar(c->carInFront);
    c->Reset();
    SetSlotBit(m_usedRoutes, c->index);
    c->m_flags |= CARFLAG_USED;
    return c;
}

// FUNCTION: 0x001a4150 ?TestEdgeBit@CB3TrafficSystem@@QAE_NHG@Z
// With two players: whether point `index` of the lanes lies in the stretch of the OTHER player than `side`, so that one player's
// traffic is not changed for the other. g_edgeBits has one bit per player for each point of all lanes. Must stay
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
// Gives a vehicle back to the pool, online only after 120 frames (QueueRemoved). With `restart` it also leaves the entity table,
// unless it is a special type (flag 4: 6 to 10), which is not in the table, but for type 8, or has crashed (flag 2).
void CB3TrafficSystem::ReleaseCar(CB3TrafficVehicle *car, bool restart)
{
    if (g_trafficFrozen2)
        QueueRemoved(car);
    else
        QueueFreeDriver(car);
    if ((!(car->m_flags & 4) || car->m_type == 8) && !(car->m_flags & 2) && restart)
        RemoveTrafficVehicle(&g_driverMgr, car);
    car->m_leader = 0;
    car->m_trailer = 0;
    ClearSlotBit(m_usedDrivers, car->m_index);
    car->m_flags &= ~1;
}

// FUNCTION: 0x001a3a80
// Gives a lane record back to the pool.
void CB3TrafficSystem::FreeRoute(CTrafficCar *route)
{
    route->Reset();
    route->carInFront = m_routeCursor->index;
    m_routeCursor = route;
    ClearSlotBit(m_usedRoutes, route->index);
    route->m_flags &= ~CARFLAG_USED;
}

// ---------------------------------------------------------------------------------------------
// Changing to the next set of traffic figures (0x1A3AE0), one step per call.

// A piece of one lane (read by 0x1A3470).
struct CLaneSpan
{
    short a, b;                         // +0x00, +0x02 from point a to point b of the lane
    unsigned char path;                 // +0x04 the lane, index into g_trafficPaths
    unsigned char kind;                 // +0x05 0 = gets traffic while the players drive forward round the track, 1 or 2 = backward
};
// A set of figures for the whole traffic (CTrafficData::sections): the speeds, amounts and times that the nodes, lights and lanes
// use from startSlice of startLap on, or from carTime on.
struct CLoadSection
{
    CLaneSpan     *spans;               // +0x00 stage 1: pieces of lanes to fill or empty
    float         *nodeValues;          // +0x04 stage 2: speeds, mph (CRoadNode::m_speeds)
    unsigned char *valueNode;           // +0x08 for which node
    unsigned char *valueLink;           // +0x0C and which of its links
    char          *times;               // +0x10 stage 3: 7 floats each, vehicles per minute (CRoadNode::m_flows)
    unsigned char *timesNode;           // +0x14
    unsigned char *timesGroup;          // +0x18
    CDistanceTable *tables;             // +0x1C stage 4 (CRoadNode::m_tables)
    unsigned char *tableNode;           // +0x20
    unsigned char *tableGroup;          // +0x24
    char          *laneInfos;           // +0x28 stage 5: 0x48 bytes each, which way out cars take (CLaneEntry::percents)
    unsigned char *laneIndex;           // +0x2C
    CLightTiming  *lightTimings;        // +0x30 stage 0: 0x10 bytes each
    unsigned char *lightIndex;          // +0x34
    char          *events;              // +0x38 stage 6: planned vehicles, a CLinkSchedule each (then +0xA node, +0xB link)
    int            numEvents;           // +0x3C
    int            numValues;           // +0x40
    int            numTimes;            // +0x44
    int            numTables;           // +0x48
    float          carTime;             // +0x4C race time at which this set begins, with TRAFFICDATA_TIMED_SECTIONS
    unsigned short startSlice;                // +0x50 or the track slice and
    unsigned char  startLap;                // +0x52 the lap of the leading player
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
// CB3TrafficSystem with typed records, for StepSectionLoad.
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
// Puts the next set of figures into force, one stage per call: 0 the times of the lights, 1 the pieces of lanes to fill or empty,
// 2 speeds, 3 amounts of vehicles, 4 the tables of the gaps between cars, 5 the ways out, 6 planned vehicles; stage 7 finds
// out when the set after it begins. Must stay: the stage stepped in both arms of case 1, and one `i` shared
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
            node->m_flows[rec->timesGroup[i]] = (float *)(rec->times + i * 0x1C);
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
            world->m_laneEntries[rec->laneIndex[i]].percents = (const int *)(rec->laneInfos + i * 0x48);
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
// Appends a vehicle to the list of free ones.
void CB3TrafficSystem::QueueFreeDriver(CB3TrafficVehicle *d)
{
    if (m_freeHead == 0) {
        m_freeHead = d;
        m_freeTail = d;
        d->m_next = 0;
    } else {
        m_freeTail->m_next = d;
        d->m_next = 0;
        m_freeTail = d;
    }
    m_numUsedDrivers--;
}

// FUNCTION: 0x001a41f0
// Appends a vehicle to the list of removed ones, which it leaves for the free ones after 120 frames.
void CB3TrafficSystem::QueueRemoved(CB3TrafficVehicle *d)
{
    if (m_removedHead == 0) {
        m_removedHead = d;
        m_removedTail = d;
        d->m_next = 0;
    } else {
        m_removedTail->m_next = d;
        d->m_next = 0;
        m_removedTail = d;
    }
    m_removedRing[m_removedRingPos] = 0x78;
    if (++m_removedRingPos >= 0x20)
        m_removedRingPos = 0;
}
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
#define g_trafficVehicleIds IN_OBJECT(g_game, 0x2b268, int (*)[128][2])  // 0x004D2408
#define g_vehicleCrashValues IN_OBJECT(g_game, 0x2b868, int (*)[128])  // 0x004D2A08
struct SVehicleKey { int lo, hi; };             // fx/fxtypes.h

// FUNCTION: 0x001a2860
// No lane: looks up what the vehicle with the id `key` is worth in a crash, for model `slot` of this track.
void CB3TrafficSystem::SetModelCrashValue(SVehicleKey key, int slot)
{
    CONV_STACK_THIS();
    CONV_STACK(slot);
    for (int i = 0; i < 128; i++) {
        if (key.lo == g_trafficVehicleIds[i][0] && key.hi == g_trafficVehicleIds[i][1]) {
            m_modelCrashValues[slot] = g_vehicleCrashValues[i];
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
// Puts a new traffic vehicle on a road:
// - takes a vehicle and a lane record from the pools and gives it the model with the id key0/key1;
// - places it on the path at pathParam, a little left or right of the middle of the lane;
// - adds the vehicles behind it: one or two more of the same model for types 7 to 9, and for a truck a trailer of type `mask`
//   (0 = none) with the model e2/e3.
// nodeValue is the lane's speed in mph, flow the vehicles of this type per minute, a0 and a1 the colours of vehicle and
// trailer, a2 goes to Setup. Returns 0 if a pool is empty or a step fails.
CB3TrafficVehicle *CB3TrafficSystem::SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, CTrafficPath *path, float pathParam,
                                           float nodeValue, float flow, unsigned char a0, unsigned char a1, unsigned char a2)
{
    CTrafficCar *route;
    CB3TrafficVehicle *d;
    if (m_spawnStopped != 0 || type == 0 || m_freeHead == 0 || m_freeHead->m_next == 0)
        return 0;
    if (type == 7) {
        if (m_numUsedDrivers + 3 > m_maxDrivers)
            return 0;
    } else if (m_numUsedDrivers + 2 > m_maxDrivers) {
        return 0;
    }
    d = TakeFreeDriver();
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
    for (int i = 0; i < m_numModels; i++) {
        const int *keys = (const int *)&m_modelIds[i];
        if (key0 == keys[0] && key1 == keys[1]) {
            d->m_body = (CTrafficBody *)m_models[i];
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
    route->flow = flow;
    if (d->m_body != 0) {
        route->frontZ = d->m_body->boxMax.z;
        route->rearZ = d->m_body->boxMin.z;
    }
    d->m_wheelAngle = (float)(((CRandomGen *)&m_seedA)->Next() & 0xFF);     // must stay `& 0xFF`, not a cast
    d->m_placeFlags |= 1;
    ((CTrafficCar *)d->m_route)->UpdateFrame();
    d->m_matrix = ((CTrafficFrame *)m_frames)[((CTrafficCar *)d->m_route)->index].m;
    d->m_matrix.row[3] += d->m_matrix.row[1] * d->m_wheelRadius;
    if (!(d->m_flags & 4) || type == 8)
        ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)d);
    d->m_payload = 0;
    d->m_colour = a0;
    if (type == 7 || type == 8 || type == 9) {
        int n = (type == 7) + 1;
        CB3TrafficVehicle *cur = d;
        for (int k = 0; k < n; k++) {
            CB3TrafficVehicle *t = TakeFreeDriver();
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
            t->m_leader = cur;
            t->m_speed = cur->m_speed;
            t->m_colour = a0;
            if (t->m_body != 0)
                route->rearZ = t->m_frontHitch + (t->m_body->boxMin.z + cur->m_rearHitch);
            t->m_wheelAngle = (float)(((CRandomGen *)&m_seedA)->Next() & 0xFF);
            t->m_placeFlags |= 1;
            t->m_matrix = cur->m_matrix;
            if (type == 8 || type == 9)
                t->m_frontHitch = t->m_rearHitch;
            if (type == 8)
                ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
            cur = t;
        }
    }
    // The trailer of a truck: a vehicle of another type and model, hitched to `d`.
    if (mask == 0)
        return d;
    CB3TrafficVehicle *t = TakeFreeDriver();
    if (t == 0) {
        SpawnRelease(this, d, true);
        FreeRoute(route);
        return 0;
    }
    for (int j = 0; j < m_numModels; j++) {
        const int *keys = (const int *)&m_modelIds[j];
        if (e2 == keys[0] && e3 == keys[1]) {
            t->m_body = (CTrafficBody *)m_models[j];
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
    t->m_leader = d;
    t->m_speed = d->m_speed;
    if (t->m_body != 0)
        route->rearZ = t->m_body->boxMin.z + t->m_frontHitch + d->m_rearHitch;
    CRandom *rng = (CRandom *)&m_seedA;
    rng->a = (rng->a << 16) + (rng->a >> 16);
    rng->a += rng->b;
    rng->b += rng->a;
    t->m_wheelAngle = (float)(rng->a & 0xFF);
    t->m_placeFlags |= 1;
    t->m_matrix = d->m_matrix;
    ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
    t->m_payload = RandomLane();
    t->m_colour = a1;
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
// Moves the stretch of the track that local player `idx` is in (m_racerSection) one step towards the one that holds track slice
// `value`. The track is a loop: the last stretch and the first are neighbours. Returns whether it moved.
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

// Gives a link's queue of due vehicles its place for two entries (ResetAll expands it for the four queues of every node).
static __forceinline void InitLinkRing(CLinkRing *r, unsigned char *buf)
{
    r->data = buf;
    r->capacity = 2;
}

// FUNCTION: 0x001a10e0
// Clears the whole traffic system (once, from CB3World::Construct): vehicles, lane records, road nodes, the 12 models,
// and some values at the end that nothing is known to read. The last values must stay written through the `weights` pointer.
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
    memset(m_nodes, 0, sizeof(m_nodes));
    for (int nodeIndex = 0; nodeIndex < 255; nodeIndex++) {
        CRoadNode *node = &((CRoadNode *)m_nodes)[nodeIndex];
        memset(node->m_pad94, 0, 8);
        for (int link = 0; link < 4; link++)
            InitLinkRing(&node->m_ring[link], &node->m_pad94[link * 2]);
    }
    int *values = m_models;
    int *keys = (int *)m_modelIds;
    for (int slot = 0; 12 > slot; slot++) {
        keys[0] = 0;
        keys[1] = 0;
        *values = 0;
        keys += 2;
        values++;
    }
    m_numModels = 0;
    m_loadState = 1;
    m_modelLoadState = 1;
    float *weights = m_paintLevels;
    weights[24] = 0.225f;
    weights[25] = 0.925f;
    m_37400 = 0;
    m_37404 = 0;
    for (int lane = 0; lane < 8; lane++) {
        weights[lane] = 0.1f;
        weights[8 + lane] = 0.35f;
        weights[16 + lane] = 0.7f;
    }
}

// FUNCTION: 0x001a2770
// Looks up what each of the track's traffic models is worth in a crash: first those of the spawn tables, then the ones chosen
// one by one. It reads on past the end of the first table, so the others must lie behind it in the file.
// The ids must stay passed by value as SVehicleKey.
void CB3TrafficSystem::SetModelCrashValues()
{
#define DATA m_data
    int slot = 0;
    for (; slot < m_numModels - DATA->numFixed; slot++) {
        CSpawnEntry *e = DATA->tables[0].entries;
        SetModelCrashValue(*(SVehicleKey *)&e[slot].keyA, slot);
    }
    if (DATA->numFixed > 0) {
        if (DATA->fixedMask & 1) {
            SetModelCrashValue(*(SVehicleKey *)DATA->fixedKeys[0], slot);
            slot++;
        }
        if (DATA->fixedMask & 2) {
            SetModelCrashValue(*(SVehicleKey *)DATA->fixedKeys[1], slot);
            slot++;
        }
        if (DATA->fixedMask & 4) {
            SetModelCrashValue(*(SVehicleKey *)DATA->fixedKeys[2], slot);
            slot++;
        }
        if (DATA->fixedMask & 8) {
            SetModelCrashValue(*(SVehicleKey *)DATA->fixedKeys[3], slot);
            slot++;
        }
        if (DATA->fixedMask & 0x10)
            SetModelCrashValue(*(SVehicleKey *)DATA->fixedKeys[4], slot);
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
// Which stretch of the track has traffic: filled at the start of the race (UpdateTrafficSections, called from
// CB3World::Prepare, 0x1AA5C1), then moved on with each local player (UpdateRacerSection).

// A stretch of the track, in the track's traffic data (CTrafficData, +0xA4).
struct CTrafficSection                  // 0x18 bytes
{
    const CLaneSpan *spans;             // +0x00 numLinks pieces of lanes to fill or empty when a player comes here
    int            lo;                  // +0x04 first slice of the track that belongs to it
    int            hi;                  // +0x08 last one
    const unsigned short *offsets;      // +0x0C per node: added to the lane points of its links (CRoadNode::StepLink)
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

// CB3TrafficSystem as the functions on stretches (0x1A28B0) read it. m_stepMode is its m_timedSections, m_flushMode its
// m_scripted.
struct CTrafficWorldView
{
    CTrafficSections *m_data;           // +0x00
    CRoadNode         m_nodes[1];       // +0x04
    char              m_pad11C[0x363A7 - 0x11C];
    unsigned char     m_section[2];     // +0x363A7 per local player: the stretch it is in
    unsigned char     m_spansLeft[2];   // +0x363A9 per local player: its pieces of lanes still to do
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

// A local player's racer: slot 6 (GetSlice, vehicle/modelbase.h) is the slice of the track it is in.
struct CPlayerRacerSlots
{
    virtual void Prepare();
    virtual void Update();
    virtual void Release();
    virtual void StartCrashing();
    virtual void StopCrashing();
    virtual void GetPosition();
    virtual int GetSlice();
};
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
#define g_racers IN_OBJECT(g_world, 0x12b7d0, char (*)[])  // 0x0073A1D0 (0x27E0 bytes each)

// Puts the first traffic on the road before a race starts, on one of three ways: all vehicles of the plan (m_flushMode), every
// lane filled once (m_stepMode), or for each local player the stretch it is in and the two before it. `a` and `b` are the
// event's start markers and their number, handed on to RunLink, which keeps 160 m round them free.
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
            int key = ((CPlayerRacerSlots *) racer)->GetSlice();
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
                    StepLaneSpan(world, &s->spans[world->m_spansLeft[racerIndex] - 1], a, b, racerIndex);
                    world->m_spansLeft[r]--;
                }
            }
        }
    }
}

// The inlined copy of TestEdgeBit (0x1A4150) in UpdateRacerSection and StepLaneSpan. It must return the comparison.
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
    route->carInFront = sys->m_routeCursor->index;
    sys->m_routeCursor = route;
    ClearSlotBit(sys->m_usedRoutes, route->index);
    route->m_flags &= ~CARFLAG_USED;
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
    d->m_placeFlags |= 1;
    ReleaseRouteInline(d);
    if (g_trafficTimedSections) {
        if (d->m_trailer)
            d->m_trailer->Remove();
    } else if (d->m_trailer && !(d->m_flags & 2)) {
        d->m_trailer->Remove();
    }
    g_trafficSystem.ReleaseCar(d, true);
    d->m_flags = 0;
}

// FUNCTION: 0x001a3470
// Fills or empties one piece of a lane for local player `racer`, by the piece's kind and the way the player drives round the
// track. Filling marks its points as the player's (g_edgeBits) and has each node along it start its vehicles (RunLink, which
// also gets `a` and `b`). Emptying takes the marks away and removes the vehicles there that are not the other player's too,
// up to the first gap or a vehicle of a special type (6 to 10, but not 8).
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
// Called per frame for each local player idx; key = the slice of the track it is in. When the player comes to another stretch,
// notes which way it drives and sets the times of the vehicles to come. In the frames after that fills or empties the
// stretch's pieces of lanes, one per call; then lets its nodes start vehicles and removes those that reach the end of a piece.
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
        StepLaneSpan(world, &sec->spans[world->m_spansLeft[idx] - 1], 0, 0, idx);
        world->m_spansLeft[idx]--;
        return;
    }
    // The world's mode bytes must stay passed straight through as the bool arguments, without a test.
    for (unsigned char n = 0; n < sec->numNodes; n++) {
        CRoadNode *node = &world->m_nodes[sec->nodes[n]];
        node->UpdateLinks(*(bool *)&world->m_flushMode, idx, sec->offsets[n], t, *(bool *)&world->m_stepMode);
    }
    // Removes the vehicle at the end of each piece, unless the other player has that place too or its type is special.
    for (int i = 0; i < sec->numLinks; i++) {
        const CLaneSpan *span = &sec->spans[i];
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

extern int g_trafficLoadMonitorId;               // 0x003F7644 (-1 until the first load step)
bool FixupLoadedModel(void *buffer);    // 0x000310F0

// FUNCTION: 0x001a4260
// Loads the .btv models of the track's traffic, one after the other through the load queue; true when all are in.
bool CB3TrafficSystem::UpdateModelLoad()
{
    CONV_STACK_THIS();
    if (g_trafficLoadMonitorId == -1)
        g_trafficLoadMonitorId = 0;
    switch (m_modelLoadState) {
    case 1:
    case 0x18:
        m_loadingModel = 0;
        m_modelRead = false;
        m_modelLoadId = 0;
        m_modelLoadState = 2;
    case 2:
        if (m_loadingModel >= m_numModels) {
            m_modelLoadState = 0x17;
            return true;
        } else {
            int laneIndex = g_vehicleList.IndexOf(m_modelIds[m_loadingModel]);
            char path[0x28];
            g_vehicleList.GetVehiclePath(path, *(CgsID *)g_trafficVehicleIds[laneIndex]);
            strcat(path, ".btv");
            m_modelRead = false;
            int bufferSize = (g_memoryManager.mode == 2) ? g_memoryManager.m_crashTrafficModels[0].size : g_memoryManager.m_raceTrafficModels[0].size;
            m_modelLoadId = g_loadQueue.Load(path, &m_modelRead, (void *)m_models[m_loadingModel], bufferSize);
            m_modelLoadState = 3;
            return false;
        }
    case 3:
        if (m_modelRead) {
            if (m_modelLoadId)
                FixupLoadedModel((void *)m_models[m_loadingModel]);
            m_modelLoadId = 0;
            m_loadingModel++;
            if (m_loadingModel == m_numModels) {
                m_modelLoadState = 0x17;
                return true;
            }
            m_modelLoadState = 2;
        }
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// 0x1A13F0: loads the traffic of a track (called from CB3World::Prepare until it returns true). States (+0x374F8; ResetAll
// sets 1): 1/0x18 get the memory for twelve models; 2 collects the ids of the vehicles in the track's traffic data; 3 loads
// their models (UpdateModelLoad) and sets up their springs and weights; 4 empties the pools and sets up everything else from the
// data: the kind of traffic, the first set of figures, junctions, nodes, lanes, lights, and the loads of the trailers.
// State 4 stays, so a call for the next race on the same track does only that.
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "camera/trackdata.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"
#include "world/trafficjunction.h"

#define g_worldTrackData IN_OBJECT(g_world, 0x12b764, int **)  // 0x0073A164 (a CTrackData)
extern const unsigned char g_trackVariantLanes[][3];    // 0x0039EE90 per track (g_trackVariants): the three loads that its trailers carry
void __stdcall StepSectionLoad(CLoadWorld *world, float t);

static __forceinline void TrafficLoad_AddId(CB3TrafficSystem *tw, CgsID id)
{
    tw->m_modelIds[tw->m_numModels] = id;
    tw->m_numModels++;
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

// One of the six lists of the traffic data.
static __forceinline void TrafficLoad_AddList(CB3TrafficSystem *tw, int list)
{
    for (int i = 0; i < tw->m_data->tables[list].count; i++) {
        // must stay written out here, not through TrafficLoad_AddId
        tw->m_modelIds[tw->m_numModels] = *(CgsID *)&tw->m_data->tables[list].entries[i];
        tw->m_numModels++;
    }
}

// One of the vehicles chosen one by one, if it is in use.
static __forceinline void TrafficLoad_AddMasked(CB3TrafficSystem *tw, int bit, int slot)
{
    if (tw->m_data->fixedMask & bit) {
        CgsID id = *(CgsID *)tw->m_data->fixedKeys[slot];
        if (id > 0)
            TrafficLoad_AddId(tw, id);
    }
}

// ONLY-MATCHING: UpdateLoad has aligned locals, so it must call these functions through wrappers.
static __forceinline bool TrafficLoad_ModelLoad(CB3TrafficSystem *tw) { return tw->UpdateModelLoad(); }
static __forceinline void TrafficLoad_Init(CB3TrafficSystem *tw) { tw->Init(); }
static __forceinline void TrafficLoad_SetCrashValues(CB3TrafficSystem *tw) { tw->SetModelCrashValues(); }
static __forceinline void TrafficLoad_Section(CB3TrafficSystem *tw) { StepSectionLoad((CLoadWorld *)tw, 0.0f); }
static __forceinline bool TrafficLoad_NodeInit(CRoadNode *node, const CNodeLinks *links) { return node->Init(links); }
static __forceinline void TrafficLoad_RegisterStats(CVehicleStats *s, CgsID id) { s->Register(id); }

#define tw this
// FUNCTION: 0x001a13f0
// The states are described above. Must stay: m_data read again at each use, the lock taken in both arms, and the frame's fifth
// row cleared with one vector store.
bool CB3TrafficSystem::UpdateLoad()
{
    switch (tw->m_loadState) {
    case 1:
    case 0x18: {
        CLock *lk = g_memoryManager.m_raceTrafficModels;
        int *held = tw->m_models;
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
        tw->m_loadState = 2;
    }
    // fall through
    case 2:
        if (tw->m_data) {
            TrafficLoad_AddList(tw, 0);
            TrafficLoad_AddList(tw, 1);
            TrafficLoad_AddList(tw, 2);
            TrafficLoad_AddList(tw, 3);
            TrafficLoad_AddList(tw, 4);
            TrafficLoad_AddList(tw, 5);
            TrafficLoad_AddMasked(tw, 1, 0);
            TrafficLoad_AddMasked(tw, 2, 1);
            TrafficLoad_AddMasked(tw, 4, 2);
            TrafficLoad_AddMasked(tw, 8, 3);
            TrafficLoad_AddMasked(tw, 0x10, 4);
        }
        tw->m_loadState = 3;
        // fall through
    case 3: {
        if (!TrafficLoad_ModelLoad(tw))
            return false;
        for (int i = 0; i < tw->m_numModels; i++) {
            CVehicleStats *s = &g_vehicleStats[i];
            s->m_cfg[0] = 0;
            // CVehicleSprings::SetDefaults in another order, which must stay
            s->m_springs.mass = 1000.0f;
            s->m_springs.frontSpringLength = 0.2f;
            s->m_springs.frontSpringForce = 60000.0f;
            s->m_springs.frontSpringDamping = 5000.0f;      // must stay the literal, not k5000
            s->m_springs.frontAttachHeight = 0.1f;
            s->m_springs.rearSpringLength = 0.2f;
            s->m_springs.rearSpringForce = 60000.0f;
            s->m_springs.rearSpringDamping = 5000.0f;
            s->m_springs.rearAttachHeight = 0.1f;
            TrafficLoad_RegisterStats(s, tw->m_modelIds[i]);
        }
        tw->m_loadState = 4;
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
            CVec4 *frame = (CVec4 *)tw->m_frames[i];
            frame[0] = g_vecX;
            frame[1] = g_vecY;
            frame[2] = g_vecZ;
            frame[3] = g_vecOrigin;
            frame[4].v = _mm_setzero_ps();
            CTrafficCar *c = (CTrafficCar *)tw->m_cars[i];
            ResetCarFields(c);
            c->index = 0xFF;                         // both stores must stay
            ((CTrafficCar *)tw->m_cars[i])->index = (unsigned char)i;
        }
        TrafficLoad_Init(tw);
        tw->m_sectionWindow = ((const CTrackData *)g_worldTrackData)->numSplits / 2;
        tw->m_maxDrivers = 0xFE;
        if (tw->m_data) {
            if (tw->m_data->flags & TRAFFICDATA_TIMED_SECTIONS) {
                CStageBase *cur = g_game.current;
                if (cur) {
                    CB3StageLogic *mode = cur->mode;
                    if (mode && mode->GetOfflineGameModeType() != 6 && mode->GetOnlineGameModeType() != 3 && mode->GetOnlineGameModeType() != 4)
                        mode->GetOnlineGameModeType();
                }
                tw->m_timedSections = 1;
            } else {
                tw->m_timedSections = 0;
            }
            tw->m_crossingSide = (tw->m_data->flags >> 1) & 1;     // TRAFFICDATA_CROSSING_SIDE
            if (tw->m_data->flags & TRAFFICDATA_SCRIPTED) {
                tw->m_scripted = 1;
                // Clears m_nextEvent and m_schedules of every node. The pointer must stay on m_nextEvent; m_schedules lies 0xE0 before it.
                unsigned char *flags = ((CRoadNode *)tw->m_nodes)->m_nextEvent;
                for (int n = 0; n < 255; n++, flags += sizeof(CRoadNode)) {
                    for (int k = 0; k < 4; k++) {
                        flags[k] = 0;
                        ((int *)(flags - 0xE0))[k] = 0;     // node->m_schedules[k]
                    }
                }
            } else {
                tw->m_scripted = 0;
            }
            tw->m_hasEdgeBits = ((void *)g_game.current == (void *)&g_game.crashSetup2P);
            tw->m_spawnStopped = 0;
            TrafficLoad_SetCrashValues(tw);
            tw->m_loadingSection = 1;
            tw->m_stage = 0;
            tw->m_sub = 0;
            do
                TrafficLoad_Section(tw);
            while (tw->m_loadingSection);

            tw->m_numJunctions = (unsigned char)tw->m_data->numJunctions;
            for (int i = 0; i < tw->m_numJunctions; i++) {
                CJunctionLaneSet *rec = &tw->m_data->junctions[i];
                CTrafficJunction *j = (CTrafficJunction *)tw->m_junctions[i];
                j->m_lanes = rec;
                j->m_state = 0;
                *(int *)j->m_queued = -1;
                j->m_lane2Car = 0xFF;
                j->m_lane3Car = 0xFF;
                j->m_crossingCar = 0xFF;
                j->m_secondCrossingCar = 0xFF;
                j->m_lane2WaitStart = 0.0f;
                j->m_lane3WaitStart = 0.0f;
                j->m_lastReleaseTime = 0.0f;
                j->m_lane2Waiting = 0;
                j->m_lane3Waiting = 0;
                j->m_crossing = 0;
                j->m_hasSecondEntry = rec->kind == 4;
            }
            tw->m_numNodes = (unsigned char)tw->m_data->numNodes;
            for (int i = 0; i < tw->m_numNodes; i++) {
                CRoadNode *node = (CRoadNode *)tw->m_nodes[i];
                const CNodeLinks *links = &tw->m_data->nodeLinks[i];
                if (!TrafficLoad_NodeInit(node, links))
                    return false;
                for (int k = 0; k < ((CRoadNode *)tw->m_nodes[i])->m_links->numLinks; k++) {
                    CTrafficPath *p = &g_trafficPaths[node->m_links->path[k]];
                    p->nodes[p->numNodes] = (unsigned char)i;
                    p->nodeLinks[p->numNodes] = (unsigned char)k;
                    p->numNodes++;
                }
            }
            tw->m_numLaneEntries = (unsigned char)tw->m_data->numLaneInfos;
            for (int i = 0; i < tw->m_numLaneEntries; i++) {
                CLaneInfo *info = &tw->m_data->laneInfos[i];
                ((CLaneEntry *)tw->m_laneEntries)[i].info = info;
                CTrafficPath *p = &g_trafficPaths[info->path];
                p->lanes[p->numLanes] = (unsigned char)i;
                p->numLanes++;
            }
            tw->m_numLights = (unsigned char)tw->m_data->numLights;
            for (int i = 0; i < tw->m_numLights; i++) {
                CTrafficLight *l = &tw->m_lights[i];
                CLightLanes *lanes = &tw->m_data->lightLanes[i];
                l->m_phase = 2;
                l->m_phaseStart = 0.0f;
                memset(l->m_queued, 0xFF, sizeof(l->m_queued));
                l->m_lanes = lanes;
                l->m_phaseLength = *(float *)l->m_timing;
            }
            for (int i = 0; i < tw->m_numLights; i++) {
                for (int k = 0; k < tw->m_lights[i].m_lanes->numGlows; k++) {
                    int bit = tw->m_lights[i].m_lanes->glows[k];
                    tw->m_controlledGlows[bit / 32] |= 1 << (bit % 32);
                }
            }
        } else {
            tw->m_numJunctions = 0;
            tw->m_numNodes = 0;
            tw->m_numLaneEntries = 0;
            tw->m_numLights = 0;
        }
        int v = TrackIndexOf(*(const CgsID *)&g_raceState.trackIdLo);
        tw->m_laneChoice[0] = g_trackVariantLanes[v][0];
        tw->m_laneChoice[1] = g_trackVariantLanes[v][1];
        tw->m_laneChoice[2] = g_trackVariantLanes[v][2];
        break;
    }
    }
    return true;
}
#undef tw

#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"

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
// Unloads the traffic of a track (from CB3World::Release): clears the nodes, vehicles and lane records, gives back the
// memory of the models, and sets both loads to start again (state 0x18). The lock pointers must stay compared as ints.
void __stdcall ReleaseTrafficSystem(void *traffic)
{
    CONV_ALIGN16_OBJ();
    CB3TrafficSystem *tw = (CB3TrafficSystem *)traffic;
    for (int node = 0; node < tw->m_numNodes; node++)
        ((CRoadNode *)tw->m_nodes)[node].Clear();
    for (int i = 0; i < 254; i++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)tw->m_drivers[i];
        driver->Reset();
        CTrafficAxle *axle = (CTrafficAxle *)driver;
        ClearAxle(&axle[0]);
        ClearAxle(&axle[1]);
    }
    for (int i = 0; i < 254; i++)
        ResetCarFields((CTrafficCar *)tw->m_cars[i]);
    for (int i = 0; i < tw->m_numModels; i++)
        g_vehicleStats[i].Unregister();
    CLock *lock = g_memoryManager.m_raceTrafficModels;
    int *modelValues = tw->m_models;
    int *modelKeys = (int *)tw->m_modelIds;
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
    tw->m_numModels = 0;
    tw->m_loadState = 0x18;
    tw->m_modelLoadState = 0x18;
}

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

// ---------------------------------------------------------------------------------------------
// The traffic's update per frame.
#include "vehicle/carfields.h"
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
#define g_trafficFrozenView IN_OBJECT(g_game, 0x28bf0, CQuatPos *)  // 0x004CFD90

// The racer's virtual calls Update makes.
struct CRacerCalls
{
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual CVec4 RangePosition();                  // +0x14 where distances to the traffic are measured from
    virtual int Progress();                         // +0x18 GetSlice, the slice of the track it is in; must stay int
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

// Counts one frame down for each removed vehicle; one whose 120 frames are over is free again (inlined in Update).
static __forceinline void TrafficDrainRemoved(CB3TrafficSystem *ts)
{
    CB3TrafficVehicle *d = ts->m_removedHead;
    if (!d)
        return;
    int k = ts->m_removedRingHead;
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
            if (++ts->m_removedRingHead >= 0x20)
                ts->m_removedRingHead = 0;
            if (ts->m_freeHead == 0) {
                ts->m_freeHead = d;
                ts->m_freeTail = d;
                d->m_next = 0;
            } else {
                ts->m_freeTail->m_next = d;
                d->m_next = 0;
                ts->m_freeTail = d;
            }
            ts->m_numUsedDrivers--;
            moved = true;
        }
        CB3TrafficVehicle *h = ts->m_removedHead;
        if (!h || d == ts->m_removedTail)
            return;
        if (moved) {
            d = h;
            k = ts->m_removedRingHead;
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
    CVec4         m_velocity;           // +0x40 of its car
    CVec4         m_rangePos;           // +0x50 CTrafficRacer::rangePos
    int           m_boxX, m_boxZ;       // +0x60 the extents of its model's box (floats, copied as ints)
    unsigned char active;               // +0x68
    unsigned char m_hornOn;
};

// 0x1A20F0 CB3TrafficSystem::Update, every frame:
// - frees removed vehicles whose time is over;
// - finds the slice and lap of the leading local player, and by them or by the time starts the next set of figures;
// - notes where each racer is, how fast and how big (CTrafficRacer);
// - moves the lane records in use: speed, way along the lane, place among the others;
// - updates the vehicles in use, then the places of the towed ones;
// - updates junctions and lights;
// - brings new traffic: round each local player, or, with a plan or timed sets, from all nodes.
// The order of the declarations and stores must stay as it is, and so must the values read again.
// FUNCTION: 0x001a20f0
void UpdateTrafficSystem(void *traffic)
{
    CB3TrafficSystem *tw = (CB3TrafficSystem *)traffic;
    unsigned short progress[2];
    int racers;
    CRacerViewRec view[TRAFFIC_MAX_RACERS];
    char *list[TRAFFIC_MAX_CARS];
    if (!tw->m_active)
        return;
    TrafficDrainRemoved(tw);
    // With two local players (m_hasEdgeBits) that of the one who has driven further without a crash, else player 0's.
    unsigned short leadProgress;    // GAME BUG (0x1A20F0, kept for matching): unset when no racer's +0x1358 is > 0
    unsigned char leadLap;
    if (tw->m_hasEdgeBits) {
        CRacer *rcs[2];
        float best = 0.0f;
        racers = 2;
        for (int r = 0; r < 2; r++) {
            CRacer *rc = &g_raceState.racerPool[r];
            rcs[r] = rc;
            unsigned short p = ((CRacerCalls *)rc)->Progress();
            progress[r] = p;
            float v = rc->progress.cleanDistance;
            if (v > best) {
                leadProgress = p;
                leadLap = (unsigned char)(rc->progress.lap + 1);
                best = v;
            }
        }
    } else {
        CRacer *rc = &g_raceState.racerPool[0];
        racers = 1;
        int p = ((CRacerCalls *)rc)->Progress();
        // ONLY-MATCHING: the three arms do the same.
        if (p > 7)
            leadProgress = p;
        else if (p > 3)
            leadProgress = p;
        else
            leadProgress = p;
        leadLap = (unsigned char)(rc->progress.lap + 1);
        progress[0] = p;
    }
    float now = g_worldTime;
    if (tw->m_loadingSection) {
        TrafficStepSectionLoad(tw, now);
    } else if (tw->m_timedSections) {
        if (tw->m_nextSectionTime > 0.0f && now > tw->m_nextSectionTime)
            tw->m_loadingSection = 1;
    } else {
        unsigned short from = tw->m_nextSectionSlice;
        unsigned char lap = tw->m_nextSectionLap;
        if ((int)lap + (int)from > 0 && leadProgress >= from
            && (int)leadProgress <= (int)(tw->m_sectionWindow + from) && leadLap == lap)
            tw->m_loadingSection = 1;
    }
    // The racers as the traffic sees them.
    int count = g_raceState.numRacers;
    for (int i = 0; i < count; i++) {
        CRacer *car = g_raceState.racers[i];
        // The car's velocity must stay read in each arm.
        const CCarFieldsAfter<CCarVtbl> *ent = (const CCarFieldsAfter<CCarVtbl> *)g_entitySlots[i].obj;
        if (car->progress.kind == 0) {
            CVec4 velocity;
            velocity = ent->Velocity();
            view[i].m_hornOn = car->progress.hornOn;
            const CTrafficBody *phys = (const CTrafficBody *)car->model;
            int x = *(const int *)&phys->boxMax.x;
            int z = *(const int *)&phys->boxMax.z;
            // ONLY-MATCHING: both arms do the same.
            if ((int)ent > 3)
                view[i].m_velocity = velocity;
            else
                view[i].m_velocity = velocity;
            view[i].m_boxZ = z;
            view[i].active = 1;
            view[i].m_boxX = x;
            if (g_trafficFrozenFlag) {
                view[i].m_matrix = g_trafficFrozenView.ToMatrix();
                view[i].m_rangePos = g_trafficFrozenView.pos;
            } else {
                view[i].m_matrix = car->Matrix();
                view[i].m_rangePos = ((CRacerCalls *)car)->RangePosition();
            }
        } else {
            CVec4 velocity;
            const CTrafficBody *phys = (const CTrafficBody *)car->model;    // must stay read before velocity in this arm
            velocity = ent->Velocity();
            int x = *(const int *)&phys->boxMax.x;
            int z = *(const int *)&phys->boxMax.z;
            view[i].active = 0;
            view[i].m_velocity = velocity;
            view[i].m_boxX = x;
            view[i].m_boxZ = z;
            view[i].m_hornOn = 0;
            view[i].m_matrix = car->Matrix();
            view[i].m_rangePos = ((CRacerCalls *)car)->RangePosition();
        }
    }
    for (int i = 0; i < count; i++) {
        tw->m_numInRange[i] = 0;
        tw->m_numAiNearCars[i] = 0;
        tw->m_numNearCars[i] = 0;
    }
    // The lane records in use.
    char *laneCar = (char *)tw->m_cars;
    int n = 0;
    unsigned short word = 0;
    for (int base = 0; base < 0xFE; base += 0x20, word++) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        unsigned bits = tw->m_usedRoutes[word];
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = laneCar;
            b <<= 1;
            laneCar += sizeof(CTrafficCar);
        } while (--j);
    }
    int hudCars = g_numFlowCars;
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->UpdateSpeed(hudCars, *(bool *)&tw->m_timedSections, *(bool *)&tw->m_scripted);
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->Advance(*(bool *)&tw->m_scripted);
    for (int i = 0; i < n; i++)
        if (((CTrafficCar *)list[i])->m_flags & 1)
            ((CTrafficCar *)list[i])->SettleOnLane();
    // The vehicles in use.
    char *rec = (char *)tw->m_drivers;
    unsigned short w = 0;
    n = 0;
    unsigned bits = tw->m_usedDrivers[0];
    for (int base = 0; base < tw->m_maxDrivers; base += 0x20) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = rec;
            b <<= 1;
            rec += sizeof(CB3TrafficVehicle);
        } while (--j);
        w++;
        bits = tw->m_usedDrivers[w];
    }
    for (int i = 0; i < n; i++)
        ((CB3TrafficVehicle *)list[i])->Update((CTrafficRacer *)view, count);
    for (int i = 0; i < n; i++)
        if (((CB3TrafficVehicle *)list[i])->m_leader)
            ((CB3TrafficVehicle *)list[i])->UpdateTrailerPosition();
    for (int i = 0; i < tw->m_numJunctions; i++)
        TrafficUpdate_Junction((CTrafficJunction *)tw->m_junctions[i], *(bool *)&tw->m_crossingSide, now);
    for (int i = 0; i < tw->m_numLights; i++)
        tw->m_lights[i].Update(now);
    if (tw->m_loadingSection)
        return;
    if (!tw->m_scripted && !tw->m_timedSections) {
        for (int i = 0; i < racers; i++)
            TrafficUpdateRacerSection(progress[i], tw, now, i);
        return;
    }
    for (int k = 0; k < tw->m_numNodes; k++)
        for (int i = 0; i < racers; i++)
            TrafficUpdateNodeLinks((CRoadNode *)tw->m_nodes[k], *(bool *)&tw->m_scripted, i, now,
                                   *(bool *)&tw->m_timedSections);
}

// ==== data this file owns ====
#include "core/startvalue.h"
#include "core/vec4init.h"
int g_unusedTrafficMonitorIds[5] = { -1, -1, -1, -1, -1 };       // 0x003F7630 (nothing reads them, nor those behind the next)
int g_trafficLoadMonitorId = -1;                                  // 0x003F7644
int g_unusedTrafficMonitorIds2[6] = { -1, -1, -1, -1, -1, -1 };   // 0x003F7648
unsigned char g_trafficLaneMask[0x3E80];                 // 0x00494F00
unsigned char g_edgeBits[4000];                          // 0x00498D80
// ==== end of data ====
