// The road nodes of the traffic system (CRoadNode): when and where new traffic appears on the roads that meet at a node, which
// vehicle it is, and which way a car takes there.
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
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "world/trafficsystem.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order.
const float krSpawnJitter      = 0.3f;
const float krSecondsPerMinute = 60.0f;
const float krJunctionReach    = 160.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// The code below has some of them as numbers (0.3f, 160.0f), which must stay: a name would change the order of its instructions.
inline float UnplacedConstants516(float r) { return r * krSpawnJitter + r * krJunctionReach; }

#define g_roadNet IN_OBJECT(g_world, 0x4de0, CRoadNetwork *)  // 0x006137E0, the traffic system; CRoadNetwork's functions do not use it
#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80
#include "game/gameobj.h"
#include "hud/playercars.h"
#include "vehicle/entitytable.h"

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

// The body of TestEdgeBit 0x1A4150, inlined in StartDueCars. It must return the comparison, not two constants.
static inline bool EdgeBitSet(int side, unsigned short index)
{
    if (g_trafficSystem.m_hasEdgeBits == 0)
        return false;
    unsigned char bits = gauTrafficSegmentLock8[index >> 2];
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

// Appends a byte to a link's ring.
static inline void RingPush(CLinkRing *ring, unsigned char value)
{
    ring->data[ring->tail] = value;
    ring->tail++;
    ring->count++;
    if (ring->tail >= ring->capacity)
        ring->tail = 0;
}

// CRoadNode::CanUse 0x1A6610, inlined in StartDueCars. The path index must stay read twice.
static __forceinline bool NodeCanUse(const CRoadNode *node, int link, int side, int point)
{
    CTrafficPath *path = (node->m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[node->m_links->path[link]];
    if (point >= path->curve.m_table->count)
        return false;
    if (point == 0 && node->m_alwaysFree)
        return true;
    if (EdgeBitSet(side, (unsigned short)(path->laneBase + point)))
        return false;
    return true;
}
#include "fx/effectsmanager.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"


static __forceinline CTrafficPath *LinkPath(int index)
{
    return (index == 0xFF) ? 0 : &g_trafficPaths[index];
}

static inline int LinksScripted(const CNodeLinks *l)
{
    return (l->m_specialFlags & NODESPECIAL_FREE) || (l->m_specialFlags & NODESPECIAL_VEHICLE);
}

// The next set of gaps of the link's table for this car (NextTable 0x1A6860 for the link itself); 0 if it has none.
static __forceinline CLaneLimits *TakeTable(CRoadNode *node, int link, CTrafficCar *car)
{
    if (node->m_tables[link]->count <= 0) {
        car->gapTableSlot = 0xFF;
        return 0;
    }
    car->gapTableSlot = node->m_cursor[link];
    node->m_cursor[link]++;
    node->m_cursor[link] = node->m_cursor[link] % node->m_tables[link]->count;
    if (node->m_tables[link] == 0)
        car->gapTableSlot = 0xFF;
    return node->m_tables[link];
}
#include "core/matrix.h"
#include "core/maths.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "game/memoryblock.h"
#include "physics/vehiclestats.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"
#include "world/worldstream.h"
#include "cg1/intersection.h"
#include "render/viewrender.h"
#include <stdlib.h>
#include "core/vec4init.h"
#include "world/trafficjunction.h"
#include "core/startvalue.h"
#include "core/vec4init.h"
extern unsigned char gauTrafficSegmentLock8[4000];
void __stdcall StartScheduled(CRoadNode *node, int link, float t);
CSpawnEntry *PickSpawnEntry(int kind);

// FUNCTION: 0x001a5680
// Sets a node up for its record in the track's traffic data: no times, empty rings, the first set of gaps, then the times of the first
// vehicles. LinksScripted must stay two tests that give an int.
bool CRoadNode::Init(const CNodeLinks *links)
{
    for (int group = 0; group < 4; group++)
        for (int slot = 0; slot < 7; slot++)
            m_nextTimes[group][slot] = 0;
    m_links = (CNodeLinks *)links;
    m_alwaysFree = LinksScripted(links);
    memset(m_pad94, 0, sizeof(m_pad94));
    for (int link = 0; link < links->numLinks; link++) {
        m_ring[link].count = 0;
        m_ring[link].head = 0;
        m_ring[link].tail = 0;
        m_cursor[link] = 0;
    }
    if (!g_trafficScripted)
        RefreshTimes(0.0f, false);
    return true;
}

// FUNCTION: 0x001a5790
// Sets the times at which the next vehicle of each kind appears on each link; with `onlyDue` only those that are over. Kind 6, the
// special vehicles, is due at once. ((float *)this)[0x27 + g * 7 + slot] is m_nextTimes[g][slot].
// `cell` must stay local to the onlyDue arm.
void CRoadNode::RefreshTimes(float t, bool onlyDue)
{
    if (m_alwaysFree || !g_trafficTimedSections) {
        for (int g = 0; g < m_links->numLinks; g++) {
            for (int slot = 1; slot < 7; slot++) {
                if (m_flows[g][slot] > 0.0f) {
                    if (slot < 6) {
                        if (onlyDue) {
                            float *cell = &((float *)this)[0x27 + g * 7 + slot];
                            if (t >= *cell)
                                *cell = RandomTime(g, slot, t);
                        } else {
                            ((float *)this)[0x27 + g * 7 + slot] = RandomTime(g, slot, t);
                        }
                    } else {
                        ((float *)this)[0x27 + g * 7 + slot] = t;
                    }
                }
            }
        }
    }
}

// Each frame: starts the traffic that is due at the node. With `scripted` the planned traffic (StartScheduled; while a crash scene runs
// as if 45 seconds had passed), else the free traffic (StartDueCars; with timed sections only at nodes with m_alwaysFree).
// FUNCTION: 0x001a5880
// The two StartScheduled calls must stay, not one call with a ?: argument.
void CRoadNode::UpdateLinks(bool scripted, int side, unsigned short offset, float now, bool timedSections)
{
    if (scripted) {
        for (int i = 0; i < m_links->numLinks; i++) {
            if (g_crashSceneActive) {
                StartScheduled(this, i, 45.0f);            // must stay a number (0x003B1770)
            } else {
                StartScheduled(this, i, now);
            }
        }
    } else if (m_alwaysFree || !timedSections) {
        for (int i = 0; i < m_links->numLinks; i++) {
            StartDueCars(i, side, offset, now);
        }
    }
}

// Free traffic on one link: the kinds whose time has come are put into the link's ring; if a car may start there (CanUse), the
// oldest of them becomes a vehicle (SpawnOnLink) and gets its set of gaps to other cars.
// FUNCTION: 0x001a5910
__declspec(noinline) void CRoadNode::StartDueCars(int link, int side, unsigned short offset, float now)
{
    struct { int idLow, idHigh; } key;           // must stay one 8-byte local
    unsigned char paint;
    struct { int idLow, idHigh; } trailerId;
    trailerId.idLow = 0;
    trailerId.idHigh = 0;
    unsigned char trailerPaint = 0;
    unsigned char first, last;
    if (m_links->m_specialFlags & NODESPECIAL_VEHICLE) {
        first = 6;
        last = 7;
    } else {
        first = 0;
        last = 6;
    }
    for (unsigned char kind = first; kind < last; kind++) {
        if (m_flows[link][kind] > 0.0f) {
            float *cell = (float *)&m_nextTimes[link][kind];
            if (now > *cell) {
                if (m_ring[link].count < 2) {
                    RingPush(&m_ring[link], kind);
                    *cell = RandomTime(link, kind, now);
                }
            }
        }
    }
    unsigned short pos = (unsigned short)(m_links->point[link] + offset);
    if (!NodeCanUse(this, link, side, pos))
        return;
    if (m_ring[link].count <= 0)    // must stay read here, not through `ring`
        return;
    CLinkRing *ring = &m_ring[link];
    unsigned char *slot = ring->data + ring->head;
    ring->count--;
    ring->head = (ring->head + 1 >= ring->capacity) ? 0 : ring->head + 1;
    int type = *slot;
    if (m_links->m_specialFlags & NODESPECIAL_VEHICLE) {
        *(unsigned __int64 *)&key = SpecialVehicleId();
        unsigned char which = m_links->m_flags;
        if (which & NODEVEHICLE_TYPE_6) {
            type = 6;
        } else if (which & NODEVEHICLE_L_TRAIN) {
            type = TRAFFICTYPE_L_TRAIN;
        } else if (which & NODEVEHICLE_TRAM) {
            type = TRAFFICTYPE_TRAM;
        } else if (which & NODEVEHICLE_MONORAIL) {
            type = TRAFFICTYPE_MONORAIL;
        } else {
            type = (which & NODEVEHICLE_TYPE_10) ? 10 : 0;
        }
        paint = 0;                  // must stay here, after the chain
    } else {
        CSpawnEntry *entry = PickSpawnEntry(type);
        key.idLow = entry->keyA;
        key.idHigh = entry->keyB;
        paint = entry->PickColour();
    }
    // Only a big rig has a trailer.
    int trailerType;
    if (type == TRAFFICTYPE_BIG_RIG) {
        trailerType = TRAFFICTYPE_TRAILER;
        CSpawnEntry *entry = PickSpawnEntry(trailerType);
        trailerId.idLow = entry->keyA;
        trailerId.idHigh = entry->keyB;
        trailerPaint = entry->PickColour();
    } else {
        trailerType = 0;
    }
    float speedMph = *(float *)m_speeds[link];
    CTrafficPath *path = (m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[m_links->path[link]];
    CB3TrafficVehicle *vehicle = g_trafficSystem.SpawnOnLink(type, key.idLow, key.idHigh, trailerType, trailerId.idLow,
                                                   trailerId.idHigh, path, (float)pos, speedMph, *(float *)&m_flows[link][type], paint, trailerPaint, 0);
    // It gets the next set of gaps of the link's table.
    if (vehicle && !(vehicle->m_flags & TRAFFICFLAG_SPECIAL)) {
        CTrafficCar *route = vehicle->m_route;
        unsigned char *out = &route->gapTableSlot;
        CLaneLimits *gaps;
        if (m_tables[link]->count <= 0) {
            *out = 0xFF;
            gaps = 0;
        } else {
            *out = m_cursor[link];
            m_cursor[link]++;
            m_cursor[link] = m_cursor[link] % m_tables[link]->count;
            if (m_tables[link] == 0)
                *out = 0xFF;
            gaps = m_tables[link];
        }
        vehicle->m_route->gapTable = gaps;
    }
}

// FUNCTION: 0x001a5c70
// Planned traffic on one link: spawns the next event of its schedule once its time has come.
void __stdcall StartScheduled(CRoadNode *node, int link, float t)
{
    CLinkSchedule *sch = (CLinkSchedule *)node->m_schedules[link];
    if (sch && node->m_nextEvent[link] < sch->numReady) {
        CLinkEvent *ev = &sch->events[node->m_nextEvent[link]];
        if (ev->time <= t) {
            int trailerType = (ev->type != TRAFFICTYPE_BIG_RIG) - 1 & TRAFFICTYPE_TRAILER;      // else 0
            float speedMph = *(float *)node->m_speeds[link];
            int index = node->m_links->path[link];
            float p = LinkPath(index)->curve.ParamAt(sch->t);
            g_trafficSystem.SpawnOnLink(ev->type, ev->key[0], ev->key[1], trailerType, ev->trailerIdLo, ev->trailerIdHi, LinkPath(index), p,
                                       speedMph, node->m_flows[link][ev->type], ev->arg[0], ev->arg[1], ev->arg[2]);
            node->m_nextEvent[link]++;
        }
    }
}

// FUNCTION: 0x001a5d70
void CRoadNode::Clear()
{
    for (int i = 0; i < 4; i++) {
        m_speeds[i] = 0;
        m_flows[i] = 0;
        m_tables[i] = 0;
        m_nextEvent[i] = 0;
        m_schedules[i] = 0;
        for (int j = 0; j < 7; j++)
            m_nextTimes[i][j] = 0;
    }
    m_links = 0;
}

// FUNCTION: 0x001a5dc0
// `add` plus the time to the next vehicle: a minute divided by the vehicles per minute, 30% more or less.
float CRoadNode::RandomTime(int link, int kind, float add)
{
    unsigned random = g_trafficRandom.Int();
    float base = krSecondsPerMinute / m_flows[link][kind];
    float centred = (float)random * g_breakerRandScale - 0.5f;     // must stay this global (0x54F46C), not krRandomIntToUnit
    float jitter = (centred + centred) * base;          // must stay a statement of its own
    return jitter * 0.3f + base + add;
}

// FUNCTION: 0x001a5e30
// Picks a weighted-random traffic spawn entry from the table for the given vehicle kind.
CSpawnEntry *PickSpawnEntry(int kind)
{
    CTrafficData *data = g_trafficSystem.m_data;
    CSpawnEntry *entries;
    int count;
    int totalWeight;
    MATCH_VOLATILE int unset;           // GAME BUG (0x1A5E30, kept for matching): the default case reads variables that were never set
    switch (kind) {
    case TRAFFICTYPE_CAR:
        entries = data->tables[0].entries; count = data->tables[0].count; totalWeight = data->tables[0].weightSum;
        break;
    case TRAFFICTYPE_VAN:
        entries = data->tables[1].entries; count = data->tables[1].count; totalWeight = data->tables[1].weightSum;
        break;
    case TRAFFICTYPE_BUS:
        entries = data->tables[2].entries; count = data->tables[2].count; totalWeight = data->tables[2].weightSum;
        break;
    case TRAFFICTYPE_TRUCK:
        entries = data->tables[3].entries; count = data->tables[3].count; totalWeight = data->tables[3].weightSum;
        break;
    case TRAFFICTYPE_BIG_RIG:
        entries = data->tables[4].entries; count = data->tables[4].count; totalWeight = data->tables[4].weightSum;
        break;
    case TRAFFICTYPE_TRAILER:
        entries = data->tables[5].entries; count = data->tables[5].count; totalWeight = data->tables[5].weightSum;
        break;
    default:
        entries = (CSpawnEntry *)unset; count = unset; totalWeight = unset;
        break;
    }
    if (count == 1)
        return entries;
    int roll = (int)(g_trafficRandom.Int() % (unsigned)totalWeight);
    int cumulative = 0;
    for (int i = 0; i < count; i++) {
        cumulative += entries[i].weight;
        if (roll <= cumulative)
            return &entries[i];
    }
    return 0;
}

// The id of the one vehicle (CTrafficData::fixedKeys) that a node for special traffic starts, 0 = none.
// FUNCTION: 0x001a5f40
unsigned __int64 CRoadNode::SpecialVehicleId()
{
    const unsigned __int64 *ids = (const unsigned __int64 *)g_trafficSystem.m_data;
    unsigned char which = m_links->m_flags;
    if (which & NODEVEHICLE_TYPE_6)
        return ids[0];
    if (which & NODEVEHICLE_L_TRAIN)
        return ids[1];
    if (which & NODEVEHICLE_TRAM)
        return ids[2];
    if (which & NODEVEHICLE_MONORAIL)
        return ids[3];
    if (which & NODEVEHICLE_TYPE_10)
        return ids[4];
    return 0;
}

// FUNCTION: 0x001a5f90
unsigned char CSpawnEntry::PickColour()
{
    int sum = 0;
    unsigned r = g_trafficRandom.Int() % 100;
    unsigned char i = 0;
    do {
        sum += colourPercent[i];
        if ((int)r <= sum)
            return i;
        i++;
    } while (i < 8);
    return i;
}

// Fills each lane with cars from this node to the next one on it, or to its end (FillLink). `markers`: places to keep free.
// FUNCTION: 0x001a5fe0
void CRoadNode::FillLinks(int markers, int numMarkers)
{
    CONV_STACK_THIS();
    for (int k = 0; k < m_links->numLinks; k++) {
        int index = m_links->path[k];
        CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
        int pos = m_links->point[k];
        int outLink, outPos;            // outLink is not needed
        if (!g_roadNet.FindLinkAfter(path, pos, &outLink, &outPos))
            outPos = path->curve.m_table->count - 1;
        FillLink(k, pos, outPos, 0, markers, numMarkers, 0);
    }
}
// FUNCTION: 0x001a6070 ?FillLink@CRoadNode@@QAEXHHHHHH_N@Z
// Spawns the traffic of one node link over the point span [min(pos, point), max(pos, point)]: the number of cars is
// span / (speed mph * 0.44704) / 60 * the sum of the link's first six rates (kinds 0 to 5). Each one is placed evenly or at random
// spaces, then moved by up to 30 % of its whole parameter (not of the space, so the farther along the path, the more) and kept
// within the span; checked with CanUse, typed with PickKind / PickSpawnEntry and spawned
// with SpawnOnLink; a car within 160 m of one of the `numMarkers` start markers (CLineMarker, 0x10 bytes) is removed again. With `mode` set and no car
// already inside, the length that the number comes from reaches on to the nearer of the two cars around the span.
// This form is fragile: the locals, their order and the products written in steps must stay.
void CRoadNode::FillLink(int link, int pos, int point, int side, int markers, int numMarkers, bool mode)
{
    struct { int idLow, idHigh; } trailerId;
    trailerId.idLow = 0;
    trailerId.idHigh = 0;
    unsigned char trailerPaint = 0;
    int index = m_links->path[link];
    CTrafficPath *path = index == 0xFF ? 0 : &g_trafficPaths[index];
    if (m_links->m_specialFlags & NODESPECIAL_VEHICLE)
        return;
    int lo, hi;
    if (pos < point) {
        lo = pos;
        hi = point;
    } else {
        lo = point;
        hi = pos;
    }
    float span;
    if (mode) {
        unsigned char carIndex = g_laneCars[path->laneBase + lo];
        int end;
        CTrafficCar *behind;                // must stay looked up in each arm
        if (carIndex == 0xFF) {
            end = path->curve.m_table->count - 1;
            behind = GetTrafficCar(path->firstCar);
        } else {
            CTrafficCar *car = &g_trafficCars[carIndex];
            end = (int)car->pathParam;
            behind = GetTrafficCar(car->carFollowing);
        }
        int start;
        if (!behind)
            start = 0;
        else
            start = (int)behind->pathParam;
        if (end < hi)
            span = path->curve.m_table->entries[hi].distance - path->curve.m_table->entries[lo].distance;
        else if (end - hi < lo - start)
            span = path->curve.m_table->entries[end].distance - path->curve.m_table->entries[lo].distance;
        else
            span = path->curve.m_table->entries[hi].distance - path->curve.m_table->entries[start].distance;
    } else {
        span = path->curve.m_table->entries[hi].distance - path->curve.m_table->entries[lo].distance;
    }
    float sum = 0.0f;
    const float *rate = m_flows[link];
    for (int k = 6; k; k--)
        sum += *rate++;
    if (sum <= 0.0f)
        return;
    float speed = *(float *)m_speeds[link] * 0.44704f;
    if (speed <= 0.0f)
        return;
    float minutes = span / speed * 0.016666668f;
    float numCars = minutes * sum;
    if (numCars < 0.5f)
        return;
    float spacing = span / numCars;
    int total = (int)(numCars + 0.5f);
    for (int i = 0; i < total; i++) {
        float step;
        if (!g_trafficTimedSections && !g_trafficScripted)
            step = (float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale * spacing;
        else
            step = spacing;
        float spanStart = (float)lo;          // must stay here in the loop, lo first
        float spanEnd = (float)hi;
        float param = path->curve.ParamAt((float)i * step) + spanStart;
        float signedRand = ((float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale - 0.5f) * 2.0f;
        float jitter = signedRand * param * 0.3f;
        param += jitter;
        if (spanStart > param) param = spanStart;
        if (param > spanEnd) param = spanEnd;
        if (!CanUse(link, side, (int)param))
            continue;
        int slot = PickKind(link, sum);
        struct { int idLow, idHigh; } key;       // must stay one 8-byte local
        unsigned char paint;
        if (m_links->m_specialFlags & NODESPECIAL_VEHICLE) {
            *(unsigned __int64 *)&key = SpecialVehicleId();
            paint = 0;
        } else {
            CSpawnEntry *entry = PickSpawnEntry(slot);
            key.idLow = entry->keyA;
            key.idHigh = entry->keyB;
            paint = entry->PickColour();
        }
        int trailerType;
        if (slot == TRAFFICTYPE_BIG_RIG) {
            trailerType = TRAFFICTYPE_TRAILER;
            CSpawnEntry *trailerEntry = PickSpawnEntry(trailerType);
            trailerId.idLow = trailerEntry->keyA;
            trailerId.idHigh = trailerEntry->keyB;
            trailerPaint = trailerEntry->PickColour();
        } else {
            trailerType = 0;
        }
        CB3TrafficVehicle *vehicle = g_trafficSystem.SpawnOnLink(slot, key.idLow, key.idHigh, trailerType, trailerId.idLow,
                                                       trailerId.idHigh, path, param, *(float *)m_speeds[link], m_flows[link][slot],
                                                       paint, trailerPaint, 0);
        if (!vehicle)
            return;
        unsigned char *cursor = &vehicle->m_route->gapTableSlot;
        CLaneLimits *gaps;
        if (m_tables[link]->count <= 0) {
            *cursor = 0xFF;
            gaps = 0;
        } else {
            *cursor = m_cursor[link];
            m_cursor[link]++;
            m_cursor[link] = m_cursor[link] % m_tables[link]->count;
            if (!m_tables[link])
                *cursor = 0xFF;
            gaps = m_tables[link];
        }
        vehicle->m_route->gapTable = gaps;
        vehicle->m_route->laneSpeed = *(float *)m_speeds[link];
        CTrafficCar *car = vehicle->m_route;
        if (!car->gapTable && !g_trafficTimedSections && !g_trafficScripted) {
            float signedRand = (g_trafficRandom.Float() - 0.5f) * 2.0f;
            float jitter = signedRand * car->laneSpeed * 0.15f;
            car->laneSpeed += jitter;
        }
        for (int k = 0; k < numMarkers; k++) {
            CVec4 diff;
            diff.v = _mm_sub_ps((*(const CVec4 **)(markers + k * 0x10))->v, vehicle->m_matrix.row[3].v);
            diff.y = 0.0f;
            if (diff.Length() < 160.0f) {
                vehicle->Remove();
                break;
            }
        }
    }
}

// FUNCTION: 0x001a6590
// A random vehicle kind, weighted by the rates of the link; `rateSum` is their sum.
int CRoadNode::PickKind(int link, float rateSum)
{
    unsigned r = g_trafficRandom.Int();
    float limit = (float)r * g_breakerRandScale * rateSum;      // must stay this global (0x54F46C)
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        if (i == TRAFFICTYPE_TRAILER)   // 11, so never true here
            continue;
        sum += m_flows[link][i];
        if (sum > limit)
            return i;
    }
    return 1;
}

// Whether a car may start at this point of the lane: the lane is that long, and with two local players the point does not lie in
// the stretch around the other one. `side` is the player.
// FUNCTION: 0x001a6610
bool CRoadNode::CanUse(int link, int side, int point)
{
    int index = m_links->path[link];        // must stay an int
    CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
    if (point >= path->curve.m_table->count)
        return false;
    if (point == 0 && m_alwaysFree)
        return true;
    if (g_trafficSystem.TestEdgeBit(side, (unsigned short)(path->laneBase + point)))
        return false;
    return true;
}

// FUNCTION: 0x001a6680
// Which of the node's lanes a car of the kind `type` that comes on lane `link` goes on with: returns how many lanes aside (0 = it stays)
// and in *dir the side (1 = lower numbers, to the left). *flow is the flow the car belongs to, in vehicles per minute: as many stay as the
// lane has flow after the node, the rest is spread over the lanes beside it by theirs. *flow becomes the flow of the lane chosen.
// The two arms that set *flow = own must stay apart.
int CRoadNode::PickOffset(unsigned char *dir, int type, int link, float *flow)
{
    float rest = *flow;
    float own = m_flows[link][type];
    int k = 0;
    if (m_links->numLinks == 1 || m_alwaysFree || own >= *flow) {
        *flow = own;
    } else if (g_trafficRandom.Float() * rest <= own) {
        *flow = own;
    } else {
        // The lanes on both sides, the nearest first.
        rest -= own;
        for (k = 1; k < m_links->numLinks; k++) {
            float lower = (link - k >= 0) ? m_flows[link - k][type] : 0.0f;
            float higher;
            if (link + k < m_links->numLinks) {
                higher = m_flows[link + k][type];
            } else {
                higher = 0.0f;
            }
            float both = higher + lower;
            if (!(both <= 0.0f)) {
                if (g_trafficRandom.Float() * rest <= both) {
                    if (lower <= 0.0f) {
                        *dir = 0;
                        *flow = higher;
                    } else if (higher <= 0.0f) {
                        *dir = 1;
                        *flow = lower;
                    } else if (g_trafficRandom.Float() * both <= lower) {
                        *dir = 1;
                        *flow = lower;
                    } else {
                        *dir = 0;
                        *flow = higher;
                    }
                    break;
                }
                rest -= both;
            }
        }
    }
    if (k == m_links->numLinks)
        k = 0;
    return k;
}

// The table of gaps of the lane `offset` lanes beside lane `base`; *outCursor = which set of it is this car's (dealt out in turn).
// FUNCTION: 0x001a6860
CLaneLimits *CRoadNode::NextTable(bool minus, int base, unsigned char offset, unsigned char *outCursor)
{
    int i = minus ? base - offset : base + offset;
    if (m_tables[i]->count <= 0) {
        *outCursor = 0xFF;
        return 0;
    }
    *outCursor = m_cursor[i];
    m_cursor[i]++;
    m_cursor[i] = m_cursor[i] % m_tables[i]->count;
    if (m_tables[i] == 0)
        *outCursor = 0xFF;
    return m_tables[i];
}

// FUNCTION: 0x001a68d0
// Gives a set of the link's table of gaps to every car on the path of `linkIndex` from this node to the next one; cars that are
// about to turn off get none. Must stay a member function.
void CRoadNode::AssignLinkCars(int linkIndex)
{
    CRoadNode *node = this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = LinkPath(m_links->path[linkIndex]);
    m_cursor[linkIndex] = 0;
    int startPos = m_links->point[linkIndex];
    int outLink, outPos;                // outLink is not needed
    if (!g_roadNet.FindLinkAfter(path, startPos, &outLink, &outPos))
        outPos = path->curve.m_table->count - 1;
    int endPos = outPos;
    unsigned char carId = laneCars[path->laneBase + startPos];
    CTrafficCar *car = GetTrafficCar(carId);
    if (car) {
        float endPosF = (float)endPos;
        do {
            if (endPosF < car->pathParam)
                break;
            if (car->lanesToExit == 0) {
                car->gapTable = TakeTable(node, linkIndex, car);
            } else {
                car->gapTableSlot = 0xFF;
                car->gapTable = 0;
            }
            unsigned short carPos = (unsigned short)(int)car->pathParam;
            unsigned char nextId = laneCars[carPos + path->laneBase + 1];
            if (nextId == 0xFF || nextId == carId)
                break;
            carId = nextId;
            car = &g_trafficCars[nextId];
        } while (car);
    }
}

// FUNCTION: 0x001a6a30
// Spawns all events of a link's schedule at once, each at its own place on the path.
void __stdcall CRoadNode::StartWholeSchedule(int link)
{
    CRoadNode *node = this;
    CLinkSchedule *sch = (CLinkSchedule *) node->m_schedules[link];
    if (sch) {
        CTrafficPath *path = LinkPath(node->m_links->path[link]);
        float speedMph = *(float *) node->m_speeds[link];
        if (sch->numAll > 0) {
            int i = 0;
            do {
                // ONLY-MATCHING: the byte offset in a local, the border, and the volatile second read of the type for the trailer
                int off = i * (int)sizeof(CLinkEvent);
                BLOCK_BORDER(event)
                CLinkEvent *ev = (CLinkEvent *)((char *)sch->events + off);
                int trailerType;
                if (*(MATCH_VOLATILE unsigned char *)&ev->type == TRAFFICTYPE_BIG_RIG)
                    trailerType = TRAFFICTYPE_TRAILER;
                else
                    trailerType = 0;
                int type = ev->type;
                g_trafficSystem.SpawnOnLink(type, ev->key[0], ev->key[1], trailerType, ev->trailerIdLo, ev->trailerIdHi, path,
                                            path->curve.ParamAt(ev->distance), speedMph, node->m_flows[link][type],
                                            ev->arg[0], ev->arg[1], ev->arg[2]);
                i++;
            } while (i < sch->numAll);
        }
        node->m_nextEvent[link] = sch->numAll;
    }
}
