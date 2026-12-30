// CB3CrashAnalyser: the cars worth looking at in a crash or takedown, each with a score for how interesting it is, kept in a
// tree of spheres. The crash camera (crashcamera.cpp) asks it how much of interest a shot would show.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "world/worldstream.h"          // CWorldStream::ReadyB
#include "core/rdataconst.h"
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/b3game.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/viewrender.h"
#include "world/eventdata.h"
#include "audio/sound3d.h"
#include "cg1/frustum.h"
#include "gamemodes/gamemode.h"
#include "camera/camerarig.h"
#include "camera/cameratuning.h"        // CShotTree (0x1659A0)
#include "vehicle/vehiclesim.h"         // WorldSectionAt, g_worldStreams
#include "vehicle/snapshotbuffer.h"     // g_session
#include "game/eventrequest.h"          // g_game.crashSetup2P
#include "app/appstate.h"               // g_app
#include "app/racetask.h"               // g_onlineStage
#include "core/maths.h"
#include <math.h>

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krFlowLeafRadius  = 0.5f;
const float krFlowValue25     = 25.0f;
const float krFlowFullWeight  = 1.0f;
const float krFlowOne         = 1.0f;
const float krFlowZero        = 0.0f;
const float krFlowRayLength   = 200.0f;
const float krFlowRayWidth    = 10.0f;
const float krFlowFarShare = 0.25f;

const float krReachRayOverLengthSq = 1.0f / (krFlowRayLength * krFlowRayLength); // 0x005A9278 2.5e-05
const float krRayFlowReachOneOverWidthSq = 1.0f / (krFlowRayWidth * krFlowRayWidth); // 0x005A9288 0.01

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants447(float r) { return r * krFlowValue25 + r * krFlowOne + r * krFlowZero; }
void FlowMoveLeaf(const CVec4 *pos, CSphereTree *tree, SSphereNode *node);
struct CFlowMsgSrc;
struct CFlowMsgArg;
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out);      // 0x164C30

// FUNCTION: 0x00163e70
// Sets up the record's sphere tree (level radii, ten nodes at +0x60, one leaf slot per node).
void CB3CrashAnalyser::Setup()
{
    int i;          // must be declared first; the second store of [1] must go through `radius`
    m_numLevels = 1;
    m_numNodes = 10;
    m_levelRadius[0] = krFlowLeafRadius;
    m_levelRadius[1] = 300.0f;
    m_levelRadius[2] = 150.0f;
    m_nodes = (SSphereNode *)m_treeNodes;
    m_levelRadius[3] = 75.0f;
    m_levelRadius[4] = kTen;
    CSphereTree::Init();
    for (i = 0; i < 10; i++)
        m_treeNodes[i].m_leaf = (CFlowLeaf *)&m_weights[i];
    float *radius = m_levelRadius;
    radius[1] = kTwentyFive;
    m_active = false;
    m_nextEntry = m_numEntries = 0;  // must be one statement
}

// FUNCTION: 0x00163f70
// Starts the record for the crash of `owner`: clears the tree and state, then registers in a crash event only the owner's car;
// else the cars of all racers and, unless the owner is a player, the traffic cars it has already wrecked.
bool CB3CrashAnalyser::Begin(CCarEntity *owner)
{
    CSphereTree::Init();
    m_owner = owner;
    m_slot = owner->m_racerIndex;
    m_ownerSlice = -1;
    m_cur = -1;
    m_numEntries = 0;
    m_nextEntry = 0;
    m_numCrashed = 0;
    m_active = true;
    m_sinceAward = 0.0f;
    if (!g_game.IsCrashMode()) {
        CRacer *d = m_owner->m_racer;
        if (d->progress.slot != m_slot || d->progress.kind != RACERKIND_PLAYER)
            ForCars();
        if (g_raceState.numRacers > 0) {
            int i = 0;
            do {
                AddCollidingBody(g_slotCars[i].car);
                i++;
            } while (i < g_raceState.numRacers);
        }
        return true;
    }
    AddCollidingBody(owner);
    return true;
}

// Registers the traffic wrecks that belong to the owner's crash.
// FUNCTION: 0x00164040
void CB3CrashAnalyser::ForCars()
{
    for (int i = 0; i < g_numCrashedTraffic; i++) {
        CPoolCar *car = g_crashedTraffic[i];
        if (car->m_racerIndex == m_slot)
            AddCollidingBody((CCarEntity *)car);
    }
}

// FUNCTION: 0x00164080
// Adds `car` to the record: reuses the first dead entry (never the current one), else the ring
// slot m_nextEntry (a full ring first detaches the entry there from the tree, skipping the current entry).
// The entry takes the car's position and radius, goes on the pending list and has its
// scores cleared; the owner's entry becomes the current one.
void CB3CrashAnalyser::AddCollidingBody(CCarEntity *car)
{
    int n = m_numEntries;
    int i;
    for (i = 0; i < m_numEntries; i++) {
        if (m_entries[i].m_dead && i != m_cur)
            break;
    }
    CB3ChildBody *e;
    if (i < n) {
        e = &m_entries[i];
    } else {
        e = &m_entries[m_nextEntry];
        if (n == 30) {
            if (m_nextEntry == m_cur) {
                m_nextEntry = (m_nextEntry + 1) % 30;
                e = &m_entries[m_nextEntry];
            }
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
        }
        e->m_index = m_nextEntry;
    }
    e->m_car = car;
    float radius = car->m_boundRadius;
    const CVec4 *pos = &car->m_matrix->row[3];
    e->node.m_sphere.x = pos->x;
    e->node.m_sphere.y = pos->y;
    e->node.m_sphere.z = pos->z;
    e->node.m_sphere.w = radius;
    ((CFlowNode *)&e->node)->m_leaf = (CFlowLeaf *)e;
    e->node.m_parent = 0;
    e->node.m_numChildren = 0;
    e->node.m_link.m_next = m_pending.m_next;
    e->node.m_link.m_prev = &m_pending;
    m_pending.m_next->m_prev = &e->node.m_link;
    m_pending.m_next = &e->node.m_link;
    *(float *)&e->m_contactImpulse = 0.0f;    // must be stored as a float
    e->m_sinceContact = 0.0f;
    e->m_score = 0.0f;
    e->m_closeness = 0.0f;
    e->m_passTime = 0.0f;
    e->m_closestTo = 0;
    e->m_touched = false;
    e->m_dead = false;
    e->m_awarded = false;
    if (car == m_owner) {
        m_cur = e->m_index;
        m_ownerSlice = e->m_car->m_racer->progress.slice;
    }
    if (i == m_numEntries) {
        if (m_numEntries < 30)
            m_numEntries++;
        m_nextEntry = (m_nextEntry + 1) % 30;
    }
}

// FlowEntryScore must have an unused vector among its locals, and it must come from a helper like this.
static __forceinline void FlowAlign16()
{
    CVec4 align16;
    (void)align16;
}

// FUNCTION: 0x00164200
// Scores how interesting an entry's car is for the camera. The owner's car: 100 and its speed in mph, three times the speed if it is
// about to come close to another car. The speed is worked out for the others too, but then replaced: a traffic wreck counts 50, a part
// that has come off a car 12.5, another racer 100 in a crash event and otherwise 0, except one that comes from behind within 500 m: up
// to 10000, and the more the further back it still is; such a one also sets m_racerClose. e->m_car must be read at each use.
float __stdcall FlowEntryScore(CB3ChildBody *e, CB3CrashAnalyser *rec)
{
    FlowAlign16();
    float score = e->m_car->m_speed * kMpsToMph;     // m/s to mph
    char k = e->m_car->m_driverKind;
    if ((k == 1 || k == 2 || k == 3 || k == 4) && e->m_closeness > 0.0f && 1.0f > e->m_passTime) {
        float mph = e->m_car->m_speed * kMpsToMph;      // must be a local
        score = mph * 2.0f + score;
    }
    if (e->m_car == rec->m_owner) {
        score += 100.0f;
    } else {
        switch (e->m_car->m_driverKind) {
        case DRIVERKIND_LOCAL:
        case DRIVERKIND_AI:
        case DRIVERKIND_NETWORK:
            if (g_game.IsCrashMode()) {
                score = 100.0f;
            } else {
                CCarEntity *other = rec->m_owner;
                CCarEntity *car = e->m_car;
                CRaceProgress *pa = &car->m_racer->progress;
                CRaceProgress *pb = &other->m_racer->progress;
                score = 0.0f;
                if (pb->RacerAhead(pa) && !car->m_crashed) {
                    float d = pb->GetLapProgress() - pa->GetLapProgress();
                    if (500.0f > d) {
                        d = d * 0.002f;
                        rec->m_racerClose = true;
                        score = (d * 2.0f - d * d) * k10000;
                    }
                }
            }
            break;
        case DRIVERKIND_TRAFFIC:
            score = 50.0f;
            break;
        case DRIVERKIND_PART:
            score = 12.5f;
            break;
        }
    }
    return score;
}

static inline bool IsFlowFxKind(unsigned char t)
{
    return t == 0 || t == 1 || t == 2 || t == 4;
}

// FUNCTION: 0x001643b0
// For every active contact between two cars, resets the entries whose car is one of the
// pair (it no longer is about to hit something) and notes in them how hard the contact was (m_impulse). The two entities must
// be named members (e0, e1), not an array, and the two cases must be written out, each with its own order of stores.
void CB3CrashAnalyser::ApplyContacts()
{
    if (g_fxContactCount <= 0)
        return;
    SFxContactRec *c = g_fxContactTable;
    for (int n = g_fxContactCount; n; n--, c++) {
        bool a = IsFlowFxKind(c->e0->type);
        bool b = IsFlowFxKind(c->e1->type);
        if (c->active && a && b) {
            CB3ChildBody *e = m_entries;
            for (int j = 0; j < m_numEntries; j++, e++) {
                char *car = (char *)e->m_car;
                if (car != c->e0->owner) {
                    if (car == c->e1->owner) {
                        e->m_contactImpulse = c->m_impulse;
                        e->m_passTime = 0.0f;
                        e->m_sinceContact = e->m_closeness = 0.0f;
                        e->m_closestTo = 0;
                        e->m_touched = true;
                    }
                } else {
                    e->m_contactImpulse = c->m_impulse;
                    e->m_closeness = e->m_sinceContact = 0.0f;
                    e->m_passTime = 0.0f;
                    e->m_closestTo = 0;
                    e->m_touched = true;
                }
            }
        }
    }
}

// FUNCTION: 0x00164480
// How close two cars come to each other if both keep their velocity: *outDist is the square of that distance, *outT in how many
// seconds (-1 when they go the same way at the same speed). In other words, the distance of the point posA - posB from the line along
// velB - velA, and the position along it.
void __stdcall FlowSegDist(float *outT, float *outDist, const CVec4 *velA, const CVec4 *posA, const CVec4 *velB, const CVec4 *posB)
{
    CVec4 dir = Vec4Sub(*velB, *velA);
    CVec4 apart;
    apart = Vec4Sub(*posA, *posB);
    if (LengthSq(dir) < kVec4ZeroLenSq) {
        *outDist = LengthSq(apart);
        *outT = -1.0f;
        return;
    }
    float len = dir.NormaliseLength();
    float t = dir.Dot(apart);
    float lengthSq = LengthSq(apart);
    *outDist = lengthSq - t * t;
    *outT = t / len;
}

// One car of UpdateCollisionOdds's near-miss table (0x40-byte stack records).
struct __declspec(align(16)) SFlowProximity
{
    CVec4       vel;                // +0x00 the car's velocity (car+0xB0)
    CVec4       pos;                // +0x10 its position (matrix row 3)
    float       reachSq;            // +0x20 the entry's sphere radius, squared
    float       closeness;          // +0x24 best 1 - dist / reach so far, both squared (0 = none)
    float       time;               // +0x28 when that closest approach happens
    CB3ChildBody *other;              // +0x2C the entry it comes closest to
    CB3ChildBody *entry;              // +0x30
};

// The racers' cars and crashed traffic cars take part in the near-miss test. Must be a helper.
static __forceinline bool FlowIsRacingKind(const CCarEntity *car)
{
    char kind = car->m_driverKind;
    return kind == DRIVERKIND_LOCAL || kind == DRIVERKIND_AI || kind == DRIVERKIND_NETWORK || kind == DRIVERKIND_TRAFFIC;
}

// FUNCTION: 0x001645a0
// Near misses between the record's cars: for every pair of cars (FlowIsRacingKind) the
// closest approach along their relative velocity; when it comes within the sum of the two squared
// sphere radii, each car keeps the closest partner. Results go to the entries (+0x50 closeness,
// +0x54 time, +0x44 partner); the other cars' entries are cleared. The pair loop's inner bound is the
// record's whole entry count, not the number of table rows (the original reads stale rows past them).
// The rows must be filled as prox[n].field, without a pointer to the row.
void CB3CrashAnalyser::UpdateCollisionOdds()
{
    SFlowProximity prox[30];
    int n = 0;
    // Where each of those cars is and where it goes.
    for (int i = 0; i < m_numEntries; i++) {
        CB3ChildBody *entry = &m_entries[i];
        if (FlowIsRacingKind(entry->m_car)) {
            prox[n].vel = entry->m_car->Velocity();
            prox[n].pos = entry->m_car->m_matrix->row[3];
            prox[n].reachSq = entry->node.m_sphere.w * entry->node.m_sphere.w;
            prox[n].closeness = 0.0f;
            prox[n].time = 0.0f;
            prox[n].other = 0;
            prox[n].entry = entry;
            n++;
        } else {
            entry->m_closeness = 0.0f;
            entry->m_passTime = 0.0f;
            entry->m_closestTo = 0;
        }
    }
    // How close every two of them will come, and when.
    for (int i = 0; i < n; i++) {
        SFlowProximity *first = &prox[i];
        for (int j = i + 1; j < m_numEntries; j++) {
            SFlowProximity *second = &prox[j];
            float passTime;
            float dist;
            FlowSegDist(&passTime, &dist, &first->vel, &first->pos, &second->vel, &second->pos);
            if (passTime > 0.0f) {
                float reach = first->reachSq + second->reachSq;
                if (reach > dist) {
                    float closeness = 1.0f - dist / reach;
                    if (closeness > first->closeness) {
                        first->closeness = closeness;
                        first->time = passTime;
                        first->other = second->entry;
                    }
                    if (closeness > second->closeness) {
                        second->closeness = closeness;
                        second->time = passTime;
                        second->other = first->entry;
                    }
                }
            }
        }
    }
    for (int i = 0; i < n; i++) {
        CB3ChildBody *entry = prox[i].entry;
        entry->m_closeness = prox[i].closeness;
        entry->m_passTime = prox[i].time;
        entry->m_closestTo = prox[i].other;
    }
}

CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec);     // 0x164830 (defined below)

// An entry seen from its car member (+0x40): FlowFastestEntry must walk this pointer.
struct CFlowEntryTailV
{
    CCarEntity *m_car;                  // entry +0x40
    char       pad04[0x10 - 0x04];
    float      m_closeness;                    // entry +0x50
    float      m_passTime;                    // entry +0x54
};

// FUNCTION: 0x00164830
// The entry of the record whose car is fastest (above 20 mph), among those (no trailers)
// that will come close to another car within 1.5 seconds; null if none.
// The loop must count down a copy of n, and the last kind test must read t->m_car again.
CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec)
{
    CB3ChildBody *best = 0;
    float bestSpeed = kTwenty;          // 20 mph
    int n = rec->m_numEntries;
    if (n > 0) {
        CFlowEntryTailV *t = (CFlowEntryTailV *)&rec->m_entries[0].m_car;
        int left = n;
        do {
            CCarEntity *car = t->m_car;
            if (car->m_driverKind == DRIVERKIND_LOCAL || car->m_driverKind == DRIVERKIND_AI || car->m_driverKind == DRIVERKIND_NETWORK || car->m_driverKind == DRIVERKIND_TRAFFIC) {
                if (!(t->m_car->m_driverKind == DRIVERKIND_TRAFFIC && ((CPoolCar *)car)->m_isTrailer)) {
                    if (t->m_closeness > 0.0f && t->m_passTime < 1.5f) {
                        float speed = car->m_speed * kMpsToMph;
                        if (speed > bestSpeed) {
                            best = (CB3ChildBody *)((char *)t - offsetof(CB3ChildBody, m_car));
                            bestSpeed = speed;
                        }
                    }
                }
            }
            t = (CFlowEntryTailV *)((char *)t + sizeof(CB3ChildBody));
        } while (--left);
    }
    return best;
}

// FUNCTION: 0x001648c0
// Returns the leaf with the largest weight below `n` (a leaf node returns its own).
CFlowLeaf *CB3CrashAnalyser::BestLeaf(CFlowNode *n)
{
    if (n->m_numChildren == 0)
        return n->m_leaf;
    float best = 0.0f;
    CFlowLeaf *result = 0;
    SListLink *p = n->m_children.m_next;
    while (p != &n->m_children) {
        CFlowNode *child = (CFlowNode *)((char *)p - 0x14);
        p = p->m_next;
        CFlowLeaf *l = BestLeaf(child);
        if (l->m_weight > best) {
            result = l;
            best = l->m_weight;
        }
    }
    return result;
}

// FUNCTION: 0x00164920
// The tree node (of the ten at +0x60, stride 0x40) with the most children; null when all are empty.
CFlowNode *CB3CrashAnalyser::LargestCluster()
{
    int best = 0;                       // must be an integer, not a pointer
    int bestCount = 0;
    for (int i = 0; i < 10; i++) {
        int c = m_treeNodes[i].m_numChildren;
        if (c > bestCount) {
            best = (int)&m_treeNodes[i];
            bestCount = c;
        }
    }
    return (CFlowNode *)best;
}

// FUNCTION: 0x001649e0
// Re-sums the weight of every root node of the record.
void FlowResetWeights(CB3CrashAnalyser *rec)
{
    float *w = rec->m_weights;
    for (int i = 0; i < 10; i++)
        w[i] = 0.0f;
    for (SListLink *p = rec->m_roots.m_next; p != &rec->m_roots; p = p->m_next)
        rec->SumWeights((CFlowNode *)((char *)p - 0x14));
}

// FUNCTION: 0x00164a60
// Sums the weights below `n` into n's leaf accumulator.
float CB3CrashAnalyser::SumWeights(CFlowNode *n)
{
    if (n->m_numChildren == 0)
        return n->m_leaf->m_weight;
    float sum = 0.0f;
    SListLink *p = n->m_children.m_next;
    while (p != &n->m_children) {
        CFlowNode *child = (CFlowNode *)((char *)p - 0x14);
        p = p->m_next;
        sum = SumWeights(child) + sum;
    }
    n->m_leaf->m_weightSum = sum;
    return sum;
}

// A ray from m_origin; see Reach (0x164DB0) below.
struct __declspec(align(16)) CFlowRay
{
    CVec4 m_origin;
    float Reach(const void *dir, const void *pos);
};

// 0x164C80 must call CSphereQueryTree::Query (0x1BF640) through this wrapper, or Query changes.
static __forceinline void FlowTreeQuery(void *tree, const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    ((CSphereQueryTree *)tree)->Query(query, fn, ctx);
}

// A racer's car, as the query callback tests it.
static __forceinline bool FlowIsRacer(const CCarEntity *car)
{
    char kind = car->m_driverKind;
    return kind == DRIVERKIND_AI || kind == DRIVERKIND_NETWORK || kind == DRIVERKIND_LOCAL;
}

// The state the query callback (0x164AD0) accumulates into.
struct __declspec(align(16)) CFlowQueryCtx
{
    CVec4     m_pos;                    // +0x00 the owner's position
    CCarEntity *m_owner;                // +0x10
    float     m_best;                   // +0x14
    bool      m_live;                   // +0x18 m_racerClose, outside crash events
};

// FUNCTION: 0x00164ad0
// `score` must be declared between the two tests of `live`: it keeps the compiler from merging them.
// Sphere-query callback of GetFrustumInterest: adds a car's weight to ctx->m_best. The owner's own
// car counts 10. While a racer comes from behind (m_live) only racers' cars (kinds 1-3) count, with their score. Otherwise
// racers' cars count 1000 and the others their score, and the weight falls
// off with the distance from the owner (x2 within 10, x1.5 within 20, x1 within 40, x0.25 within 100,
// none beyond). A node fully inside the query (result 2) adds weight x1.2; a partly inside one adds it
// in proportion to the overlap (box +0x20) over the node's diameter.
bool FlowQueryCb(SSphereNode *node, int result, SSphereHit *box, void *ctx)
{
    CFlowQueryCtx *q = (CFlowQueryCtx *)ctx;
    CB3ChildBody *e = (CB3ChildBody *)((CFlowNode *)node)->m_leaf;
    CCarEntity *car = e->m_car;
    if (car == q->m_owner) {
        q->m_best = q->m_best + kTen;
        return true;
    }
    bool live = q->m_live;
    if (live && !FlowIsRacer(car))
        return true;
    float *score = &e->m_score;
    float w;
    if (!live && FlowIsRacer(car))
        w = 1000.0f;
    else
        w = *score;
    float f = 1.0f;
    if (!live) {
        CVec4 d = Vec4Sub(*(const CVec4 *)node, q->m_pos);
        float dist = d.Length();
        if (dist < kTen)
            f = 2.0f;
        else if (dist < kTwenty)
            f = 1.5f;
        else if (dist < 40.0f)
            f = 1.0f;
        else if (dist < kHundred)
            f = krFlowFarShare;
        else
            f = 0.0f;
    }
    if (result == 2) {
        q->m_best = f * w * 1.2f + q->m_best;
        return true;
    }
    q->m_best = box->c.x / (((const CVec4 *)node)->w * 2.0f) * f * w + q->m_best;
    return true;
}

// The sphere round a car in the record's tree (SSphereNode).
struct CFlowMsgSrc
{
    char  pad00[0x0C];
    float m_radius;                         // +0x0C
};
// The result of the test of such a sphere (SSphereHit): how far it reaches into the one asked for.
struct CFlowMsgArg
{
    char  pad00[0x20];
    float m_depth;                         // +0x20
};

// FUNCTION: 0x00164c30
// Sphere-query callback of ShotWeight: counts the cars in view, 1 for a whole one and its visible share for one at the edge.
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out)
{
    if (msg == 2) {
        *out = *out + krFlowFullWeight;
        return true;
    }
    *out = arg->m_depth / (src->m_radius * 2.0f) + *out;
    return true;
}

// FUNCTION: 0x00164c80
// How much of interest a camera at `b` would see inside `query`. In a crash event the pickups along the view
// come first: if there are any, their weight is the answer.
// `dir` must be made from a copy of query[1].
float CB3CrashAnalyser::GetFrustumInterest(const CVec4 *query, const void *b)
{
    CONV_STACK(b);
    float x = 0.0f;
    if (g_game.IsCrashMode()) {
        CVec4 dir = -CVec4(query[1]);
        CCarEntity *o1 = m_owner;
        x = ((CFlowRay *)b)->Reach(&dir, &o1->m_matrix->row[3]);
        if (x != 0.0f)
            return x;
    }
    {
        CFlowQueryCtx ctx;
        CCarEntity *owner = m_owner;
        ctx.m_best = 0.0f;
        ctx.m_pos = owner->m_matrix->row[3];
        ctx.m_owner = owner;
        ctx.m_live = !g_game.IsCrashMode() && m_racerClose;
        FlowTreeQuery(this, query, (SphereQueryFn)FlowQueryCb, &ctx);
        return ctx.m_best + x;
    }
}

#define g_flowSlots IN_OBJECT(g_world, 0x1265c0, CB3CrashPickup (*)[20])  // 0x00734FC0 (g_eventMarkers.m_pickups)
#define g_flowSlotCount IN_OBJECT(g_world, 0x126b4c, unsigned char *)  // 0x0073554C (g_eventMarkers.m_numPickups)

// FUNCTION: 0x00164db0
// Sums the weights of the pickups that lie ahead of the ray (this = origin) and close to it: for every pickup not yet
// taken with positive projection t on `dir` from the origin, the squared distance from `pos` and the squared
// distance of the pickup from the ray each give a falloff factor; its kind picks the weight.
// The difference vectors must be an array.
float CFlowRay::Reach(const void *dir, const void *pos)
{
    float total = 0.0f;
    for (int i = 0; i < g_flowSlotCount; i++) {
        const CB3CrashPickup *pickup = &g_flowSlots[i];
        if (!pickup->m_taken) {
            const CB3CrashModePickupStruct *rec = pickup->m_rec;
            CVec4 v[2];                         // from the origin; from the nearest point on the ray
            CVec4 pickupPos = rec->m_pos;
            v[0] = Vec4Sub(pickupPos, m_origin);
            float t = v[0].Dot(*(const CVec4 *)dir);
            if (t > 0.0f) {
                CVec4 pickupPos2 = rec->m_pos;
                CVec4 fromCar = Vec4Sub(pickupPos2, *(const CVec4 *)pos);
                float nearCar = 1.0f - fromCar.Dot(fromCar) * krReachRayOverLengthSq;
                if (nearCar > 0.0f) {
                    v[1] = Vec4Sub(v[0], *(const CVec4 *)dir * t);
                    float nearRay = 1.0f - v[1].Dot(v[1]) * krRayFlowReachOneOverWidthSq;
                    if (nearRay > 0.0f) {
                        float weight = 0.0f;
                        switch (rec->m_kind) {
                        case PICKUP_MULTIPLIER_2: weight = 50000.0f; break;
                        case PICKUP_MULTIPLIER_1: weight = 25000.0f; break;
                        case PICKUP_CRASHBREAKER: weight = k10000; break;
                        case PICKUP_CASH_3: weight = k5000; break;
                        case PICKUP_CASH_2: weight = 2000.0f; break;
                        case PICKUP_CASH_1: weight = 1000.0f; break;
                        }
                        total = weight * nearRay * nearCar + total;
                    }
                }
            }
        }
    }
    return total;
}

// A car as the flow record walks it: slot 5 of its vtable answers whether the car is outside the loaded part of the track.
struct CFlowCarVt
{
    virtual void Update() = 0;
    virtual void Release() = 0;
    virtual void StartCrashing() = 0;
    virtual void StopCrashing() = 0;
    virtual void PreStep() = 0;
    virtual bool IsOutsideStream() = 0;
    char          pad04[0x204 - 4];
    const CMatrix *m_matrix;            // +0x204
    char          pad208[0x20E - 0x208];
    bool          m_atRest;                // +0x20E
};

// FUNCTION: 0x00164fb0
// Per-frame update of an active record: drops the entries whose cars left the loaded part of the track, scores and
// re-seats the leaves of the others, advances their timers by dt and refreshes the tree weights.
// `car` must be read before the m_dead test.
void CB3CrashAnalyser::UpdateAnalysis(float dt)
{
    if (!m_active)
        return;
    m_racerClose = false;
    ApplyContacts();
    UpdateCollisionOdds();
    int i = 0;
    if (m_numEntries > 0) do {
        CB3ChildBody *e = &m_entries[i];
        CFlowCarVt *car = (CFlowCarVt *)e->m_car;
        if (e->m_dead)
            continue;
        if (car->IsOutsideStream()) {
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            e->m_score = 0.0f;
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
            e->m_dead = true;
            e->m_passTime = -1.0f;
            e->m_touched = false;
        } else {
            e->m_score = FlowEntryScore(e, this);
            if (!car->m_atRest)
                FlowMoveLeaf(&car->m_matrix->row[3], this, &e->node);
            e->m_sinceContact = e->m_sinceContact + dt;
        }
    } while (++i < m_numEntries);
    Update();
    FlowResetWeights(this);
}

// FUNCTION: 0x001650d0
// Detaches every sphere-tree entry that is still in the tree and empties the record.
void CB3CrashAnalyser::Clear()
{
    for (int i = 0; i < m_numEntries; i++) {
        CB3ChildBody *e = &m_entries[i];
        if (!e->m_dead) {
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
        }
    }
    m_active = false;
    m_nextEntry = 0;
    m_numEntries = 0;
}
#include "core/startvalue.h"
#include "core/vec4init.h"
extern CVec4F g_transparentWhite;
CVec4F g_transparentWhite(1.0f, 1.0f, 1.0f, 0.0f);                 // 0x00414BE0 (nothing reads it)
