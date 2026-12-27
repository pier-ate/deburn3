// race_r447. Part of race_001.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "camera/C_vt_003A93D0.h"
#include "camera/cameratuning.h"        // CShotTree (0x1659A0)
#include "vehicle/vehiclesim.h"         // WorldSectionAt, g_worldStreams
#include "vehicle/netsnapshot.h"        // g_session
#include "game/eventrequest.h"          // g_race.crashSetup2P
#include "app/appstate.h"               // g_app
#include "app/racetask.h"               // g_fe_5A3759
#include "core/maths.h"
#include <math.h>

// The file's own constants, in the game's order (row 447 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants447(float r) { return r * krFlowValue25 + r * krFlowOne + r * krFlowZero; }
void FlowMoveLeaf(const CVec4 *pos, CSphereTree *tree, SSphereNode *node);
struct CFlowMsgSrc;
struct CFlowMsgArg;
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out);      // 0x164C30

// FUNCTION: 0x00163e70
// Sets up the record's sphere tree (level radii, ten nodes at +0x60, one leaf slot per node).
void CFlowRecord::Setup()
{
    int i;          // matching: declared first, and the [1] store goes through `radius` (both permuter forms kept)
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
    m_1049 = false;
    m_1034 = m_numEntries = 0;  // matching: one chained zero
}

// Views of record/driver fields that the shared header only declares as padding.
struct CFlowRecordView : CFlowRecord
{
    CFlowCar *Owner() { return *(CFlowCar **)pad1000; }
};
#define FLOWREC_INT(r, off)   (*(int *)((char *)(r) + (off)))
#define FLOWREC_FLOAT(r, off) (*(float *)((char *)(r) + (off)))
#define FLOWREC_BYTE(r, off)  (*(bool *)((char *)(r) + (off)))

// FUNCTION: 0x00163f70
// Starts the record for `owner`: clears the tree and state, then registers the owner's car, or (when
// the owner's driver is not on this record's slot / is busy) every car on the slot.
bool CFlowRecord::Begin(CFlowCar *owner)
{
    CSphereTree::Init();
    *(CFlowCar **)pad1000 = owner;
    m_slot = owner->m_slot;
    FLOWREC_INT(this, 0x1044) = -1;
    m_cur = -1;
    m_numEntries = 0;
    m_1034 = 0;
    FLOWREC_INT(this, 0x1038) = 0;
    m_1049 = true;
    FLOWREC_FLOAT(this, 0x1040) = 0.0f;
    if (!g_game.IsShowingReplay()) {
        CFlowDriver *d = ((CFlowRecordView *)this)->Owner()->m_driver;
        if (d->m_19BC != m_slot || *(int *)((char *)d + 0x1920) != 0)
            ForCars();
        if (g_raceState.numRacers > 0) {
            int i = 0;
            do {
                Func_164080((CFlowCar *)g_slotCars[i].car);
                i++;
            } while (i < g_raceState.numRacers);
        }
        return true;
    }
    Func_164080(owner);
    return true;
}

// FUNCTION: 0x00164040
void CFlowRecord::ForCars()
{
    for (int i = 0; i < g_hudCarCount; i++) {
        CFlowCar *car = g_flowCars[i];
        if (car->m_slot == m_slot)
            Func_164080(car);
    }
}

#define FLOWENT_I(e, off)  (*(int *)((char *)(e) + (off)))
#define FLOWENT_FL(e, off) (*(float *)((char *)(e) + (off)))
#define FLOWENT_BY(e, off) (*(bool *)((char *)(e) + (off)))

// FUNCTION: 0x00164080
// Adds `car` to the record: reuses the first entry flagged +0x69 (never the current one), else the ring
// slot m_1034 (a full ring first detaches the entry there from the tree, skipping the current entry).
// The entry takes the car's position and radius (car+0x1CC), goes on the pending list and has its
// scores cleared; the owner's entry becomes the current one. +0x64 is the entry's ring number.
void CFlowRecord::Func_164080(CFlowCar *car)
{
    int n = m_numEntries;
    int i;
    for (i = 0; i < m_numEntries; i++) {
        if (m_entries[i].m_keep && i != m_cur)
            break;
    }
    CFlowEntry *e;
    if (i < n) {
        e = &m_entries[i];
    } else {
        e = &m_entries[m_1034];
        if (n == 30) {
            if (m_1034 == m_cur) {
                m_1034 = (m_1034 + 1) % 30;
                e = &m_entries[m_1034];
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
        FLOWENT_I(e, 0x64) = m_1034;
    }
    e->m_car = car;
    float radius = *(float *)((char *)car + 0x1CC);
    const CVec4 *pos = (const CVec4 *)(*(char **)((char *)car + 0x204) + 0x30);
    e->node.m_sphere.x = pos->x;
    e->node.m_sphere.y = pos->y;
    e->node.m_sphere.z = pos->z;
    e->node.m_sphere.w = radius;
    *(CFlowEntry **)e->node.m_pad34 = e;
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
        m_1034 = (m_1034 + 1) % 30;
    }
}

// The car as the 0x164200 scoring reads it.
struct CFlowCarS
{
    char     pad00[0xBC];
    float    m_speed;                   // +0xBC
    char     padC0[0x210 - 0xC0];
    bool     m_210;                     // +0x210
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
    float       m_50;                   // +0x50
    float       m_54;                   // +0x54
};
struct CFlowRecordS
{
    char        pad000[0x1000];
    CFlowCarS  *m_curCar;               // +0x1000
    char        pad1004[0x1048 - 0x1004];
    bool        m_1048;                 // +0x1048
};
// 0x1942F0 CRaceProgress::RacerAhead (game/racers.h; src/score/score.cpp): b->RacerAhead(a) (b=EDI, a=ESI).

// esc593: the game's 16-aligned frames of 0x164200 and 0x166DA0 from a call-free forceinline helper, not a dead
// CVec4 in the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).
static __forceinline void FlowAlign16()
{
    CVec4 align16;                      // dead: the original frame is 16-aligned (and esp,-16)
    (void)align16;
}

// FUNCTION: 0x00164200
// esc287: MATCH with plain `100.0f` literals for both 0x3A2928 uses (the opaque g_k3A2928 object made
// `score += k` load k into a register; a literal is added as the memory operand).
// History (esc203 213 -> 14: RacerAhead stand-in with the game's body (104), no car local: e->m_car reloaded per use as in the game (68), the LapDistance stand-in clobbers XMM0-3 like the game (55), the .rdata const objects g_k38994C/3A2928/3A2808/3A340C opaque in the harness (19; mph loaded once into XMM0), pa before pb (17), one return of `score` (14); left: `score += g_k3A2928` loads the object into XMM0 and adds XMM4 where the game adds the memory operand into XMM4 (`score = g + score` same); earlier esc40: the plain GetLapProgress 0x194400 (R6e))
// Scores how interesting an entry's car is for the flow camera (e=EAX, rec on the stack, ret 4).
float __stdcall FlowEntryScore(CFlowEntryS *e, CFlowRecordS *rec)
{
    FlowAlign16();
    float score = e->m_car->m_speed * g_k38994C;     // m/s to mph (.rdata object: loaded once)
    char k = e->m_car->m_kind;
    if ((k == 1 || k == 2 || k == 3 || k == 4) && e->m_50 > 0.0f && 1.0f > e->m_54) {
        float mph = e->m_car->m_speed * g_k38994C;      // a value of its own: `speed * k * 2` folds k * 2 (q19x)
        score = mph * 2.0f + score;
    }
    if (e->m_car == rec->m_curCar) {
        score += 100.0f;
    } else {
        switch (e->m_car->m_kind) {
        case 1:
        case 2:
        case 3:
            if (g_game.IsShowingReplay()) {
                score = 100.0f;
            } else {
                CFlowCarS *other = rec->m_curCar;
                CFlowCarS *car = e->m_car;
                CRaceProgress *pa = &car->m_racer->progress;
                CRaceProgress *pb = &other->m_racer->progress;
                score = 0.0f;
                if (pb->RacerAhead(pa) && !car->m_210) {
                    float d = pb->GetLapProgress() - pa->GetLapProgress();
                    if (g_k3A2808 > d) {
                        d = d * 0.002f;
                        rec->m_1048 = true;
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
    int       m_4C;                     // +0x4C
    float     m_50;                     // +0x50
    float     m_54;                     // +0x54
    char      pad58[0x68 - 0x58];
    bool      m_68;                     // +0x68
    char      pad69[0x70 - 0x69];
};

// The contact table g_fxContactTable 0x731FC0 (SFxContactRec, fx/fxtypes.h; esc564 made it the one definition,
// fxtypes.h's g_fxContacts is its +4 view).

static inline bool IsFlowFxKind(unsigned char t)
{
    return t == 0 || t == 1 || t == 2 || t == 4;
}

// FUNCTION: 0x001643b0
// esc562: 4 -> MATCH: the record table seen from its real start 0x731FC0 (stamp first, a g_fxContactTable symbol
// the driver defines) with the two entity pointers as NAMED members e0/e1, read in source order (a = e0 first,
// inner test e0 first). The same order through the e[2] array keeps the loop pointer anchored on e[1] (14-19);
// named members anchor it on e0 like the game. A cast `(SFxContactV *)((int *)g_fxContacts - 1)` is 54 (SFxContactV = today's SFxContactRec).
// History (esc257: ddc's split if/else inner test with two store orders, kinds computed e[1] first and tested active && b && a: 30 -> 4, registers and instruction count match; left: ours still anchors the contact IV on e[1] (ecx = c+4: [ecx-4] e[0], [ecx+4] active, [ecx-8] stamp), the game on e[0]; the game-order form (a first, e[0] tested first) is the same with the anchor unchanged, 14-19; single `||` inner test 21; earlier: index loop, count-down pointer, stamp views, SFxEnt** walk; best score 4)
// For every active contact between two flow-kind objects, resets the entries whose car is one of the
// pair and stamps them with the contact's leading dword (this=EDI).
void CFlowRecord::ApplyContacts()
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
                        e->m_4C = c->m_stamp;
                        e->m_54 = 0.0f;
                        e->m_48 = e->m_50 = 0.0f;
                        e->m_44 = 0;
                        e->m_68 = true;
                    }
                } else {
                    e->m_4C = c->m_stamp;
                    e->m_50 = e->m_48 = 0.0f;
                    e->m_54 = 0.0f;
                    e->m_44 = 0;
                    e->m_68 = true;
                }
            }
        }
    }
}

// FUNCTION: 0x00164480
// Distance of the point c - d from the segment direction b - a: *outDist is the squared distance to
// the line, *outT the position along it in segment lengths (-1 when the segment is degenerate)
// (a=EAX, b=ECX, c and d on the stack, outT=EDI, outDist=ESI, ret 8).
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

// One car of Func_1645A0's near-miss table (0x40-byte stack records).
struct __declspec(align(16)) SFlowProximity
{
    CVec4       vel;                // +0x00 the car's velocity (car+0xB0)
    CVec4       pos;                // +0x10 its position (matrix row 3)
    float       reachSq;            // +0x20 the entry's sphere radius, squared
    float       closeness;          // +0x24 best 1 - dist / reach so far (0 = none)
    float       time;               // +0x28 when that closest approach happens
    CFlowEntry *other;              // +0x2C the entry it comes closest to
    CFlowEntry *entry;              // +0x30
};

// Kinds 1..4 of a car take part in the near-miss test.
static __forceinline bool FlowIsRacingKind(const char *car)
{
    char kind = car[0x215];
    return kind == 1 || kind == 2 || kind == 3 || kind == 4;
}

// FUNCTION: 0x001645a0
// h3g / h3s MATCH (79 -> 14 -> 0): the last 14 went with the CONV_STACK pins on c and d in FlowSegDist 0x164480 (a pinned
// pointer parameter makes this caller's locals escape). History: (h3g 79 -> 14: the kind test is an inline bool helper (the fill then falls through,
// -38; every open-coded form is clear-first), FlowSegDist's parameter order (outT, outDist, vel a, pos a, vel b, pos b)
// (-13), the car read through the entry at each use (-14). Left: the vel store one row late in the fill, and the entry
// loaded before the closeness in the last unrolled write-back pass; about 40 forms and AssignRef on each store: 14.
// esc505 104 -> 90: the pair loop's bound is `j < m_numEntries` itself (FlowSegDist is a real body that writes only its out params, so LICM hoists the load after the n>0 test like the game; a `total` local read it before); esc505 also tried: if/else swapped, a switch on the kind (97), n++ in the fill (161), write-back without the `e` local (181, the entry is reloaded per store); old note: the game falls through into the table fill after the kind tests (ours places the clear branch first, so the entry walk is based at +0x50 not at m_car), loads the entry count after the n>0 test, and orders two loads in the write-back; tried (mvploop77): negated test, inline helper, continue, walked table pointer, pointer- vs index-based pair loop (pointers: 154 -> 44), count hoisted inside an n>0 guard, write-back through a pointer / no local; esc367: score now 104, the same at b2727769 (mvploop77) under the current harness: the 154/44 figures above are diff-line counts, not scores)
// Near misses between the record's cars (this=EAX): for every pair of racing cars (kind 1..4) the
// closest approach along their relative velocity; when it comes within the sum of the two squared
// sphere radii, each car keeps the closest partner. Results go to the entries (+0x50 closeness,
// +0x54 time, +0x44 partner); the other cars' entries are cleared. The pair loop's inner bound is the
// record's whole entry count, not the number of table rows (the game reads stale rows past them).
// f10a 90 -> 79: the fill writes `prox[n].field` (no row pointer local): the table walker is based at the pos
// row as in the game. Left: the game lays the fill out on the fall-through (`cmp dl,4; jne clear`), which bases
// the entry walker at m_car; 17 forms of the kind test (positive / negated / switch / continue / n++ after the
// if / int kind / re-read byte) all give our clear-first layout; the FlowSegDist push order; two load pairs
// in the write-back (stores in another order: 117).
void CFlowRecord::Func_1645A0()
{
    SFlowProximity prox[30];
    int n = 0;
    for (int i = 0; i < m_numEntries; i++) {
        CFlowEntry *e = &m_entries[i];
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
            *(CFlowEntry **)((char *)e + 0x44) = 0;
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
        CFlowEntry *e = prox[i].entry;
        FLOWENT_F(e, 0x50) = prox[i].closeness;
        FLOWENT_F(e, 0x54) = prox[i].time;
        *(CFlowEntry **)((char *)e + 0x44) = prox[i].other;
    }
}

CFlowEntry *FlowFastestEntry(CFlowRecord *rec);     // 0x164830 (defined below)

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
    bool  m_2428;                       // +0x2428
};
struct CFlowEntryV
{
    char       pad00[0x40];
    CFlowCarV *m_car;                   // +0x40
    char       pad44[0x50 - 0x44];
    float      m_50;                    // +0x50
    float      m_54;                    // +0x54
    float      m_58;                    // +0x58
    float      m_5C;                    // +0x5C
    char       pad60[9];
    bool       m_69;                    // +0x69
    bool       m_6A;                    // +0x6A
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
    float        m_1040;                // +0x1040
};

// An entry seen from its car member (+0x40): the game's loop walks this pointer.
struct CFlowEntryTailV
{
    CFlowCarV *m_car;                   // entry +0x40
    char       pad04[0x10 - 0x04];
    float      m_50;                    // entry +0x50
    float      m_54;                    // entry +0x54
};

// FUNCTION: 0x00164830
// esc314: the loop walks a view based at the entry's car member (best = t - 0x40), counts with a
// copy of n (rec then arrives in EDX), and the ==4 test reads t->m_car->m_kind, not car->m_kind:
// the different expression tree is what makes the game reload the kind byte.
// The entry of the record whose car is fastest (above 20 in display units), among cars of kinds
// 1..4 that are inside the [0, 1.5) window; null if none (this=EDX).
CFlowEntry *FlowFastestEntry(CFlowRecord *rec)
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
                if (!(t->m_car->m_kind == 4 && car->m_2428)) {
                    if (t->m_50 > 0.0f && t->m_54 < 1.5f) {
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
    return (CFlowEntry *)best;
}

// FUNCTION: 0x001648c0
// Returns the leaf with the largest weight below `n` (a leaf node returns its own).
CFlowLeaf *CFlowRecord::BestLeaf(CFlowNode *n)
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
        if (l->m_60 > best) {
            result = l;
            best = l->m_60;
        }
    }
    return result;
}

// FUNCTION: 0x00164920
// The tree node (of the ten at +0x60, stride 0x40) with the most children; null when all are empty.
CFlowNode *CFlowRecord::Func_164920()
{
    int best = 0;                       // kept as an integer: a pointer here makes the compiler use cmov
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
// Re-sums the weight of every root node of the record (this=EDX).
void FlowResetWeights(CFlowRecord *rec)
{
    float *w = ((CFlowRecordV *)rec)->m_weights;
    for (int i = 0; i < 10; i++)
        w[i] = 0.0f;
    for (SListLink *p = rec->m_roots.m_next; p != &rec->m_roots; p = p->m_next)
        rec->SumWeights((CFlowNode *)((char *)p - 0x14));
}

// FUNCTION: 0x00164a60
// Sums the weights below `n` into n's leaf accumulator.
float CFlowRecord::SumWeights(CFlowNode *n)
{
    if (n->m_numChildren == 0)
        return n->m_leaf->m_60;
    float sum = 0.0f;
    SListLink *p = n->m_children.m_next;
    while (p != &n->m_children) {
        CFlowNode *child = (CFlowNode *)((char *)p - 0x14);
        p = p->m_next;
        sum = SumWeights(child) + sum;
    }
    n->m_leaf->m_00 = sum;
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

// 0x164DB0: `this` is the ray's origin (on the stack, [ebp+8]), dir arrives in ESI, pos at [ebp+0xc]; ret 8,
// result in XMM0. The game's call: push pos; push origin; lea esi,[dir]; call.
struct __declspec(align(16)) CFlowRay
{
    CVec4 m_origin;
    float Reach(const void *dir, const void *pos);
};

// esc66 (esc44 wrapper): called straight from the aligned bodies of 0x164C80 and 0x166DA0,
// CSphereQueryTree::Query 0x1BF640 lost its ctx=EDX in the final link (tools/ebxhunt.py).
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

// The state the query callback (0x164AD0) accumulates into (16-aligned on the frame).
struct __declspec(align(16)) CFlowQueryCtx
{
    CVec4         m_pos;                // +0x00 the owner's key position
    CFlowKeyCar  *m_owner;              // +0x10
    float         m_best;               // +0x14
    bool          m_live;               // +0x18
};

// FUNCTION: 0x00164ad0
// h1k 105 -> MATCH: the entry's score is named (`float *score`) BETWEEN the two guards. Two adjacent ifs on `live`
// are merged by the compiler (the kind byte hoisted, `live` threaded); any statement between them keeps them apart
// (`w = score` there 34, `f = 1.0f` there 53), and a pointer local leaves no code of its own.
// History (all the forms below had the guards adjacent; mvploop79: the game calls the out-of-line CVec4::Length 0x13C10 (this=EAX) where this uses the header inline; esc382 (score 105): a LengthOf noinline COMDAT wrapper (audio_015's) gave the same 105; the game reads the kind byte lazily in each guard (`test cl,cl; je` then `mov al,[edx+0x215]` in both arms, plus a re-test of live before the second kind read) and keeps node in EBX, e in EDI (three saved registers, frame 0x14); tried: the kind test written inline in both guards (an inline helper; unsigned char for the second read; `if (live) {..}` then `live || !racer`): our compiler hoists and CSEs the one load, 129 each; best score 105. f12a: the game's first guard jumps to the FINAL `return true` (pop edi; pop esi; mov al,1), the `test cl,cl; jne` after the first kind test is the second condition's own `!live` test, and A's `je` skips it: the game's optimiser did not know `live` there, only late branch chaining did. Tried: `if (!live || IsRacer(car)) { .. } return true;` with the helper in both conditions 129 (same code as the two-guard form), the helper reading `e->m_car` itself 129, `q->m_live` re-read in every test 129, a second helper with another access width (no hoist, but the live+racer path is threaded past the second test and laid out first) 123, a switch helper (93, but a range test `jle`/`cmp 3`, not the game's 2/3/1 chain: not kept))
// Sphere-query callback of Func_164C80 (cdecl): adds a node's flow weight to ctx->m_best. The owner's own
// car counts 10. Other entries weigh their +0x60 score, or 1000 for racing cars (kinds 1-3) outside live
// play (in live play only racing cars count, with their score); outside live play the weight also falls
// off with the distance from the owner (x2 within 10, x1.5 within 20, x1 within 40, x0.25 within 100,
// none beyond). A node fully inside the query (result 2) adds weight x1.2; a partly inside one adds it
// in proportion to the overlap (box +0x20) over the node's diameter.
bool FlowQueryCb(SSphereNode *node, int result, SSphereHit *box, void *ctx)
{
    CFlowQueryCtx *q = (CFlowQueryCtx *)ctx;
    CFlowEntry *e = *(CFlowEntry **)((char *)node + 0x34);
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
// Matched with: Reach's `this` = b (the ray origin), the reversed direction a temporary copy negated into its own
// local (`-CVec4(query[1])`: one slot, the game's copy-back order), no CONV_STACK(query), and 0x166DA0 calling Query
// through FlowTreeQuery too (Query keeps ctx=EDX only when no aligned body calls it directly).
// Best flow weight of the entries near the query: the replay path first tries the reversed direction
// against the owner's key context and returns its non-zero result outright (this=EAX, two stack
// args, ret 8).
float CFlowRecord::Func_164C80(const CVec4 *query, const void *b)
{
    CONV_STACK(b);
    float x = 0.0f;
    if (g_game.IsShowingReplay()) {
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
        ctx.m_live = !g_game.IsShowingReplay() && FLOWREC_BYTE(this, 0x1048);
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
// h3g MATCH (51 -> 0): the difference vectors are elements of a CVec4 v[2] (51 -> 6; as named locals VC drops the game's
// `movaps xmm1,xmm2` copy and swaps two XMM pairs), and a plain indexed loop over g_flowSlots (6 -> 0).
// Sums the weights of the attractors that lie ahead of the ray (this = origin) and close to it: for every enabled
// slot with positive projection t on `dir` from the origin, the squared distance from `pos` and the squared
// distance of the entity from the ray each give a falloff factor; the kind picks the weight (dir=ESI, ret 8).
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
    bool          m_20E;                // +0x20E
};
#define FLOWENT_B(e, off) (*(bool *)((char *)(e) + (off)))

// FUNCTION: 0x00164fb0
// esc203: the RacerAhead stand-in with the game's register params (95 -> 53), the car read before the m_keep
// test (the game loads it above the branch: 53 -> 8) and the +0x54 store after m_keep (8 -> MATCH).
// Per-frame update of an active record: drops the entries whose cars left the flow, scores and
// re-seats the leaves of the others, advances their timers by dt and refreshes the tree weights
// (this=EAX, dt on the stack, ret 4).
void CFlowRecord::Func_164FB0(float dt)
{
    if (!m_1049)
        return;
    *(bool *)((char *)this + 0x1048) = false;
    ApplyContacts();
    Func_1645A0();
    int i = 0;
    if (m_numEntries > 0) do {
        CFlowEntry *e = &m_entries[i];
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
            if (!car->m_20E)
                FlowMoveLeaf((const CVec4 *)((char *)car->m_live + 0x30), this, &e->node);
            FLOWENT_F(e, 0x48) = FLOWENT_F(e, 0x48) + dt;
        }
    } while (++i < m_numEntries);
    Update();
    FlowResetWeights(this);
}

// FUNCTION: 0x001650d0
// Detaches every sphere-tree entry that isn't kept and empties the record (this=EDI).
void CFlowRecord::Clear()
{
    for (int i = 0; i < m_numEntries; i++) {
        CFlowEntry *e = &m_entries[i];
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
    m_1049 = false;
    m_1034 = 0;
    m_numEntries = 0;
}
#include "core/startvalue.h"
#include "core/vec4init.h"
extern CVec4F g_414BE0;
CVec4F g_414BE0(1.0f, 1.0f, 1.0f, 0.0f);                 // 0x00414BE0 (q38x: nothing reads it)
