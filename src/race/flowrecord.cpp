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
#include "core/rdataconst.h"            // g_k3A7F34
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "core/matrix.h"
#include "render/water.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "cg1/frustum.h"
#include "gamemodes/gamemode.h"
#include "camera/camerarig.h"
#include "camera/cameratuning.h"        // CShotTree (0x1659A0)
#include "vehicle/vehiclesim.h"         // WorldSectionAt, g_worldStreams
#include "vehicle/netsnapshot.h"        // g_session
#include "game/eventrequest.h"          // g_race.crashSetup2P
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
const float krFlowHiddenShare = 0.25f;

const float krReachRayInvLength = 1.0f / (krFlowRayLength * krFlowRayLength); // 0x005A9278 2.5e-05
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
    m_nodes = (SSphereNode *)((char *)this + 0x60);
    m_levelRadius[3] = 75.0f;
    m_levelRadius[4] = g_k3A7F34;
    CSphereTree::Init();
    for (i = 0; i < 10; i++)
        *(CFlowLeaf **)((char *)this + 0x94 + i * 0x40) = (CFlowLeaf *)(pad1008 + i * 4);
    float *radius = m_levelRadius;
    radius[1] = g_k3A795C;
    m_active = false;
    m_nextEntry = m_numEntries = 0;  // must be one statement
}

// Views of record/driver fields that the shared header only declares as padding.
struct CFlowRecordView : CB3CrashAnalyser
{
    CFlowCar *Owner() { return *(CFlowCar **)pad1000; }
};
#define FLOWREC_INT(r, off)   (*(int *)((char *)(r) + (off)))
#define FLOWREC_FLOAT(r, off) (*(float *)((char *)(r) + (off)))
#define FLOWREC_BYTE(r, off)  (*(bool *)((char *)(r) + (off)))

// FUNCTION: 0x00163f70
// Starts the record for `owner`: clears the tree and state, then registers the owner's car, or (when
// the owner's driver is not on this record's slot / is busy) every car on the slot.
bool CB3CrashAnalyser::Begin(CFlowCar *owner)
{
    CSphereTree::Init();
    *(CFlowCar **)pad1000 = owner;
    m_slot = owner->m_slot;
    FLOWREC_INT(this, 0x1044) = -1;
    m_cur = -1;
    m_numEntries = 0;
    m_nextEntry = 0;
    FLOWREC_INT(this, 0x1038) = 0;
    m_active = true;
    FLOWREC_FLOAT(this, 0x1040) = 0.0f;
    if (!g_game.IsCrashMode()) {
        CFlowDriver *d = ((CFlowRecordView *)this)->Owner()->m_driver;
        if (d->m_slot != m_slot || *(int *)((char *)d + 0x1920) != 0)
            ForCars();
        if (g_raceState.numRacers > 0) {
            int i = 0;
            do {
                AddCollidingBody((CFlowCar *)g_slotCars[i].car);
                i++;
            } while (i < g_raceState.numRacers);
        }
        return true;
    }
    AddCollidingBody(owner);
    return true;
}

// FUNCTION: 0x00164040
void CB3CrashAnalyser::ForCars()
{
    for (int i = 0; i < g_hudCarCount; i++) {
        CFlowCar *car = g_flowCars[i];
        if (car->m_slot == m_slot)
            AddCollidingBody(car);
    }
}

#define FLOWENT_I(e, off)  (*(int *)((char *)(e) + (off)))
#define FLOWENT_FL(e, off) (*(float *)((char *)(e) + (off)))
#define FLOWENT_BY(e, off) (*(bool *)((char *)(e) + (off)))

// FUNCTION: 0x00164080
// Adds `car` to the record: reuses the first entry flagged +0x69 (never the current one), else the ring
// slot m_nextEntry (a full ring first detaches the entry there from the tree, skipping the current entry).
// The entry takes the car's position and radius (car+0x1CC), goes on the pending list and has its
// scores cleared; the owner's entry becomes the current one. +0x64 is the entry's ring number.
void CB3CrashAnalyser::AddCollidingBody(CFlowCar *car)
{
    int n = m_numEntries;
    int i;
    for (i = 0; i < m_numEntries; i++) {
        if (m_entries[i].m_keep && i != m_cur)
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
        FLOWENT_I(e, 0x64) = m_nextEntry;
    }
    e->m_car = car;
    float radius = *(float *)((char *)car + 0x1CC);
    const CVec4 *pos = (const CVec4 *)(*(char **)((char *)car + 0x204) + 0x30);
    e->node.m_sphere.x = pos->x;
    e->node.m_sphere.y = pos->y;
    e->node.m_sphere.z = pos->z;
    e->node.m_sphere.w = radius;
    *(CB3ChildBody **)e->node.m_pad34 = e;
    e->node.m_parent = 0;
    e->node.m_numChildren = 0;
    e->node.m_link.m_next = m_pending.m_next;
    e->node.m_link.m_prev = &m_pending;
    m_pending.m_next->m_prev = &e->node.m_link;
    m_pending.m_next = &e->node.m_link;
    FLOWENT_FL(e, 0x4C) = 0.0f;
    FLOWENT_FL(e, 0x48) = 0.0f;
    FLOWENT_FL(e, 0x60) = 0.0f;
    FLOWENT_FL(e, 0x50) = 0.0f;
    FLOWENT_FL(e, 0x54) = 0.0f;
    FLOWENT_I(e, 0x44) = 0;
    FLOWENT_BY(e, 0x68) = false;
    FLOWENT_BY(e, 0x69) = false;
    FLOWENT_BY(e, 0x6A) = false;
    if (car == ((CFlowRecordView *)this)->Owner()) {
        m_cur = FLOWENT_I(e, 0x64);
        FLOWREC_INT(this, 0x1044) = *(int *)((char *)e->m_car->m_driver + 0x18D0);
    }
    if (i == m_numEntries) {
        if (m_numEntries < 30)
            m_numEntries++;
        m_nextEntry = (m_nextEntry + 1) % 30;
    }
}

// The car as the 0x164200 scoring reads it.
struct CFlowCarS
{
    char     pad00[0xBC];
    float    m_speed;                   // +0xBC
    char     padC0[0x210 - 0xC0];
    bool     m_crashed;                     // +0x210
    char     pad211[4];
    char          m_kind;               // +0x215
    char     pad216[0x13F4 - 0x216];
    CRacer  *m_racer;                   // +0x13F4
};
struct CFlowEntryS
{
    char        pad00[0x40];
    CFlowCarS  *m_car;                  // +0x40
    char        pad44[0x50 - 0x44];
    float       m_closeness;                   // +0x50
    float       m_passTime;                   // +0x54
};
struct CFlowRecordS
{
    char        pad000[0x1000];
    CFlowCarS  *m_curCar;               // +0x1000
    char        pad1004[0x1048 - 0x1004];
    bool        m_racerClose;                 // +0x1048
};

// FlowEntryScore must have an unused vector among its locals, and it must come from a helper like this.
static __forceinline void FlowAlign16()
{
    CVec4 align16;
    (void)align16;
}

// FUNCTION: 0x00164200
// Scores how interesting an entry's car is for the camera: its speed in mph, three times that if it is about to come
// close to another car, plus 100 for the owner's car. Racers count by how near they are in the race, not by speed;
// traffic counts 50 and loose props 12.5 (probably: kinds 4 and 7). e->m_car must be read at each use.
float __stdcall FlowEntryScore(CFlowEntryS *e, CFlowRecordS *rec)
{
    FlowAlign16();
    float score = e->m_car->m_speed * g_k38994C;     // m/s to mph
    char k = e->m_car->m_kind;
    if ((k == 1 || k == 2 || k == 3 || k == 4) && e->m_closeness > 0.0f && 1.0f > e->m_passTime) {
        float mph = e->m_car->m_speed * g_k38994C;      // must be a local
        score = mph * 2.0f + score;
    }
    if (e->m_car == rec->m_curCar) {
        score += 100.0f;
    } else {
        switch (e->m_car->m_kind) {
        case 1:
        case 2:
        case 3:
            if (g_game.IsCrashMode()) {
                score = 100.0f;
            } else {
                CFlowCarS *other = rec->m_curCar;
                CFlowCarS *car = e->m_car;
                CRaceProgress *pa = &car->m_racer->progress;
                CRaceProgress *pb = &other->m_racer->progress;
                score = 0.0f;
                if (pb->RacerAhead(pa) && !car->m_crashed) {
                    float d = pb->GetLapProgress() - pa->GetLapProgress();
                    if (g_k3A2808 > d) {
                        d = d * 0.002f;
                        rec->m_racerClose = true;
                        score = (d * 2.0f - d * d) * g_k3A340C;
                    }
                }
            }
            break;
        case 4:
            score = 50.0f;
            break;
        case 7:
            score = 12.5f;
            break;
        }
    }
    return score;
}

// A flow entry as the contact scan sees it.
struct CFlowEntryFx
{
    char      pad00[0x40];
    CFlowCar *m_car;                    // +0x40
    int       m_44;                     // +0x44
    float     m_48;                     // +0x48
    int       m_contactStamp;                     // +0x4C
    float     m_closeness;                     // +0x50
    float     m_passTime;                     // +0x54
    char      pad58[0x68 - 0x58];
    bool      m_touched;                     // +0x68
    char      pad69[0x70 - 0x69];
};

static inline bool IsFlowFxKind(unsigned char t)
{
    return t == 0 || t == 1 || t == 2 || t == 4;
}

// FUNCTION: 0x001643b0
// For every active contact between two cars, resets the entries whose car is one of the
// pair and stamps them with the contact's first dword. The two entities must be named members (e0, e1), not an array,
// and the two cases must be written out, each with its own order of stores.
void CB3CrashAnalyser::ApplyContacts()
{
    if (g_fxContactCount <= 0)
        return;
    SFxContactRec *c = g_fxContactTable;
    for (int n = g_fxContactCount; n; n--, c++) {
        bool a = IsFlowFxKind(c->e0->type);
        bool b = IsFlowFxKind(c->e1->type);
        if (c->active && a && b) {
            CFlowEntryFx *e = (CFlowEntryFx *)m_entries;
            for (int j = 0; j < m_numEntries; j++, e++) {
                char *car = (char *)e->m_car;
                if (car != c->e0->owner) {
                    if (car == c->e1->owner) {
                        e->m_contactStamp = c->m_stamp;
                        e->m_passTime = 0.0f;
                        e->m_48 = e->m_closeness = 0.0f;
                        e->m_44 = 0;
                        e->m_touched = true;
                    }
                } else {
                    e->m_contactStamp = c->m_stamp;
                    e->m_closeness = e->m_48 = 0.0f;
                    e->m_passTime = 0.0f;
                    e->m_44 = 0;
                    e->m_touched = true;
                }
            }
        }
    }
}

// FUNCTION: 0x00164480
// Distance of the point c - d from the segment direction b - a: *outDist is the squared distance to
// the line, *outT the position along it in segment lengths (-1 when the segment is degenerate).
void __stdcall FlowSegDist(float *outT, float *outDist, const CVec4 *a, const CVec4 *c, const CVec4 *b, const CVec4 *d)
{
    CVec4 dir = Vec4Sub(*b, *a);
    CVec4 e;
    e = Vec4Sub(*c, *d);
    if (LengthSq(dir) < kVec4ZeroLenSq) {
        *outDist = LengthSq(e);
        *outT = -1.0f;
        return;
    }
    float len = dir.NormaliseLength();
    float t = dir.Dot(e);
    float ee = LengthSq(e);
    *outDist = ee - t * t;
    *outT = t / len;
}
#define FLOWENT_F(e, off) (*(float *)((char *)(e) + (off)))

// One car of UpdateCollisionOdds's near-miss table (0x40-byte stack records).
struct __declspec(align(16)) SFlowProximity
{
    CVec4       vel;                // +0x00 the car's velocity (car+0xB0)
    CVec4       pos;                // +0x10 its position (matrix row 3)
    float       reachSq;            // +0x20 the entry's sphere radius, squared
    float       closeness;          // +0x24 best 1 - dist / reach so far (0 = none)
    float       time;               // +0x28 when that closest approach happens
    CB3ChildBody *other;              // +0x2C the entry it comes closest to
    CB3ChildBody *entry;              // +0x30
};

// Kinds 1..4 of a car take part in the near-miss test. Must be a helper.
static __forceinline bool FlowIsRacingKind(const char *car)
{
    char kind = car[0x215];
    return kind == 1 || kind == 2 || kind == 3 || kind == 4;
}

// FUNCTION: 0x001645a0
// Near misses between the record's cars: for every pair of racing cars (kind 1..4) the
// closest approach along their relative velocity; when it comes within the sum of the two squared
// sphere radii, each car keeps the closest partner. Results go to the entries (+0x50 closeness,
// +0x54 time, +0x44 partner); the other cars' entries are cleared. The pair loop's inner bound is the
// record's whole entry count, not the number of table rows (the original reads stale rows past them).
// The rows must be filled as prox[n].field, without a pointer to the row.
void CB3CrashAnalyser::UpdateCollisionOdds()
{
    SFlowProximity prox[30];
    int n = 0;
    for (int i = 0; i < m_numEntries; i++) {
        CB3ChildBody *e = &m_entries[i];
        if (FlowIsRacingKind((char *)e->m_car)) {
            prox[n].vel = *(const CVec4 *)((char *)e->m_car + 0xB0);
            prox[n].pos = *(const CVec4 *)(*(char **)((char *)e->m_car + 0x204) + 0x30);
            prox[n].reachSq = e->node.m_sphere.w * e->node.m_sphere.w;
            prox[n].closeness = 0.0f;
            prox[n].time = 0.0f;
            prox[n].other = 0;
            prox[n].entry = e;
            n++;
        } else {
            FLOWENT_F(e, 0x50) = 0.0f;
            FLOWENT_F(e, 0x54) = 0.0f;
            *(CB3ChildBody **)((char *)e + 0x44) = 0;
        }
    }
    for (int i = 0; i < n; i++) {
        SFlowProximity *a = &prox[i];
        for (int j = i + 1; j < m_numEntries; j++) {
            SFlowProximity *b = &prox[j];
            float t;
            float dist;
            FlowSegDist(&t, &dist, &a->vel, &a->pos, &b->vel, &b->pos);
            if (t > 0.0f) {
                float reach = a->reachSq + b->reachSq;
                if (reach > dist) {
                    float f = 1.0f - dist / reach;
                    if (f > a->closeness) {
                        a->closeness = f;
                        a->time = t;
                        a->other = b->entry;
                    }
                    if (f > b->closeness) {
                        b->closeness = f;
                        b->time = t;
                        b->other = a->entry;
                    }
                }
            }
        }
    }
    for (int i = 0; i < n; i++) {
        CB3ChildBody *e = prox[i].entry;
        FLOWENT_F(e, 0x50) = prox[i].closeness;
        FLOWENT_F(e, 0x54) = prox[i].time;
        *(CB3ChildBody **)((char *)e + 0x44) = prox[i].other;
    }
}

CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec);     // 0x164830 (defined below)

// Local views of the parts of the car, entry and record that these helpers read (the shared
// CFlowCar/CFlowEntry/CFlowRecord declarations only cover the fields other code needed).
struct CFlowXformV
{
    char  pad00[0x30];
    CVec4 m_pos;                        // +0x30 the car's position (matrix row 3)
};
struct CFlowCarV
{
    char  pad00[0xBC];
    float m_speed;                      // +0xBC
    char  padC0[0x204 - 0xC0];
    CFlowXformV  *m_xf;                 // +0x204
    char  pad208[0x215 - 0x208];
    char          m_kind;               // +0x215 1..4 = racer kinds that count
    char  pad216[0x2428 - 0x216];
    bool  m_isTrailer;                       // +0x2428
};
struct CFlowEntryV
{
    char       pad00[0x40];
    CFlowCarV *m_car;                   // +0x40
    char       pad44[0x50 - 0x44];
    float      m_closeness;                    // +0x50
    float      m_passTime;                    // +0x54
    float      m_pathAlong;                    // +0x58
    float      m_pathDist;                    // +0x5C
    char       pad60[9];
    bool       m_dead;                    // +0x69
    bool       m_awarded;                    // +0x6A
    char       pad6B[5];
};
struct CFlowRecordV
{
    char         pad000[0x2E0];
    CFlowEntryV  m_entries[30];         // +0x2E0
    char         pad1000[8];
    float        m_weights[10];         // +0x1008
    int          m_numEntries;          // +0x1030
    char         pad1034[0x1040 - 0x1034];
    float        m_sinceAward;                // +0x1040
};

// An entry seen from its car member (+0x40): FlowFastestEntry must walk this pointer.
struct CFlowEntryTailV
{
    CFlowCarV *m_car;                   // entry +0x40
    char       pad04[0x10 - 0x04];
    float      m_closeness;                    // entry +0x50
    float      m_passTime;                    // entry +0x54
};

// FUNCTION: 0x00164830
// The entry of the record whose car is fastest (above 20 mph), among cars of kinds
// 1..4 that will come close to another car within 1.5 seconds; null if none.
// The loop must count down a copy of n, and the last kind test must read t->m_car again.
CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec)
{
    CFlowRecordV *r = (CFlowRecordV *)rec;
    CFlowEntryV *best = 0;
    float bestSpeed = g_k3A7950;        // 20 mph
    int n = r->m_numEntries;
    if (n > 0) {
        CFlowEntryTailV *t = (CFlowEntryTailV *)&r->m_entries[0].m_car;
        int left = n;
        do {
            CFlowCarV *car = t->m_car;
            if (car->m_kind == 1 || car->m_kind == 2 || car->m_kind == 3 || car->m_kind == 4) {
                if (!(t->m_car->m_kind == 4 && car->m_isTrailer)) {
                    if (t->m_closeness > 0.0f && t->m_passTime < 1.5f) {
                        float speed = car->m_speed * g_k38994C;
                        if (speed > bestSpeed) {
                            best = (CFlowEntryV *)((char *)t - 0x40);
                            bestSpeed = speed;
                        }
                    }
                }
            }
            t = (CFlowEntryTailV *)((char *)t + sizeof(CFlowEntryV));
        } while (--left);
    }
    return (CB3ChildBody *)best;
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
        int c = ((CFlowNode *)((char *)this + 0x60 + i * 0x40))->m_numChildren;
        if (c > bestCount) {
            best = (int)this + 0x60 + i * 0x40;
            bestCount = c;
        }
    }
    return (CFlowNode *)best;
}

// FUNCTION: 0x001649e0
// Re-sums the weight of every root node of the record.
void FlowResetWeights(CB3CrashAnalyser *rec)
{
    float *w = ((CFlowRecordV *)rec)->m_weights;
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

// The car's key context holder (+0x204 -> +0x30).
struct CFlowKeyLive
{
    char pad00[0x30];
    char m_ctx[1];                      // +0x30 (a CKeyCtx)
};
struct CFlowKeyCar
{
    char          pad00[0x204];
    CFlowKeyLive *m_live;               // +0x204
};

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

// A racing car (kinds 1-3), as the query callback tests it.
static __forceinline bool FlowIsRacer(const char *car)
{
    char kind = car[0x215];
    return kind == 2 || kind == 3 || kind == 1;
}

// The state the query callback (0x164AD0) accumulates into.
struct __declspec(align(16)) CFlowQueryCtx
{
    CVec4         m_pos;                // +0x00 the owner's key position
    CFlowKeyCar  *m_owner;              // +0x10
    float         m_best;               // +0x14
    bool          m_live;               // +0x18
};

// FUNCTION: 0x00164ad0
// `score` must be declared between the two tests of `live`: it keeps the compiler from merging them.
// Sphere-query callback of GetFrustumInterest: adds a node's flow weight to ctx->m_best. The owner's own
// car counts 10. Other entries weigh their +0x60 score, or 1000 for racing cars (kinds 1-3) outside live
// play (in live play only racing cars count, with their score); outside live play the weight also falls
// off with the distance from the owner (x2 within 10, x1.5 within 20, x1 within 40, x0.25 within 100,
// none beyond). A node fully inside the query (result 2) adds weight x1.2; a partly inside one adds it
// in proportion to the overlap (box +0x20) over the node's diameter.
bool FlowQueryCb(SSphereNode *node, int result, SSphereHit *box, void *ctx)
{
    CFlowQueryCtx *q = (CFlowQueryCtx *)ctx;
    CB3ChildBody *e = *(CB3ChildBody **)((char *)node + 0x34);
    char *car = (char *)e->m_car;
    if ((CFlowKeyCar *)car == q->m_owner) {
        q->m_best = q->m_best + g_k3A7F34;
        return true;
    }
    bool live = q->m_live;
    if (live && !FlowIsRacer(car))
        return true;
    float *score = (float *)((char *)e + 0x60);
    float w;
    if (!live && FlowIsRacer(car))
        w = 1000.0f;
    else
        w = *score;
    float f = 1.0f;
    if (!live) {
        CVec4 d = Vec4Sub(*(const CVec4 *)node, q->m_pos);
        float dist = d.Length();
        if (dist < g_k3A7F34)
            f = 2.0f;
        else if (dist < g_k3A7950)
            f = 1.5f;
        else if (dist < 40.0f)
            f = 1.0f;
        else if (dist < g_k3A2928)
            f = krFlowHiddenShare;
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

struct CFlowMsgSrc
{
    char  pad00[0x0C];
    float m_0C;                         // +0x0C
};
struct CFlowMsgArg
{
    char  pad00[0x20];
    float m_20;                         // +0x20
};

// FUNCTION: 0x00164c30
// Callback: adds one flow step to *out.
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out)
{
    if (msg == 2) {
        *out = *out + krFlowFullWeight;
        return true;
    }
    *out = arg->m_20 / (src->m_0C * 2.0f) + *out;
    return true;
}

// FUNCTION: 0x00164c80
// How much of interest a camera at `b` would see inside `query`. With IsCrashMode the attractors along the view
// come first: if there are any, their weight is the answer.
// `dir` must be made from a copy of query[1].
float CB3CrashAnalyser::GetFrustumInterest(const CVec4 *query, const void *b)
{
    CONV_STACK(b);
    float x = 0.0f;
    if (g_game.IsCrashMode()) {
        CVec4 dir = -CVec4(query[1]);
        CFlowKeyCar *o1 = *(CFlowKeyCar **)pad1000;
        x = ((CFlowRay *)b)->Reach(&dir, (char *)o1->m_live + 0x30);
        if (x != 0.0f)
            return x;
    }
    {
        CFlowQueryCtx ctx;
        CFlowKeyCar *owner = *(CFlowKeyCar **)pad1000;
        ctx.m_best = 0.0f;
        ctx.m_pos = *(CVec4 *)((char *)owner->m_live + 0x30);
        ctx.m_owner = owner;
        ctx.m_live = !g_game.IsCrashMode() && FLOWREC_BYTE(this, 0x1048);
        FlowTreeQuery(this, query, (SphereQueryFn)FlowQueryCb, &ctx);
        return ctx.m_best + x;
    }
}

// Table of 20 attractor slots at 0x734FC0 (the slot array that CVehicleModelSet::m_fx1 declares at the same address),
// 0x10 bytes each; the live count is the byte at 0x73554C.
struct SFlowAttractor
{
    CVec4         m_pos;            // +0x00 (a CVec4 copy source, not necessarily aligned)
    unsigned char m_kind;           // +0x10 weight class 1..7
};
struct SFlowSlot
{
    SFlowAttractor *m_entity;       // +0x00
    int             m_04;
    char            m_disabled;     // +0x08
    char            pad09[7];
};
#define g_flowSlots IN_OBJECT(g_world, 0x1265c0, SFlowSlot (*)[20])  // 0x00734FC0
#define g_flowSlotCount IN_OBJECT(g_world, 0x126b4c, unsigned char *)  // 0x0073554C

// FUNCTION: 0x00164db0
// Sums the weights of the attractors that lie ahead of the ray (this = origin) and close to it: for every enabled
// slot with positive projection t on `dir` from the origin, the squared distance from `pos` and the squared
// distance of the entity from the ray each give a falloff factor; the kind picks the weight.
// The difference vectors must be an array.
float CFlowRay::Reach(const void *dir, const void *pos)
{
    float total = 0.0f;
    for (int i = 0; i < g_flowSlotCount; i++) {
        const SFlowSlot *s = &g_flowSlots[i];
        if (!s->m_disabled) {
            const SFlowAttractor *e = s->m_entity;
            CVec4 v[2];                         // from the origin; from the nearest point on the ray
            CVec4 p1 = e->m_pos;
            v[0] = Vec4Sub(p1, m_origin);
            float t = v[0].Dot(*(const CVec4 *)dir);
            if (t > 0.0f) {
                CVec4 p2 = e->m_pos;
                CVec4 d2 = Vec4Sub(p2, *(const CVec4 *)pos);
                float f = 1.0f - d2.Dot(d2) * krReachRayInvLength;
                if (f > 0.0f) {
                    v[1] = Vec4Sub(v[0], *(const CVec4 *)dir * t);
                    float g = 1.0f - v[1].Dot(v[1]) * krRayFlowReachOneOverWidthSq;
                    if (g > 0.0f) {
                        float w = 0.0f;
                        switch (e->m_kind) {
                        case 6: w = 50000.0f; break;
                        case 5: w = 25000.0f; break;
                        case 7: w = g_k3A340C; break;
                        case 3: w = g_k3A3408; break;
                        case 2: w = 2000.0f; break;
                        case 1: w = 1000.0f; break;
                        }
                        total = w * g * f + total;
                    }
                }
            }
        }
    }
    return total;
}

// A car as the flow record walks it: slot 5 of its vtable answers whether the car has left the flow.
struct CFlowCarVt
{
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
    virtual void Slot4() = 0;
    virtual bool Slot5() = 0;
    char          pad04[0x204 - 4];
    CFlowKeyLive *m_live;               // +0x204
    char          pad208[0x20E - 0x208];
    bool          m_atRest;                // +0x20E
};
#define FLOWENT_B(e, off) (*(bool *)((char *)(e) + (off)))

// FUNCTION: 0x00164fb0
// Per-frame update of an active record: drops the entries whose cars left the flow, scores and
// re-seats the leaves of the others, advances their timers by dt and refreshes the tree weights.
// `car` must be read before the m_keep test.
void CB3CrashAnalyser::UpdateAnalysis(float dt)
{
    if (!m_active)
        return;
    *(bool *)((char *)this + 0x1048) = false;
    ApplyContacts();
    UpdateCollisionOdds();
    int i = 0;
    if (m_numEntries > 0) do {
        CB3ChildBody *e = &m_entries[i];
        CFlowCarVt *car = (CFlowCarVt *)e->m_car;
        if (e->m_keep)
            continue;
        if (car->Slot5()) {
            if (e->node.m_parent)
                RemoveChild(&e->node);
            else
                e->node.m_link.Unlink();
            FLOWENT_F(e, 0x60) = 0.0f;
            e->node.m_link.m_prev = 0;
            e->node.m_link.m_next = 0;
            e->node.m_dirtyLink.m_prev = 0;
            e->node.m_dirtyLink.m_next = 0;
            e->m_keep = true;
            FLOWENT_F(e, 0x54) = -1.0f;
            FLOWENT_B(e, 0x68) = false;
        } else {
            FLOWENT_F(e, 0x60) = FlowEntryScore((CFlowEntryS *)e, (CFlowRecordS *)this);
            if (!car->m_atRest)
                FlowMoveLeaf((const CVec4 *)((char *)car->m_live + 0x30), this, &e->node);
            FLOWENT_F(e, 0x48) = FLOWENT_F(e, 0x48) + dt;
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
        if (!e->m_keep) {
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
extern CVec4F g_414BE0;
CVec4F g_414BE0(1.0f, 1.0f, 1.0f, 0.0f);                 // 0x00414BE0 (nothing reads it)
