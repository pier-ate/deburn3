// world_r516. Part of trafficmodels.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 516 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSpawnJitter      = 0.3f;
const float krSecondsPerMinute = 60.0f;
const float krJunctionReach    = 160.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants516(float r) { return r * krSpawnJitter + r * krJunctionReach; }

// ---------------------------------------------------------------------------------------------
// r1_world additions

// 0x004D2408 (pairs) / 0x004D2A08: lookup of a lane value by a two-word key.
#define g_roadNet IN_OBJECT(g_world, 0x4de0, CRoadNetwork *)  // 0x006137E0's network view (this is dropped by FindLinkAfter)
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
extern const float kTrafficFixedStep;        // 0x003B1770
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

// The node's four rings seen from the node base (the game indexes node + link * 20 and adds the field offsets).
struct CLinkRingView
{
    char           m_pad00[0x44];
    unsigned char *data;                // +0x44
    int            count;               // +0x48
    int            capacity;            // +0x4C
    int            head;                // +0x50
    int            tail;                // +0x54
};

// esc553: TestEdgeBit 0x1A4150's body as StepLink expands it (the game materialises the bool: setne; test al,al).
static inline bool EdgeBitSet(int side, unsigned short index)
{
    if (g_trafficSystem.m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];        // f38m: TestEdgeBit's matching body (StepLink 124 -> 106)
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

// CRoadNode::CanUse 0x1A6610 as StepLink expands it (the path index is read twice, EdgeBitSet is expanded too).
static __forceinline bool NodeCanUse(const CRoadNode *node, int link, int side, int point)
{
    CTrafficPath *path = (node->m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[node->m_links->path[link]];
    if (point >= path->curve.m_table->count)
        return false;
    if (point == 0 && node->m_scripted)
        return true;
    if (EdgeBitSet(side, (unsigned short)(path->laneBase + point)))
        return false;
    return true;
}
#include "physics/corona.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"

// ---------------------------------------------------------------------------------------------
// p136_world

static __forceinline CTrafficPath *LinkPath(int index)
{
    return (index == 0xFF) ? 0 : &g_trafficPaths[index];
}

// The inlined copy of TestEdgeBit (0x1A4150) in UpdateRacerSection.
static __forceinline bool EdgeBitSet(const CB3TrafficSystem *tw, int side, unsigned short index)
{
    if (tw->m_hasEdgeBits == 0)
        return false;
    // f38m: TestEdgeBit's matching statements (36 -> 6); the result as one expression here (if/return: 22).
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

static inline int LinksScripted(const CNodeLinks *l)
{
    return (l->m_pad0C & 1) || (l->m_pad0C & 2);
}

static __forceinline CDistanceTable *TakeTable(CRoadNode *node, int link, CTrafficCar *car)
{
    if (node->m_tables[link]->count <= 0) {
        car->m_47 = 0xFF;
        return 0;
    }
    car->m_47 = node->m_cursor[link];
    node->m_cursor[link]++;
    node->m_cursor[link] = node->m_cursor[link] % node->m_tables[link]->count;
    if (node->m_tables[link] == 0)
        car->m_47 = 0xFF;
    return node->m_tables[link];
}
#include "core/matrix.h"
#include "core/maths.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

#define tw this
#undef tw
#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include "render/water.h"
#include <stdlib.h>
#include "core/vec4init.h"
#include "world/trafficjunction.h"
#define g_trafficFrozenFlag IN_OBJECT(g_world, 0x144380, unsigned char *)  // 0x00752D80
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float kTrafficFixedStep;
extern unsigned char g_edgeBits[4000];
void __stdcall AdvanceLink(CRoadNode *node, int link, float t);
CSpawnEntry *PickSpawnEntry(int kind);

// FUNCTION: 0x001a5680
// Set up a traffic node for a link set: clear the per-group slot data, the per-link rings and cursors, then refresh the lane times.
// (esc154: the game's branchy `test al,3; jne; xor eax,eax; jmp; mov eax,1` is an int-valued `(f & 1) || (f & 2)`
// (LinksScripted); `(f & 3) != 0`, a switch or if/return forms all gave neg/sbb (34). Memset of m_pad94 gives the
// lea+ECX zero pair, the m_ring fields the loop base +0x50.)
bool CRoadNode::Init(const CNodeLinks *links)
{
    for (int group = 0; group < 4; group++)
        for (int slot = 0; slot < 7; slot++)
            m_9c[group][slot] = 0;
    m_links = (CNodeLinks *)links;
    m_scripted = LinksScripted(links);
    memset(m_pad94, 0, sizeof(m_pad94));
    for (int link = 0; link < links->numLinks; link++) {
        m_ring[link].count = 0;
        m_ring[link].head = 0;
        m_ring[link].tail = 0;
        m_cursor[link] = 0;
    }
    if (!g_trafficNoBlink)
        RefreshTimes(0.0f, false);
    return true;
}

// FUNCTION: 0x001a5790
// (esc45: the cell pointer is a local of the onlyDue arm only; one `cell` for all three arms is a fifth value
// live across RandomTime, which sent `this` to the stack (ret 0xC) and with it the conventions of
// CRoadNode::Init 0x1A5680 and CB3TrafficSystem::UpdateLoad 0x1A13F0.)
void CRoadNode::RefreshTimes(float t, bool onlyDue)
{
    if (m_scripted || !g_trafficFrozen) {
        for (int g = 0; g < m_links->numLinks; g++) {
            for (int slot = 1; slot < 7; slot++) {
                if (m_times[g][slot] > 0.0f) {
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

// FUNCTION: 0x001a5880
// Found by tools/permuter.py: the frozen-flag step is an if/else that repeats the whole AdvanceLink call. A
// ternary argument evaluates the branch first and pushes `this` after the join; the original pushes it before.
void CRoadNode::UpdateLinks(bool all, int a, unsigned short b, float c, bool flag)
{
    if (all) {
        for (int i = 0; i < m_links->numLinks; i++) {
            if (g_trafficFrozenFlag) {
                AdvanceLink(this, i, kTrafficFixedStep);
            } else {
                AdvanceLink(this, i, c);
            }
        }
    } else if (m_scripted || !flag) {
        for (int i = 0; i < m_links->numLinks; i++) {
            StepLink(i, a, b, c);
        }
    }
}

// h1d 106 -> MATCH: the position / path / edge-bit block is CanUse expanded (`int point`, called with an `unsigned
// short pos`: the sum stays in AX and the widened argument gets its own register), `weight = 0` stands once after the
// type chain (the compiler copies it into every arm; written in the arms it is hoisted in front of the first test),
// and the ring push is an inline that updates tail before count. b is `unsigned short` (esc537).
// FUNCTION: 0x001a5910
__declspec(noinline) void CRoadNode::StepLink(int link, int a, unsigned short b, float c)
{
    struct { int a, b; } key;           // esc553: one 8-byte local (GetTypeInfo's unsigned __int64 lands in it)
    unsigned char weight;
    struct { int a, b; } key2;
    key2.a = 0;
    key2.b = 0;
    unsigned char weight2 = 0;
    unsigned char first, last;
    if (m_links->m_pad0C & 2) {
        first = 6;
        last = 7;
    } else {
        first = 0;
        last = 6;
    }
    for (unsigned char g = first; g < last; g++) {
        if (m_times[link][g] > 0.0f) {
            float *cell = (float *)&m_9c[link][g];
            if (c > *cell) {
                if (m_ring[link].count < 2) {
                    RingPush(&m_ring[link], g);
                    *cell = RandomTime(link, g, c);
                }
            }
        }
    }
    unsigned short pos = (unsigned short)(m_links->point[link] + b);
    if (!NodeCanUse(this, link, a, pos))
        return;
    if (m_ring[link].count <= 0)    // esc553: another access path than ring-> (the game reloads count below)
        return;
    CLinkRingView *ring = (CLinkRingView *)((int *)this + link * 5);
    unsigned char *slot = ring->data + ring->head;
    ring->count--;
    ring->head = (ring->head + 1 >= ring->capacity) ? 0 : ring->head + 1;
    int type = *slot;
    if (m_links->m_pad0C & 2) {
        *(unsigned __int64 *)&key = GetTypeInfo();
        unsigned char f = m_links->m_flags;
        if (f & 1) {
            type = 6;
        } else if (f & 2) {
            type = 7;
        } else if (f & 4) {
            type = 8;
        } else if (f & 8) {
            type = 9;
        } else {
            type = (f & 0x10) ? 0xA : 0;
        }
        weight = 0;                 // once, after the chain: the compiler copies it into each arm (h1d)
    } else {
        CSpawnEntry *e = PickSpawnEntry(type);
        key.a = e->keyA;
        key.b = e->keyB;
        weight = ((CSpawnWeights *)e)->Pick();
    }
    int mask;
    if (type == 4) {
        mask = 11;
        CSpawnEntry *e = PickSpawnEntry(mask);
        key2.a = e->keyA;
        key2.b = e->keyB;
        weight2 = ((CSpawnWeights *)e)->Pick();
    } else {
        mask = 0;
    }
    float nodeValue = *(float *)m_00[link];
    CTrafficPath *path = (m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[m_links->path[link]];
    CB3TrafficVehicle *d = g_trafficSystem.SpawnOnLink(type, key.a, key.b, mask, key2.a, key2.b, path, (float)pos, nodeValue,
                                                   *(float *)&m_times[link][type], weight, weight2, 0);
    if (d && !(d->m_174 & 4)) {
        CTrafficCar *route = (CTrafficCar *)d->m_route;
        unsigned char *out = &route->m_47;
        CDistanceTable *t;
        if (m_tables[link]->count <= 0) {
            *out = 0xFF;
            t = 0;
        } else {
            *out = m_cursor[link];
            m_cursor[link]++;
            m_cursor[link] = m_cursor[link] % m_tables[link]->count;
            if (m_tables[link] == 0)
                *out = 0xFF;
            t = m_tables[link];
        }
        ((CTrafficCar *)d->m_route)->m_38 = (int)t;
    }
}

// FUNCTION: 0x001a5c70
void __stdcall AdvanceLink(CRoadNode *node, int link, float t)
{
    CLinkSchedule *sch = (CLinkSchedule *)node->m_30[link];
    if (sch && node->m_110[link] < sch->numReady) {
        CLinkEvent *ev = &sch->events[node->m_110[link]];
        if (ev->time <= t) {
            int mask = (ev->type != 4) - 1 & 0xB;
            float nodeValue = *(float *)node->m_00[link];
            int index = node->m_links->path[link];
            float p = LinkPath(index)->curve.ParamAt(sch->t);
            g_trafficSystem.SpawnOnLink(ev->type, ev->key[0], ev->key[1], mask, ev->m_08, ev->m_0C, LinkPath(index), p,
                                       nodeValue, node->m_times[link][ev->type], ev->arg[0], ev->arg[1], ev->arg[2]);
            node->m_110[link]++;
        }
    }
}

// FUNCTION: 0x001a5d70
void CRoadNode::Clear()
{
    for (int i = 0; i < 4; i++) {
        m_00[i] = 0;
        m_times[i] = 0;
        m_tables[i] = 0;
        m_110[i] = 0;
        m_30[i] = 0;
        for (int j = 0; j < 7; j++)
            m_9c[i][j] = 0;
    }
    m_links = 0;
}

// FUNCTION: 0x001a5dc0
float CRoadNode::RandomTime(int group, int slot, float add)
{
    unsigned u = g_trafficRandom.Int();
    float base = krSecondsPerMinute / m_times[group][slot];
    float r = (float)u * g_breakerRandScale - 0.5f;     // k1: 0x54F46C as at 0x1A5E0D, not this file's kRandScale
    float jitter = (r + r) * base;          // a separate statement stops the compiler factoring base out
    return jitter * 0.3f + base + add;
}

// FUNCTION: 0x001a5e30
// Picks a weighted-random traffic spawn entry from the table for the given vehicle kind.
CSpawnEntry *PickSpawnEntry(int kind)
{
    CTrafficDataEx *data = (CTrafficDataEx *)g_trafficSystem.m_data;
    CSpawnEntry *entries;
    int count;
    int totalWeight;
    MATCH_VOLATILE int unset;                 // read uninitialised by the default case, as in the game
    switch (kind) {
    case 1:
        entries = data->tables[0].entries; count = data->tables[0].count; totalWeight = data->tables[0].modulus;
        break;
    case 2:
        entries = data->tables[1].entries; count = data->tables[1].count; totalWeight = data->tables[1].modulus;
        break;
    case 5:
        entries = data->tables[2].entries; count = data->tables[2].count; totalWeight = data->tables[2].modulus;
        break;
    case 3:
        entries = data->tables[3].entries; count = data->tables[3].count; totalWeight = data->tables[3].modulus;
        break;
    case 4:
        entries = data->tables[4].entries; count = data->tables[4].count; totalWeight = data->tables[4].modulus;
        break;
    case 11:
        entries = data->tables[5].entries; count = data->tables[5].count; totalWeight = data->tables[5].modulus;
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

// FUNCTION: 0x001a5f40
unsigned __int64 CRoadNode::GetTypeInfo()
{
    const unsigned __int64 *t = (const unsigned __int64 *)g_trafficSystem.m_data;
    unsigned char f = m_links->m_flags;
    if (f & 1)
        return t[0];
    if (f & 2)
        return t[1];
    if (f & 4)
        return t[2];
    if (f & 8)
        return t[3];
    if (f & 0x10)
        return t[4];
    return 0;
}

// FUNCTION: 0x001a5f90
unsigned char CSpawnWeights::Pick()
{
    int sum = 0;
    unsigned r = g_trafficRandom.Int() % 100;
    unsigned char i = 0;
    do {
        sum += weight[i];
        if ((int)r <= sum)
            return i;
        i++;
    } while (i < 8);
    return i;
}

// FUNCTION: 0x001a5fe0
void CRoadNode::StepLinks(int a, int b)
{
    CONV_STACK_THIS();
    for (int k = 0; k < m_links->numLinks; k++) {
        int index = m_links->path[k];
        CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
        int pos = m_links->point[k];
        int outPoint, outPos;
        if (!g_roadNet.FindLinkAfter((const CJunction *)path, pos, &outPoint, &outPos))
            outPos = path->curve.m_table->count - 1;
        RunLink(k, pos, outPos, 0, a, b, 0);
    }
}
// FUNCTION: 0x001a6070 ?RunLink@CRoadNode@@QAEXHHHHHH_N@Z
// m63x: a member (a call sets up the link's register in front of `this`, as the game does), for StepLaneSpan 0x1A3470 (52 with a free (link, node, ..) function; free (node, link, ..): m_cursor's address here is [node+link], 4).
// k3x: 0 in the whole-program link since TestEdgeBit 0x1A4150 is the inline copy (k1, k2x: 2). LTCG saw that no callee writes g_breakerRandScale, held it
// over the loop as one more split variable, and the latch reloads of flo / fhi popped their live-range numbers the other way round.
// f39f 17 -> MATCH, two steps: (1) 17 -> 2: the car behind is looked up with GetTrafficCar in EACH arm of the
// lane-car if/else (`sc = GetTrafficCar(path->firstCar)` / `sc = GetTrafficCar(car's +0x45)`) and null-tested after
// the join: the test block then has two predecessors, so the game's explicit `test ecx,ecx` after
// `add ecx,g_trafficCars` survives, and the two expansions are tail-merged; one lookup after the join (c assigned
// per arm) branched on the add's flags in every form. (2) 2 -> 0: (float)lo / (float)hi as loop-body locals
// declared lo first (`float flo = (float)lo; float fhi = (float)hi;`): the latch reloads XMM3 (lo) before XMM4
// (hi); the casts written at each use reload hi first, the locals declared hi first 23, declared before the
// loop 241.
// History (f39c 71 -> 17, two steps:(1) 71 -> 48: the travel time as its own local (`minutes = span / speed * K; n = minutes * sum`): as one expression VC reassociates it to sum / speed * span * K so it can start in sum's register, which also swapped the homes of sum and the zero (now XMM3 / XMM0 as the game); `n *= K; n *= sum` steps or `sum * (..)` give the same code; (2) 48 -> 17: harness/world/trafficmodels.standins.cpp links ParamAt 0x19E160's real body (a read-only leaf), so the random state stays in ESI across the call as in the game (the old stand-in stored to two sink globals); left: the game's explicit `test ecx,ecx` after `add ecx,g_trafficCars` (ours branches on the add's flags in every form: GetTrafficCar(c) alone 17, `c == 0xFF || !(sc = GetTrafficCar(c))` 25, `start = 0; if (c != 0xFF) ..` 34, an explicit 0xFF test around the pointer test 303), the 2-byte loop pad that follows from it, and the reload order of (float)lo / (float)hi at the `continue` join (game XMM3 then XMM4);w23c 198 -> 71:`*2.0f` kept as its own statement (`signedRand`) so the compiler does not fold it into the 0.3f / 0.15f (it turned `(r-0.5)*2*p*0.3 + p` into `(r*0.6+1)*p`: 198 -> 154), `mask = 11` before PickSpawnEntry(mask) with an if/else for 0 (the game keeps the 11 in a stack slot: 112), `r` as if/else, `count <= 0`, `start` as if (!sc) / else (71); left: the game re-tests the computed sc pointer (`test ecx,ecx`; ours drops it whatever the form: char-arithmetic base, `sc = &cars[c]; if (c == 0xFF) sc = 0` 127), sum/zero take xmm3/xmm0 in the game and xmm0/xmm3 in ours (so n = sum/speed*span*K reassociated), ours reloads the random state after ParamAt (the harness stand-in writes g_s2/g_sf2; a read-only stand-in loses AdvanceLink 0x1A5C70 and FlushLink 0x1A6A30); esc553 246 -> 198: the key pairs as `struct { int a, b; }` locals as in StepLink (216; key slots +0x40/+0x48 now the game's) and then lo/hi as one if/else (no longer moves pos to the stack once the zero key2 is a struct: StepLinks still MATCH); left: every slot below +0x30 4 higher than the game's, the game keeps `mask` in a stack slot (+0x34, shared with the fild temp) where ours propagates 11, the sc re-test; tried esc553: GetTrafficCar(c) for sc (same), `int start = 0; if (sc) ..` (258); esc427 256 -> 246: the next-car lookup through a `CTrafficCar *car` pointer (the game adds the table base once and reads +0x30/+0x45 from it) and `sc` as a ternary; left: the game re-tests the computed sc pointer (`test ecx,ecx`) where ours threads the c == 0xFF branch, lo/hi as one if/else, and the frame slots; convention right (StepLinks 0x1A5FE0 MATCHES against this body) and prologue/zero stores/path ternary identical; differs: the game stores lo/hi from one if/else (cmp; jge; two stores per arm) where the two ternaries give a store-then-jl shape, and the locals sit in other frame slots (key2/key3 +0x30/+0x34 vs +0x40/+0x44); tried (esc43): if/else lo/hi (pos goes to the stack: the zero constant takes ESI and StepLinks breaks), flo/fhi locals vs (float)lo in the loop, unrolled vs countdown rate sum)
// esc43: the convention of this body is fragile. pos is a register param (EAX, copied to ESI) only while its uses
// outrank the entry zero constant (key2/key3/weight2 = 0 and the null path): the ternary pair gives pos four uses;
// the if/else form gives three and the zero takes ESI, pos goes to the stack and StepLinks stops matching. The two
// in-loop CRandom steps are the inline Int() * scale (the game calls Float 0x48760 only for the route jitter), the
// rate sum is a countdown pointer walk (not unrolled) and node->GetTypeInfo() supplies the keys when m_links->m_pad0C
// has bit 2: without them link went to the stack (p471_mix).
// link=EBX, node=EDI, pos=EAX, point=EDX, stack (side, racers, count, mode), ret 0x10. Spawns the traffic of
// one node link over the point span [min(pos, point), max(pos, point)]: the number of cars is
// span / (speed mph * 0.44704) / 60 * the sum of the link's six rates; each one is placed at a (randomly
// spaced, +-30% jittered) parameter, checked with CanUse, typed with PickSlot / PickSpawnEntry and spawned
// with SpawnOnLink; a car within 160 m of a racer is removed.
void CRoadNode::RunLink(int link, int pos, int point, int side, int racers, int count, bool mode)
{
    struct { int a, b; } key2;
    key2.a = 0;
    key2.b = 0;
    unsigned char weight2 = 0;
    int index = m_links->path[link];
    CTrafficPath *path = index == 0xFF ? 0 : &g_trafficPaths[index];
    if (m_links->m_pad0C & 2)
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
        unsigned char c = g_laneCars[path->laneBase + lo];
        int end;
        CTrafficCar *sc;                // f39f: looked up in each arm; the two expansions are tail-merged
        if (c == 0xFF) {
            end = path->curve.m_table->count - 1;
            sc = GetTrafficCar(path->firstCar);
        } else {
            CTrafficCar *car = &g_trafficCars[c];
            end = (int)*(float *)((char *)car + 0x30);
            sc = GetTrafficCar(*((unsigned char *)car + 0x45));
        }
        int start;
        if (!sc)
            start = 0;
        else
            start = (int)*(float *)((char *)sc + 0x30);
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
    const float *rate = m_times[link];
    for (int k = 6; k; k--)
        sum += *rate++;
    if (sum <= 0.0f)
        return;
    float speed = *(float *)m_00[link] * 0.44704f;
    if (speed <= 0.0f)
        return;
    float minutes = span / speed * 0.016666668f;
    float n = minutes * sum;
    if (n < 0.5f)
        return;
    float spacing = span / n;
    int total = (int)(n + 0.5f);
    for (int i = 0; i < total; i++) {
        float r;
        if (!g_trafficFrozen && !g_trafficNoBlink)
            r = (float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale * spacing;
        else
            r = spacing;
        float flo = (float)lo;          // f39f: loop-body locals, lo first (the latch reloads lo, then hi)
        float fhi = (float)hi;
        float p = path->curve.ParamAt((float)i * r) + flo;
        float signedRand = ((float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale - 0.5f) * 2.0f;
        float jitter = signedRand * p * 0.3f;
        p += jitter;
        if (flo > p) p = flo;
        if (p > fhi) p = fhi;
        if (!CanUse(link, side, (int)p))
            continue;
        int slot = PickSlot(link, sum);
        struct { int a, b; } key;       // esc553: one 8-byte local, as StepLink 0x1A5910
        unsigned char weight;
        if (m_links->m_pad0C & 2) {
            *(unsigned __int64 *)&key = GetTypeInfo();
            weight = 0;
        } else {
            CSpawnEntry *se = PickSpawnEntry(slot);
            key.a = se->keyA;
            key.b = se->keyB;
            weight = ((CSpawnWeights *)se)->Pick();
        }
        int mask;
        if (slot == 4) {
            mask = 11;
            CSpawnEntry *s2 = PickSpawnEntry(mask);
            key2.a = s2->keyA;
            key2.b = s2->keyB;
            weight2 = ((CSpawnWeights *)s2)->Pick();
        } else {
            mask = 0;
        }
        CB3TrafficVehicle *d = g_trafficSystem.SpawnOnLink(slot, key.a, key.b, mask, key2.a, key2.b, path, p,
                                                       *(float *)m_00[link], m_times[link][slot],
                                                       weight, weight2, 0);
        if (!d)
            return;
        char *cursor = (char *)d->m_route + 0x47;
        CDistanceTable *t;
        if (m_tables[link]->count <= 0) {
            *cursor = (char)0xFF;
            t = 0;
        } else {
            *cursor = m_cursor[link];
            m_cursor[link]++;
            m_cursor[link] = m_cursor[link] % m_tables[link]->count;
            if (!m_tables[link])
                *cursor = (char)0xFF;
            t = m_tables[link];
        }
        *(CDistanceTable **)((char *)d->m_route + 0x38) = t;
        *(float *)d->m_route = *(float *)m_00[link];
        float *speedp = (float *)d->m_route;
        if (!*(CDistanceTable **)((char *)speedp + 0x38) && !g_trafficFrozen && !g_trafficNoBlink) {
            float signedRand = (g_trafficRandom.Float() - 0.5f) * 2.0f;
            float jitter = signedRand * *speedp * 0.15f;
            *speedp += jitter;
        }
        for (int k = 0; k < count; k++) {
            CVec4 diff;
            diff.v = _mm_sub_ps((*(const CVec4 **)(racers + k * 0x10))->v, ((const CVec4 *)((char *)d + 0xA0))->v);
            diff.y = 0.0f;
            if (diff.Length() < 160.0f) {
                d->Remove();
                break;
            }
        }
    }
}

// FUNCTION: 0x001a6590
int CRoadNode::PickSlot(int group, float scale)
{
    unsigned r = g_trafficRandom.Int();
    float limit = (float)r * g_breakerRandScale * scale;        // k1: 0x54F46C (0x1A65C7)
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        if (i == 11)
            continue;
        sum += m_times[group][i];
        if (sum > limit)
            return i;
    }
    return 1;
}

// FUNCTION: 0x001a6610
bool CRoadNode::CanUse(int link, int side, int point)
{
    int index = m_links->path[link];        // an int table: the 0xFF test is a full-width compare
    CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
    if (point >= path->curve.m_table->count)
        return false;
    if (point == 0 && m_scripted)
        return true;
    if (g_trafficSystem.TestEdgeBit(side, (unsigned short)(path->laneBase + point)))
        return false;
    return true;
}

// h1d 131 -> MATCH: the random test is its own `else if` with a second `*pos = t` (one OR chain puts the store after the
// loop), `!(s <= 0.0f)` as the game's `comiss 0,s; jae`, and the `k = 0` reset at the end keeps `this` in EDI.
// FUNCTION: 0x001a6680
// Picks how many points away from `point` a car moves: with the chance given by the node's times it
// stays on the current point's time, otherwise it spreads the remainder over the neighbouring
// points (below and above) and picks one, giving back its direction in *dir and the time left in *pos.
int CRoadNode::PickOffset(unsigned char *dir, int v, int point, float *pos)
{
    float r = *pos;
    float t = m_times[point][v];
    int k = 0;
    if (m_links->numLinks == 1 || m_scripted || t >= *pos) {
        *pos = t;
    } else if (g_trafficRandom.Float() * r <= t) {
        *pos = t;
    } else {
        r -= t;
        for (k = 1; k < m_links->numLinks; k++) {
            float a = (point - k >= 0) ? m_times[point - k][v] : 0.0f;
            float b;
            if (point + k < m_links->numLinks) {
                b = m_times[point + k][v];
            } else {
                b = 0.0f;
            }
            float s = b + a;
            if (!(s <= 0.0f)) {
                if (g_trafficRandom.Float() * r <= s) {
                    if (a <= 0.0f) {
                        *dir = 0;
                        *pos = b;
                    } else if (b <= 0.0f) {
                        *dir = 1;
                        *pos = a;
                    } else if (g_trafficRandom.Float() * s <= a) {
                        *dir = 1;
                        *pos = a;
                    } else {
                        *dir = 0;
                        *pos = b;
                    }
                    break;
                }
                r -= s;
            }
        }
    }
    if (k == m_links->numLinks)
        k = 0;
    return k;
}

// FUNCTION: 0x001a6860
CDistanceTable *CRoadNode::NextTable(bool minus, int base, unsigned char offset, unsigned char *outCursor)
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
// Assigns the node's link (and its distance table) to every car queued on the path of `linkIndex`, up to
// the node's position. Custom convention: this=EDI, linkIndex=ESI (every caller is visible). A CRoadNode
// member: as a free function (node, link) the m_cursor[link] SIB came out [node+link] (the game's is [link+node]).
void CRoadNode::AssignLinkCars(int linkIndex)
{
    CRoadNode *node = this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = LinkPath(m_links->path[linkIndex]);
    m_cursor[linkIndex] = 0;
    int startPos = m_links->point[linkIndex];
    int outPoint, outPos;
    if (!g_roadNet.FindLinkAfter((const CJunction *)path, startPos, &outPoint, &outPos))
        outPos = path->curve.m_table->count - 1;
    int endPos = outPos;
    unsigned char carId = laneCars[path->laneBase + startPos];
    CTrafficCar *car = GetTrafficCar(carId);
    if (car) {
        float endPosF = (float)endPos;
        do {
            if (endPosF < car->pathParam)
                break;
            if (car->m_48 == 0) {
                car->m_38 = (int)TakeTable(node, linkIndex, car);
            } else {
                car->m_47 = 0xFF;
                car->m_38 = 0;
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
// Matches since m8s: the event's byte offset in a local, BLOCK_BORDER, then events + offset; mask before c0. The notes below are
// from before. (6; h10c: 22 forms of the event reads as inlines or through sch->events[i]: 6 at best; f39c: the harness now links ParamAt 0x19E160's real read-only body (RunLink 0x1A6070 48 -> 17), and with it the old `((type != 4) - 1) & 0xB` mask expression is forwarded past the call (73: the game computes the mask before the pushes and keeps it in a slot), so the mask is an if/else on the second access path `sch->events[i].type` (6 again, the same events/off tie); with the real callee: ternary on ev->type 91, on c0 96, if/else on ev->type 97, on c0 40 (`cmp edi,4`, sch/i homes swapped), `mask = 0; if (..) mask = 11` 139, mask declared outside the loop 73; esc658 (all 6, identical code):`ev = sch->events; ev += i;`, `ev = ev + i`, the same through a `char *e` with `e += i * 32` / `i * sizeof(CLinkEvent)`, a `CLinkEvent *events = sch->events` local inside the loop, `sch->events - (-i)`, an `idx` copy of i: whichever way the sum is written the off IV is the add's destination (ESI) and events the EDX temp; the game keeps the off IV in EDX at both its reloads (here and at the loop bottom) and adds it into the events load. esc565 7 -> 6: a CRoadNode member with this on the stack (was a free (node, link) function) gives the m_110 store's `[eax+ecx+0x110]`; left only `mov edx,[off]; mov esi,[events]; add esi,edx` (ours loads events into EDX, off into ESI): `(char *)events + off` / `off + ..` / `i * 32` / `i << 5` / int-address forms, an explicit off IV, `CLinkEvent &`, unsigned i, `&& this` (31), a 600 s permuter: all 6, a canonical operand order no source form moves. Older: esc505 101 -> 7: the mask reads the type through a SECOND access path (`sch->events[i].type`, so VC does not CSE it with c0's load: the game's `cmp byte [esi+0x18],4` + `movzx edi,byte [esi+0x18]`), c0 = ev->type first, and the ParamAt stand-in clobbers EAX like the game's body; left: `events + off` operand order in the add (game edx=off, esi=events) and `[eax+ecx+0x110]` vs ours `[ecx+eax+0x110]`; tried esc505: `sch->events + i`, swapped access paths, mask statement first, for loop, a `done` pointer and a raw-address store for m_110 (all 7); esc515: `(link + node->m_110)[0]`, `link[node->m_110]`, an explicit byte-offset induction variable, a for loop, `i[sch->events]`: identical code, a compiler tie)
// f3a (8 forms, none kept): the function is very sensitive to how the type is read. No c0 local (`ev->type` at
// each use, mask as a ternary or the expression) 124, mask before c0 97, an `unsigned char` type local 92, a bool
// local for the test 118, `ev = sch->events` indexed `ev[i]` 103, no ev local 120-136.
void __stdcall CRoadNode::FlushLink(int link)
{
    CRoadNode *node = this;
    CLinkSchedule *sch = (CLinkSchedule *) node->m_30[link];
    if (sch) {
        CTrafficPath *path = LinkPath(node->m_links->path[link]);
        float nodeValue = *(float *) node->m_00[link];
        if (sch->numAll > 0) {
            int i = 0;
            do {
                // m8s: the byte offset is loaded in front of a block border, so it stays in EDX and is added to the events pointer in
                // ESI; the type is read a second time for the mask (volatile: a plain read shares c0's, 97), the mask comes first
                int off = i * (int)sizeof(CLinkEvent);
                BLOCK_BORDER(event)
                CLinkEvent *ev = (CLinkEvent *)((char *)sch->events + off);
                int mask;
                if (*(MATCH_VOLATILE unsigned char *)&ev->type == 4)
                    mask = 11;
                else
                    mask = 0;
                int c0 = ev->type;
                g_trafficSystem.SpawnOnLink(c0, ev->key[0], ev->key[1], mask, ev->m_08, ev->m_0C, path,
                                            path->curve.ParamAt(ev->param), nodeValue, node->m_times[link][c0],
                                            ev->arg[0], ev->arg[1], ev->arg[2]);
                i++;
            } while (i < sch->numAll);
        }
        node->m_110[link] = sch->numAll;
    }
}
