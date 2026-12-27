// The camera that shows a player's crash: it picks a crashed car, tries shots around it, weighs each by the cars it can
// see, and cuts or blends to the best (0x165140-0x166EB0). Also what it shows during a replay.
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

const float krFlowSpeedScale = 2.0f;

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
const float krFlowWindowShare  = 0.75f;
const float krShotAEyeDistance = 3.5f;
const float krShotAEyeRange    = 7.0f;
const float krShotBEyeRange    = 14.0f;
const float krFlowFull         = 1.0f;
const float krShotAHeight      = 3.5f;
const float krShotASide        = 3.5f;
const float krShotRightAngle   = 90.0f;
const float krShotAFov         = 60.0f;
const float krShotFovStep      = 30.0f;
const float krShotARoll        = 3.0f;
const float krShotAValue3      = 3.0f;
const float krShotBRoll        = 6.0f;
const float krFlowEntryTime    = 1.5f;
const float krShotValue25      = 2.5f;
const float krShotCDistance    = 4.5f;
const float krShotCValue6      = 6.0f;
const float krShotSmallestFov  = 8.0f;
const float krShotCRange       = 14.0f;
const float krFlowBetterScore  = 1.25f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
// Some of the same values stand in the code below as plain numbers and must stay so.
inline float UnplacedConstants448(float r) { return r * krFlowSpeedScale + r * krFlowFull + r * krShotAHeight + r * krShotASide + r * krShotRightAngle + r * krShotFovStep + r * krShotAValue3 + r * krFlowEntryTime + r * krShotValue25 + r * krShotCValue6 + r * krShotCRange; }

int g_3F7278 = -1;      // 0x003F7278
float g_3F727C[5] = { 3.5f, 20.0f, -0.1f, 0.8f, 135.0f }; // 0x003F727C (nothing reads them)

// ONLY-MATCHING: nothing reads this. It takes the address of g_hudCarCount, so that loops read the count again each time.
__declspec(selectany) void *volatile g_linkEscapeFlow[] = { &g_hudCarCount };
struct CFlowMsgSrc;
struct CFlowMsgArg;
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out);      // 0x164C30
#define FLOWREC_INT(r, off)   (*(int *)((char *)(r) + (off)))
#define FLOWREC_BYTE(r, off)  (*(bool *)((char *)(r) + (off)))
// 0x1942F0 is CRaceProgress::RacerAhead (game/racers.h; src/score/score.cpp).

// Aligns the stack frame of its caller (0x166DA0; also needed in 0x164200). Must be a helper.
static __forceinline void FlowAlign16()
{
    CVec4 align16;                      // ONLY-MATCHING: unused
    (void)align16;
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

// 0x166DA0 (and 0x164C80) must call CSphereQueryTree::Query (0x1BF640) through this wrapper.
static __forceinline void FlowTreeQuery(void *tree, const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    ((CSphereQueryTree *)tree)->Query(query, fn, ctx);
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

// The flow camera's path: 50 segments of 0x30 bytes (start position, length at +0x20).
struct CFlowPathNodeV
{
    CVec4 m_pos;                        // +0x00
    char  pad10[0x10];
    float m_len;                        // +0x20 segment length
    char  pad24[0x0C];
};
struct CFlowPathV
{
    CFlowPathNodeV m_nodes[50];
    float          m_totalLen;          // +0x960
    int            m_count;             // +0x964
};

// FUNCTION: 0x00165140
// Projects every live entry's car onto the path: the entry gets the distance along the path of the
// nearest point (m_pathAlong) and the distance to it (m_pathDist, +10 when the car is more than 10 below it);
// *lo/*hi receive the smallest and largest distance along.
void __fastcall FlowProjectCars(int unused, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi)
{
    CONV_STACK(rec);
    CONV_STACK(lo);
    CONV_STACK(hi);
    float minAlong = 3.402823466e+38f;
    float maxAlong = 0.0f;
    for (int i = 0; i < rec->m_numEntries; i++) {
        CFlowEntryV *e = &rec->m_entries[i];
        if (e->m_dead)
            continue;
        CVec4 p;
        p.v = e->m_car->m_xf->m_pos.v;
        float run = 0.0f;
        float bestAlong = 3.402823466e+38f;
        float bestDist = 3.402823466e+38f;
        for (int n = 0; n < path->m_count - 1; n++) {
            const CFlowPathNodeV *seg = &path->m_nodes[n];
            CVec4 d = Vec4Sub(seg[1].m_pos, seg->m_pos);
            CVec4 w = Vec4Sub(p, seg->m_pos);
            d.Normalise();
            float t = ClampF(d.Dot(w), 0.0f, seg->m_len);
            CVec4 proj = d * t;
            CVec4 q = Vec4Sub(w, proj);
            float dist = q.Length();
            if (proj.y - w.y > g_k3A7F34)
                dist += g_k3A7F34;
            if (dist < bestDist) {
                bestDist = dist;
                bestAlong = t + run;
            }
            run += seg->m_len;
        }
        e->m_pathDist = bestDist;
        e->m_pathAlong = bestAlong;
        if (bestAlong < minAlong)
            minAlong = bestAlong;
        if (maxAlong < bestAlong)
            maxAlong = bestAlong;
    }
    *lo = minAlong;
    *hi = maxAlong;
}

#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

// FUNCTION: 0x001653a0
// Advances the record's timer and counts the live entries whose time lies inside [t0, t0 + dt);
// the one closest to the start (or, failing that, with the highest weight) is flagged and reported
// to the breaker state once the timer passes 0.25.
int FlowScanEntries(CB3CrashAnalyser *rec, float t0, float dt)
{
    CFlowRecordV *r = (CFlowRecordV *)rec;
    int count = 0;
    CFlowEntryV *best = 0;
    float bestWeight = 0.0f;
    float timer = g_raceFrameTime + r->m_sinceAward;
    r->m_sinceAward = timer;
    for (int i = 0; i < r->m_numEntries; i++) {
        CFlowEntryV *e = &r->m_entries[i];
        if (!e->m_dead && e->m_pathAlong > t0 && t0 + dt > e->m_pathAlong) {
            if (!e->m_awarded) {
                if (dt * 0.5f + t0 > e->m_pathAlong) {
                    best = e;
                } else if (e->m_pathDist > bestWeight) {
                    bestWeight = e->m_pathDist;
                    best = e;
                }
            }
            count++;
        }
    }
    if (timer > 0.25f && best) {
        BreakerAddHit((CB3CrashScore *)&g_breakerState, (char *)best->m_car);   // 0x17E150 (fxtypes.h)
        best->m_awarded = true;
        r->m_sinceAward = 0.0f;
    }
    return count;
}

// FUNCTION: 0x00165460
void CB3CrashCameraDirector::Init(CB3PlayerCameraManager *flow)
{
    m_magicB = 0x2B9D6F8;
    m_magicA = 0xFD462907;
    if (g_3F7278 == -1)
        g_3F7278 = 0;
    m_context = (char *)flow + 0x250;
    m_flow = flow;
    m_record = &g_flowRecords[flow->m_index];
    m_540 = (char *)flow + 0x540;
    m_impactShot = 0;
    m_flowIndex = flow->m_index;
    m_active = false;
}

// FUNCTION: 0x001654c0
bool CB3CrashCameraDirector::Start(bool b)
{
    m_numShots = 0;
    m_shotState = 0;
    m_insideVehicle = false;
    m_elapsed = 0.0f;
    m_timeLeft = 0.0f;
    m_replay = b;
    m_active = true;
    return true;
}

// Camera control block filled by CCamCtl::Select: the shot's matrix first.
struct CFlowShotCtl
{
    CMatrix m_look;
};
// 0x159E80: sets up a flow camera shot.
void __fastcall FlowShotSetup(int one, const CVec4 *pos, float fov, CMatrix *out, int six, CB3ChildBody *e,
                              float a, float b, float c, float d, CFlowShotCtl *ctl, CMatrix *look,
                              int x74, int idx, bool one1, bool one2);

// FUNCTION: 0x001654f0
// Frames the entry's car for the flow camera: selects the shot, normalises its look matrix and
// hands both to the shot setup. Must be a free function with the entry last, and must use the pointer `pc`.
void __stdcall FlowStartShot(CB3CrashCameraDirector *part, CMatrix *out, CB3ChildBody *entry)
{
    CONV_STACK(part);
    CONV_STACK(out);
    CVec4 pos;
    CFlowShotCtl ctl;
    CFlowShotCtl *pc = &ctl;
    ((CCamCtl *)pc)->Select((CShotSubject *)entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    // part->m_context -> +0x40 -> +0x74: the aspect ratio of the player's view, passed on as its bits.
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    FlowShotSetup(1, &CVec4(entry->node.m_sphere.v), 180.0f, out, 6, entry, krShotAEyeDistance, krShotAEyeRange, krShotAFov, krShotARoll, pc, &look, x74, part->m_flowIndex, 1, 1);
}

// The snapshot's fields that the shot setup reads (the shared header only declares it as raw bytes).
struct __declspec(align(16)) CFlowSnapshotView
{
    char         pad00[0x84];
    CB3ChildBody  *m_target;                  // +0x84
    char         pad88[0x90 - 0x88];
    CVec4        m_pos;                 // +0x90
    char         padA0[0xB0 - 0xA0];
    float        m_fov;                 // +0xB0
    char         padB4[0xC8 - 0xB4];
    int          m_c8;                  // +0xC8
};

// ClampF writing its result straight into the caller's variable. 0x1655A0 must use it instead of ClampF.
#if defined(_M_IX86)
#define ClampInto(r, x, lo, hi)                 \
    {                                           \
        float clamp_lo = (lo), clamp_x = (x);   \
        __asm movss xmm0, clamp_x               \
        __asm maxss xmm0, clamp_lo              \
        __asm minss xmm0, hi                    \
        __asm movss r, xmm0                     \
    }
#else
#define ClampInto(r, x, lo, hi) ((r) = ClampF((x), (lo), (hi)))
#endif

// GetRigImpact must call CCamRig::Start through this wrapper.
static __forceinline void RigStart(CCamRig *rig, int mode, CRigOwner *owner, const CVec4 *pos, int a, float f,
                                   int b, int c, bool flag)
{
    rig->Start(mode, owner, pos, a, f, b, c, flag);
}

// FUNCTION: 0x001655a0
// Restarts the camera rig in the next of the four shot modes: the
// owner's speed-scaled range (clamped to 8..30) shapes the offset z of modes 0 and 2/3, and the mode advances.
void CB3CrashCameraDirector::GetRigImpact(CCamRig *rig, CRigOwner *owner)
{
    CONV_STACK(rig);
    CONV_STACK(owner);
    CVec4 pos;
    char *ownerCtx = *(char **)((char *)owner + 0x40);
    float hi = g_k3A7964;
    float fov;
    ClampInto(fov, *(float *)(ownerCtx + 0xBC) * *(float *)((char *)owner + 0x54) * 1.5f, krShotSmallestFov, hi);   // must not be ClampF
    switch (m_impactShot) {
    case 0:
        pos.x = 11.0f;
        pos.y = 5.2f;
        pos.z = fov * 0.25f;
        fov = krShotAFov;
        break;
    case 1:
        pos.x = krShotAEyeRange;
        pos.y = 5.5f;
        pos.z = -8.0f;
        fov = 45.0f;
        break;
    case 2:
        pos.x = -11.0f;
        pos.y = 5.2f;
        pos.z = fov;
        fov = krShotAFov;
        break;
    case 3:
        pos.x = krShotAEyeRange;
        pos.y = 5.5f;
        pos.z = fov;
        fov = 45.0f;
        break;
    }
    m_impactShot = (m_impactShot + 1) % 4;
    CFlowKeyLive *live = (*(CFlowKeyCar **)((char *)owner + 0x40))->m_live;
    bool ok = IsAboveGround((CKeyCtx *)&live->m_ctx);
    RigStart(rig, 4, owner, &pos, 2, fov, *(int *)(*(char **)((char *)m_context + 0x40) + 0x74), m_flowIndex, ok);
}

static __forceinline int PickShot(CB3CrashCameraDirector *part, CB3ClusterRig *snap, void *ctl, CB3ChildBody *e, int a, bool b)
{
    return part->GetMostInterestingRigRotate(snap, ctl, e, a, b);
}

// FUNCTION: 0x00165750
// Frames the entry's car for the replay camera.
void CB3ClusterRig::Build(CB3CrashCameraDirector *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    CB3ChildBody *entry = (CB3ChildBody *)leaf;
    CFlowSnapshotView *snap = (CFlowSnapshotView *)this;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select((CShotSubject *)entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    {
        int ok;
        PickShot(part, this, &ok, entry, 0, true);
    }
    CFlowKeyLive *live = ((CFlowKeyCar *)entry->m_car)->m_live;
    bool r = part->IsAboveGround((CKeyCtx *)&live->m_ctx);
    int idx = part->m_flowIndex;
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    FlowShotSetup(2, &CVec4(snap->m_pos.v), snap->m_fov, (CMatrix *)this, 4, snap->m_target, 5.5f, krShotBEyeRange, 75.0f, krShotBRoll, &ctl, &look,
                  x74, idx, r, 0);
}

// FUNCTION: 0x00165840
// Like Build, but starts the camera (mode 0, flag clear) and marks the snapshot as state 2.
void CB3ClusterRig::Build2(CB3CrashCameraDirector *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    CB3ChildBody *entry = (CB3ChildBody *)leaf;
    CFlowSnapshotView *snap = (CFlowSnapshotView *)this;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select((CShotSubject *)entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    {
        int ok;
        PickShot(part, this, &ok, entry, 0, false);
    }
    CFlowKeyLive *live = ((CFlowKeyCar *)entry->m_car)->m_live;
    bool r = part->IsAboveGround((CKeyCtx *)&live->m_ctx);
    int idx = part->m_flowIndex;
    int x74 = *(int *)(*(char **)((char *)part->m_context + 0x40) + 0x74);
    FlowShotSetup(0, &CVec4(snap->m_pos.v), snap->m_fov, (CMatrix *)this, 4, snap->m_target, 5.5f, krShotBEyeRange, 75.0f, krShotBRoll, &ctl, &look,
                  x74, idx, r, 0);
    snap->m_c8 = 2;
}

// FUNCTION: 0x00165940
// The camera's step for this frame. Its caller is 0x167F50.
void CB3CrashCameraDirector::Update(float dt)
{
    if (g_game.IsCrashMode()) {
        if (m_replay)
            UpdateReplay(dt);
        else
            UpdateCrashMode(dt);
    } else {
        UpdateCrash(dt);
    }
}

// CFlowTimer::Start (0x15D090, camera/blendcamera.cpp), expanded in 0x165FA0 and 0x1662A0: starts a blend from one
// camera to another.
static __forceinline void FlowTimerStart(CFlowTimer *t, int mode, int i170, float f168, int i174, int i180)
{
    t->curve = i180;
    t->fromState = i170;
    t->toState = i174;
    t->mode = mode;
    t->duration = f168;
    switch (mode) {
    case 0:
        t->startTime = *(float *)(t->owner + 0xC28);
        break;
    case 1:
        t->startTime = *(float *)(t->owner + 0xC2C);
        break;
    case 2:
        t->startTime = 0.0f;
        t->ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *o = (CB3PlayerCameraManager *)t->owner;
    o->m_flags &= ~(1ui64 << i170);
    o = (CB3PlayerCameraManager *)t->owner;
    if (o->m_live)
        o->m_states[10]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_FLAG_400;
}

// The route the followed car's driver is on (driver+0x18C4 -> +4): 10-byte nodes, a count and a loop flag.
struct CFlowRoute
{
    char           pad00[8];
    unsigned char *nodes;               // +0x08 10 bytes each; byte 3 & 7 is the node type
    unsigned short count;               // +0x0C
    bool           loops;               // +0x0E
};

// Looks `ahead` route nodes on from `idx` for a type-5 node (stops at the end of an open route).
static __forceinline bool FlowRouteHasType5(CFlowRoute *r, unsigned short idx, unsigned short ahead)
{
    do {
        ahead--;
        if ((r->nodes[idx * 10 + 3] & 7) == 5)
            return true;
        idx++;
        if (idx >= r->count) {
            if (!r->loops)
                return false;
            idx = 0;
        }
    } while (ahead != 0);
    return false;
}

typedef int (__fastcall *PFN_FlowSessionInt)(void *);         // the argument is the object
static __forceinline int FlowSessionInt(void *obj, int offset)
{
    return (*(PFN_FlowSessionInt *)(*(char **)obj + offset))(obj);
}

// FlowTimerStart for a timer whose +0x170 (the sub-state being left) the caller has already set.
static __forceinline void FlowTimerRestart(CFlowTimer *t, int mode, float f168, int i174, int i180)
{
    t->curve = i180;
    t->toState = i174;
    t->mode = mode;
    t->duration = f168;
    switch (mode) {
    case 0:
        t->startTime = *(float *)(t->owner + 0xC28);
        break;
    case 1:
        t->startTime = *(float *)(t->owner + 0xC2C);
        break;
    case 2:
        t->startTime = 0.0f;
        t->ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *o = (CB3PlayerCameraManager *)t->owner;
    o->m_flags &= ~(1ui64 << t->fromState);
    o = (CB3PlayerCameraManager *)t->owner;
    if (o->m_live)
        o->m_states[10]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_FLAG_400;
}

struct CFlowObj60
{
    char pad00[4];
    unsigned short m_04;                // +0x04
};
struct CFlowCbObj
{
    char pad00[0x60];
    CFlowObj60 *m_60;                   // +0x60
};
bool FlowKindCallback(CFlowCbObj *obj, bool *out);

// FUNCTION: 0x001659a0 ?UpdateCrashMode@CB3CrashCameraDirector@@QAEXM@Z
// The cuts of the replay's camera: notes in g_game which states the player saw, then (first frame) starts the entry's
// shot, or (the shot's time is over) re-aims at the fastest car or at the heaviest group, or (the player's own wreck
// steers or explodes) builds a quick cut. The new shot is checked against the world with a segment cast and installed
// with a timer blend. The early exits must not all jump to `done`.
void CB3CrashCameraDirector::UpdateCrashMode(float dt)
{
    CONV_STACK(dt);
    CB3ChildBody *best;
    bool flag = true;
    void *mode = *(void **)((char *)g_session + 0x1B8);
    if (g_onlineStage) {
        if (FlowSessionInt(mode, 0x94) != 3) {
            flag = false;
            goto noted;
        }
    } else if ((void *)g_session == (void *)&g_game.crashSetup2P) {
        flag = false;
        goto noted;
    }
    // The same block for both sub-states; must be written out twice.
    if (m_shotState == 3) {
        if (m_flow->m_flags & PLAYERFLOW_FLAG_400) {
            float p = m_flow->m_timer.Progress();
            if (p > g_k3A69B4 && g_k3A5600 > p)
                g_game.stopWorldRequest = true;
            else
                g_game.runWorldRequest = true;
        }
    } else if (m_shotState == 2) {
        if (m_flow->m_flags & PLAYERFLOW_FLAG_400) {
            float p = m_flow->m_timer.Progress();
            if (p > g_k3A69B4 && g_k3A5600 > p)
                g_game.stopWorldRequest = true;
            else
                g_game.runWorldRequest = true;
        }
    }
noted:
    if (!(g_game.worldRunning && *(bool *)&g_app) && !(m_flow->m_flags & PLAYERFLOW_FLAG_400))
        g_game.runWorldRequest = true;
    CB3CrashAnalyser *rec = m_record;
    char *car = (char *)rec->m_entries[rec->m_cur].m_car;
    float f = 0.0f;
    bool built = false;
    float left = m_timeLeft;
    m_timeLeft = left - dt;
    CB3ClusterRig snap;
    if (m_elapsed == 0.0f) {
        FlowStartShot(this, (CMatrix *)&snap, &rec->m_entries[rec->m_cur]);
        m_timeLeft = 2.5f;
        m_shotState = 1;
        f = 0.5f;
    } else if (!(*(bool *)(car + 0x4AC6) || *(float *)(car + 0x3A74) > 0.0f)) {
        if (!(0.0f >= m_timeLeft)) {
            m_elapsed = dt + m_elapsed;
            return;
        }
        best = FlowFastestEntry(rec);
        if (best) {
            GetRigImpact((CCamRig *)&snap, (CRigOwner *)best);
            float c = ClampF(*(float *)((char *)best + 0x54) * 1.5f, 0.75f, 1.5f);
            m_timeLeft = c;
            m_shotState = 3;
            float k = flag ? 1.0f : 0.3f;
            f = k;
            m_timeLeft = m_timeLeft + k;
        } else {
            if (!(m_elapsed > g_k3A7F34) || m_shotState == 4) {
                m_elapsed = dt + m_elapsed;
                return;
            }
            CFlowNode *n = rec->LargestCluster();
            if (!n)
                goto done;
            snap.Build(this, rec->BestLeaf(n));
            m_timeLeft = 5.0f;
            f = 1.0f;
            m_shotState = 4;
        }
    } else {
        if (m_shotState != 2) {
            if (m_shotState != 1) {
                snap.Build2(this, (CFlowLeaf *)&rec->m_entries[rec->m_cur]);
                built = true;
                f = 0.5f;
            }
            m_timeLeft = 0.5f;
            m_shotState = 2;
        }
        m_timeLeft = 0.5f;
        if (!built)
            goto done;
    }
    {
        int stream = m_flowIndex;
        CVec4 seg[2];
        seg[0] = *(CVec4 *)((char *)m_flow + 0x280);
        seg[1] = *(CVec4 *)(snap.data + 0x70);
        int slot = WorldSectionAt(&g_worldStreams[stream], &seg[0]);
        bool hit = false;
        SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
        if (block) {
            ((CShotTree *)block->m_A0)->Cast(seg, (bool (*)(CShotPick *, float *))FlowKindCallback, (float *)&hit);
            if (hit) {
                m_flow->m_cutThisFrame = true;
                FlowSnapCopy((char *)m_540 + 0x10, &snap);
                goto shot;
            }
        }
        if (m_numShots == 0) {
            FlowSnapCopy((char *)m_540 + 0x10, &snap);
            CB3PlayerCameraManager *flow = m_flow;
            flow->m_timer.fromState = flow->m_curState;
            FlowTimerRestart(&flow->m_timer, 1, f, 6, 0);
        } else {
            FlowSnapCopy((char *)m_flow + 0x740, (CB3ClusterRig *)((char *)m_540 + 0x10));
            m_flow->m_flags = 0x80;
            FlowSnapCopy((char *)m_540 + 0x10, &snap);
            FlowTimerStart(&m_flow->m_timer, 1, 7, f, 6, 1);
        }
    }
shot:
    m_numShots = m_numShots + 1;
done:
    m_elapsed = dt + m_elapsed;
}

// FUNCTION: 0x00165ef0
// Callback: flags *out unless the object is one of the excluded kinds.
bool FlowKindCallback(CFlowCbObj *obj, bool *out)
{
    CFlowObj60 *c0 = obj->m_60;
    unsigned kind = c0->m_04 & 0xFF;
    if (kind != 0x22) {
        if (kind == 0x23 || kind == 0x24 || (kind == 0x20)) {
            return true;
        }
    } else {
        return true;
    }
    if (!(c0->m_04 & 0xC00)) {
        *out = true;
    }
    return true;
}

// FUNCTION: 0x00165f30
// Replay flow: when the clock is at zero, picks the heaviest leaf and switches the flow to
// sub-state 6.
void CB3CrashCameraDirector::UpdateReplay(float dt)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING: Update (0x165940) needs it
    if (m_elapsed == 0.0f) {
        CFlowNode *n = m_record->LargestCluster();
        if (n) {
            CFlowLeaf *leaf = m_record->BestLeaf(n);
            CB3ClusterRig snap;
            CB3ClusterRig *shot = &snap;        // must go through a pointer
            shot->Build(this, leaf);
            FlowSnapCopy((char *)m_540 + 0x10, shot);
            m_flow->SetActiveBehaviour(6);
        }
    }
    m_elapsed = dt + m_elapsed;
}

// FUNCTION: 0x00165fa0
// The live camera (not in a replay). On the first frame it frames the record's
// current entry (sub-state 6); later, once the clock has run out, a check of the camera may switch to 6
// again. When the followed car is off the camera's key track (or the camera says so) it switches to the
// hold state 5 for 1.5 s; in state 5, when the car's route reaches a type-5 node, it starts the flow's
// timer blend (mode 1, 1 s) from the current pose into a pose 5 units wider and enters sub-state 10.
void CB3CrashCameraDirector::UpdateCrash(float dt)
{
    if (m_elapsed == 0.0f) {
        CB3ClusterRig snap;
        int ctl;
        PickShot(this, &snap, &ctl, &m_record->m_entries[m_record->m_cur], 0, false);
        snap.FinishShot(this);
        m_shotState = 6;
        m_timeLeft = 0.0f;
        FlowSnapCopy((char *)m_540 + 0x10, &snap);
        m_flow->SetActiveBehaviour(6);
    } else if (m_timeLeft <= 0.0f && FindInterpRig(m_540)) {
        m_shotState = 6;
    }
    const CVec4 &pos = *(const CVec4 *)((char *)m_context + 0x30);
    int slot = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_slot;
    if (IsCameraInVehicle(pos, slot))
        m_insideVehicle = true;
    if (m_shotState != 5) {
        if (!(m_flow->m_flags & PLAYERFLOW_FLAG_400) &&
            (*((bool *)m_540 + 0x1E0) || !IsPlaceOnRoad((CKeyCtx *)((char *)m_context + 0x30)))) {
            *(int *)((char *)m_540 + 0xDC) = 3;
            *(int *)((char *)m_540 + 0xD8) = 1;
            m_shotState = 5;
            m_timeLeft = 1.5f;
            *((bool *)this + 0x32) = false;
        }
        if (m_shotState != 5)
            goto done;
    }
    if (!*((bool *)this + 0x32)) {
        char *driver = (char *)m_record->m_entries[m_record->m_cur].m_car->m_driver;
        if (FlowRouteHasType5(*(CFlowRoute **)(*(char **)(driver + 0x18C4) + 4), *(unsigned short *)(driver + 0x18C8), 1)) {
            CB3ClusterRig snap;
            FlowSnapCopy(&snap, (CB3ClusterRig *)((char *)m_540 + 0x10));
            *(float *)(snap.data + 0x74) = 5.0f - *(float *)((char *)m_540 + 0xB4) + *(float *)(snap.data + 0x74);
            FlowSnapCopy((char *)m_flow + 0x740, (CB3ClusterRig *)((char *)m_540 + 0x10));
            FlowSnapCopy((char *)m_540 + 0x10, &snap);
            m_flow->m_flags = 0x80;
            FlowTimerStart(&m_flow->m_timer, 1, 7, 1.0f, 6, 0);
            m_timeLeft = 1.5f;
            *((bool *)this + 0x32) = true;
        }
    }
done:
    m_timeLeft = m_timeLeft - dt;
    m_elapsed = dt + m_elapsed;
}

#define FLOWSNAP_F(s, off) (*(float *)((s)->data + (off)))

// The flow owner's shot (the owner is CB3CrashCameraDirector::m_context) as the frustum set-up reads it.
struct CFlowTangent
{
    float m_tan;                        // tangent of a half view angle
};
struct CFlowKeyWindow
{
    char  pad00[0x68];
    CVec2 m_half;                       // +0x68 tangents of the half view angles
};
struct CFlowShotView
{
    char            pad00[0x58];
    CFlowKeyWindow *m_window;           // +0x58
    char            pad5C[0x74 - 0x5C];
    float           m_aspect;           // +0x74
    char            pad78[0x84 - 0x78];
    float           m_near;             // +0x84
    float           m_far;              // +0x88
};
struct CFlowOwner
{
    char           pad00[0x40];
    CFlowShotView *m_shot;              // +0x40
};

// ShotWeight's sphere-tree path (b false) as the game inlines it into 0x1664E0 (a true) and 0x1662A0
// (a false); the out-of-line 0x166DA0 is only called from 0x166790.
// The owner must be read again into a local after the branch, and the window's horizontal tangent must be copied as a
// struct.
static __forceinline float FlowSnapWeight(CB3CrashCameraDirector *part, CB3ClusterRig *snap, bool a)
{
    CVec2 offset(0.0f, 0.0f);
    CFrustumPlanes planes;
    CVec2 window;
    float x, y;
    if (a) {
        float half = FLOWSNAP_F(snap, 0xB8) * 0.5f;
        float rad = half * g_k3A1248;
        x = Tan(rad);
        window.x = x;
        y = x / ((const CFlowOwner *)part->m_context)->m_shot->m_aspect;
    } else {
        const CVec2 &half = ((const CFlowOwner *)part->m_context)->m_shot->m_window->m_half;
        *(CFlowTangent *)&window.x = *(const CFlowTangent *)&half.x;
        y = half.y;
    }
    window.y = y * krFlowWindowShare;
    const CFlowOwner *owner = (const CFlowOwner *)part->m_context;
    BuildFrustumPlanes(&planes, *(CMatrix *)(snap->data + 0x40), window, offset, owner->m_shot->m_near, owner->m_shot->m_far);
    return part->m_record->GetFrustumInterest((const CVec4 *)&planes, snap->data + 0x70);
}

// PickShot for another candidate. Must read the current entry (+0x94 of the camera block) itself.
static __forceinline int PickOtherShot(CB3CrashCameraDirector *part, CB3ClusterRig *snap, float *ctl, void *p)
{
    return part->GetMostInterestingRigRotate(snap, ctl, *(CB3ChildBody **)((char *)p + 0x94), 1, false);
}

// FUNCTION: 0x001662a0 ?FindInterpRig@CB3CrashCameraDirector@@QAE_NPAX@Z
// Re-frame test once the part's clock has run out (p = the part's camera block): scores the current shot, builds the best other candidate and switches to it when it scores
// more than 1.25x better or the current one is no longer usable (the camera asks for it, or in sub-state
// 6 the car left its key track). A first-choice candidate with no blend pending is taken outright;
// otherwise the flow blends to it over 0.75 s (timer mode 1, sub-state 10).
bool CB3CrashCameraDirector::FindInterpRig(void *p)
{
    CONV_STACK(p);
    CB3ClusterRig *cur = (CB3ClusterRig *)((char *)p + 0x10);
    float now = FlowSnapWeight(this, cur, false);
    CB3ClusterRig snap;
    FlowSnapCopy(&snap, cur);
    float score;
    int r = PickOtherShot(this, &snap, &score, p);
    if (!r)
        return false;
    float weight = snap.FinishShot(this);
    bool asked = *((bool *)p + 0x1E0);
    score = weight;
    bool force = asked ||
                 (m_shotState == 6 && (!IsPlaceOnRoad((CKeyCtx *)((char *)m_context + 0x30)) || IsPointInsideVehicle((char *)p + 0x80)));
    if (!(score > now * krFlowBetterScore) && !force)
        return false;
    if (r == 1 && *(int *)((char *)p + 0xDC) == 0) {
        FlowSnapCopy((char *)p + 0xF0, &snap);
        *((bool *)p + 0x1E1) = true;
        m_timeLeft = 0.0f;
        return true;
    }
    m_timeLeft = 1.5f;
    FlowSnapCopy((char *)m_flow + 0x740, cur);
    FlowSnapCopy(cur, &snap);
    FlowTimerStart(&m_flow->m_timer, 1, 7, 0.75f, 6, 1);
    return true;
}
#define FLOWPART_CTX(p) (*(char **)((char *)(p)->m_context + 0x40))

// Whether `pos` has left the key track of the record's current car. The slot must go through an int local.
static __forceinline bool FlowOffTrack(CB3CrashCameraDirector *part, const CVec4 &pos)
{
    int slot = part->m_record->m_entries[part->m_record->m_cur].m_car->m_driver->m_slot;
    return IsCameraInVehicle(pos, slot);
}

// FUNCTION: 0x001664e0
// Final setup of the chosen shot: re-runs the shot setup
// in mode 3 from the snapshot's own pose and distances (the near distance widens from 1.5 to 4.5 once the
// part has seen the car leave its key track) and returns the flow weight inside the resulting frustum.
float CB3ClusterRig::FinishShot(CB3CrashCameraDirector *part)
{
    CONV_STACK(part);
    CFlowSnapshotView *snap = (CFlowSnapshotView *)this;
    CMatrix look;
    look = *(const CMatrix *)this;
    NormaliseLook(&look);
    float dist;
    if (part->m_insideVehicle || FlowOffTrack(part, *(const CVec4 *)(data + 0x70))) {
        dist = krShotCDistance;
        part->m_insideVehicle = true;
    } else {
        dist = 1.5f;
    }
    CFlowKeyLive *live = ((CFlowKeyCar *)snap->m_target->m_car)->m_live;
    bool ok = part->IsAboveGround((CKeyCtx *)&live->m_ctx);
    CVec4 pos;
    pos.v = snap->m_pos.v;
    FlowShotSetup(0, &pos, snap->m_fov, (CMatrix *)this, 3, snap->m_target, dist, FLOWSNAP_F(this, 0x9C),
                  FLOWSNAP_F(this, 0xB8), FLOWSNAP_F(this, 0xBC), (CFlowShotCtl *)this, &look,
                  *(int *)(FLOWPART_CTX(part) + 0x74), part->m_flowIndex, ok, 0);
    return FlowSnapWeight(part, this, true);
}

// FUNCTION: 0x001666a0
// Picks the distance triple for the part's state (close-ups while the flow is in an early state or
// the replay is showing, wide otherwise) and forwards to GetBestFitRigRotate. Must be called through PickShot.
int CB3CrashCameraDirector::GetMostInterestingRigRotate(CB3ClusterRig *snap, void *ctl, CB3ChildBody *e, int a, bool b)
{
    CONV_STACK(snap);
    CONV_STACK(ctl);
    CONV_STACK(e);
    CONV_STACK(a);
    CONV_STACK(b);
    float f1, f2, f3;
    int state = FLOWREC_INT(m_record, 0x1038);
    if (m_insideVehicle || state > 5) {
        f1 = krShotCDistance;
        f2 = 14.0f;
        f3 = 45.0f;
    } else {
        bool wide = true;
        if (state < 3 && (g_game.IsCrashMode() || !FLOWREC_BYTE(m_record, 0x1048)))
            wide = false;
        if (wide) {
            f1 = 2.5f;
            f2 = 8.0f;
            f3 = 60.0f;
        } else {
            f1 = 1.5f;
            f2 = 6.0f;
            f3 = 60.0f;
        }
    }
    return GetBestFitRigRotate(e, snap, ctl, f1, f2, f3, a, b);
}

struct CFlowKeyRow
{
    char          pad00[3];
    unsigned char m_03;                 // +0x03
    char          pad04[6];
};
struct CFlowKeyTable
{
    char         pad00[8];
    CFlowKeyRow *m_rows;                // +0x08
};
struct CFlowKeyInfo
{
    char           pad00[4];
    CFlowKeyTable *m_table;             // +0x04
};

// FUNCTION: 0x00166790
// Builds 16 candidate shots of the entry's car, 22.5 degrees apart from 0 (or, with `keep`, 360/17
// degrees apart starting one step past the current shot's angle +0xB0), marks the ones whose key point is
// not a type-5 key, scores those (ShotWeight; doubled near 180 degrees while the record's +0x1048 is
// set) visiting them 0..8 then 15 down, and applies one to `snap`: the best; with `keep` the best of
// those before the first unusable one if that scores at least as well; when every candidate is usable
// (and the mode is not a 6/3/4/5 one and +0x1048 is clear) a random one. *out = the score;
// returns 0 (none usable), 1 or 2.
int CB3CrashCameraDirector::GetBestFitRigRotate(CB3ChildBody *e, CB3ClusterRig *snap, void *out, float f1, float f2, float f3,
                                int keep, bool b)
{
    CONV_STACK(snap);
    CONV_STACK(out);
    CONV_STACK(f1);
    CONV_STACK(f2);
    CONV_STACK(f3);
    CONV_STACK(keep);
    CONV_STACK(b);
    float angle, step;
    CFlowShotCtl ctl;
    if ((char)keep) {
        ctl.m_look = *(const CMatrix *)snap;
        step = 360.0f / 17.0f;
        angle = *(float *)(snap->data + 0xB0) + step;
    } else {
        ((CCamCtl *)&ctl)->Select((CShotSubject *)e->m_car);
        angle = 0.0f;
        step = 22.5f;
    }
    CMatrix look;
    look = ctl.m_look;
    NormaliseLook(&look);
    bool noneOk = true;
    bool allOk = true;
    bool ok[16];
    CB3ClusterRig cand[16];
    int i;                              // must be one counter for both loops
    for (i = 0; i < 16; i++) {
        CB3ClusterRig *cs = &cand[i];
        CVec4 pos;
        pos.v = e->node.m_sphere.v;     // must copy the .v member
        FlowShotSetup(0, &pos, angle, (CMatrix *)cs, 4, e, f1, f2, f3, 0.0f, &ctl, &look,
                      *(int *)(*(char **)((char *)m_context + 0x40) + 0x74), m_flowIndex, 1, 1);
        CFlowDriver *d = m_record->m_entries[m_record->m_cur].m_car->m_driver;
        unsigned short idx = d->m_18C8;
        bool good = (7 & ((CFlowKeyInfo *)KeyLookup(idx, d->m_18C4, &idx, (CKeyCtx *)(cs->data + 0x70)))
                             ->m_table->m_rows[idx].m_03) != 5;
        ok[i] = good;
        if (good)
            noneOk = false;
        else
            allOk = false;
        angle += step;
    }
    float best = 0.0f;
    float second = 0.0f;
    int bestIdx = 0;
    int secondIdx = 0;
    int j = 0;
    bool sawBad = false;
    for (i = 0; i < 16; i++) {
        if (ok[j]) {
            float s = ShotWeight(true, &cand[j], b);
            if (FLOWREC_BYTE(m_record, 0x1048) && Abs(180.0f - *(float *)(cand[j].data + 0xB0)) <= g_k3A795C)
                s *= 2.0f;
            if (s > best) {
                bestIdx = j;
                best = s;
            }
            if (!sawBad && s > second) {
                secondIdx = j;
                second = s;
            }
        } else {
            sawBad = true;
        }
        if (i == 8) {
            j = 16;
            sawBad = false;
        }
        if (i >= 8)
            j--;
        else
            j++;
    }
    if (noneOk) {
        FlowSnapCopy(snap, &cand[bestIdx]);
        *(float *)out = best;
        return 0;
    }
    if ((char)keep) {
        if (best > second) {
            FlowSnapCopy(snap, &cand[bestIdx]);
            *(float *)out = best;
            return 2;
        }
        FlowSnapCopy(snap, &cand[secondIdx]);
        *(float *)out = second;
        return 1;
    }
    if (allOk) {
        CLink *cur = g_game.current;
        CB3StageLogic *mode;
        if ((cur == 0 || (mode = cur->mode) == 0 ||
             (mode->GetOfflineGameModeType() != 6 && mode->GetOnlineGameModeType() != 3 && mode->GetOnlineGameModeType() != 4 && mode->GetOnlineGameModeType() != 5)) &&
            !FLOWREC_BYTE(m_record, 0x1048)) {
            m_magicA = (m_magicA << 16) + ((int)m_magicA >> 16);
            m_magicA += m_magicB;
            m_magicB += m_magicA;
            FlowSnapCopy(snap, &cand[m_magicA & 15]);
            *(float *)out = best;
            return 1;
        }
        FlowSnapCopy(snap, &cand[bestIdx]);
        *(float *)out = best;
        return 1;
    }
    FlowSnapCopy(snap, &cand[bestIdx]);
    *(float *)out = best;
    return 2;
}

// FUNCTION: 0x00166c30
// Whether the place at `ctx`, looked up from the road node the record's current car is on, is not a type-5 node.
bool CB3CrashCameraDirector::IsPlaceOnRoad(CKeyCtx *ctx)
{
    unsigned short idx = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_18C8;
    return (7 & ((CFlowKeyInfo *)KeyLookup(idx, m_record->m_entries[m_record->m_cur].m_car->m_driver->m_18C4, &idx, ctx))->m_table->m_rows[idx].m_03) != 5 ? true : false;
}

// Views for 0x166C90: the key table behind a KeyLookup handle also carries the point indices (+0x00)
// and one 10-byte row per key (+0x08) whose bytes +4/+5 are 0xFF while the key is unused.
struct CFlowKeyRow2
{
    char          pad00[4];
    unsigned char m_04;                 // +0x04
    unsigned char m_05;                 // +0x05
    char          pad06[4];
};
struct CFlowKeyTable2
{
    unsigned short *m_idx;              // +0x00
    int             pad04;
    CFlowKeyRow2   *m_rows;             // +0x08
};
struct CFlowKeyInfo2
{
    char            pad00[4];
    CFlowKeyTable2 *m_table;            // +0x04
};
struct CKeyCtxY
{
    char  pad00[4];
    float m_y;                          // +0x04
};

// The point of key `idx`, blended by t towards the next key's (BlendKeys 0x163440, written out). Must be __forceinline;
// the point table must be read again for each point and the first point stored through a reference.
static __forceinline CVec4 FlowBlendKeys(float t, unsigned short idx, CFlowKeyTable2 *table, int base)
{
    unsigned ia = ((const CKeyPair *)table->m_idx)[idx].k[base], ib = ((const CKeyPair *)table->m_idx)[idx + 1].k[base];
    CVec4 v[2];
    __m128 &first = v[0].v;
    first = ((const CVec4 *)g_pickupState[4])[ia].v;
    v[1] = ((const CVec4 *)g_pickupState[4])[ib];
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

static __forceinline bool FlowAboveKey(unsigned short idx, CKeyCtx *ctx, CFlowKeyTable2 *table)
{
    bool ok = true;
    const CVec4 &p = FlowBlendKeys(0.0f, idx, table, 1);
    if (g_k3879E4 > ((CKeyCtxY *)ctx)->m_y - p.y)
        ok = false;
    return ok;
}

// FUNCTION: 0x00166c90
// True while the place at `ctx` is no lower than g_k3879E4 (-3) below the second road point of the key it is on; false
// for keys that are unused.
bool CB3CrashCameraDirector::IsAboveGround(CKeyCtx *ctx)
{
    CFlowDriver *d;
    d = m_record->m_entries[m_record->m_cur].m_car->m_driver;
    unsigned short idx = d->m_18C8;
    CFlowKeyInfo2 *info = (CFlowKeyInfo2 *)KeyLookup(idx, d->m_18C4, &idx, ctx);
    CFlowKeyTable2 *table = info->m_table;
    // MATCH_VOLATILE: must be read once, here.
    unsigned short key = *(MATCH_VOLATILE unsigned short *)&idx;
    if (table->m_rows[key].m_04 == 0xFF || table->m_rows[key].m_05 == 0xFF)
        return false;
    return FlowAboveKey(key, ctx, table);
}

// FUNCTION: 0x00166d60
// Whether the place at `p` has left the key track of the record's current car.
bool CB3CrashCameraDirector::IsPointInsideVehicle(void *p)
{
    int c = m_record->m_entries[m_record->m_cur].m_car->m_driver->m_slot;
    return IsCameraInVehicle(*(const CVec4 *)p, c);
}

struct __declspec(align(16)) AlignedPlanes
{
    CFrustumPlanes m_p;
};

// FUNCTION: 0x00166da0
// Builds the view frustum for a snapshot (field of view from +0xB8, or the key's own window when `a`
// is false) and returns the flow weight of the entries inside it: through the step callback when
// `b`, else through the sphere-tree query.
float CB3CrashCameraDirector::ShotWeight(bool a, CB3ClusterRig *snap, bool b)
{
    CONV_STACK(b);
    CB3CrashCameraDirector *part = this;
    CVec2 offset(0.0f, 0.0f);           // no shift off the view axis
    CVec2 window;                       // half extents: tan(fov / 2), and that over the aspect ratio
    FlowAlign16();
    CFrustumPlanes planes;
    float y;
    if (a) {
        float half = *(float *)(snap->data + 0xB8) * 0.5f;
        float rad = half * g_k3A1248;
        window.x = Tan(rad);
        y = window.x / *(float *)(FLOWPART_CTX(part) + 0x74);
    } else {
        char *m = *(char **)(FLOWPART_CTX(part) + 0x58);
        CVec2 *p = (CVec2 *)(m + 0x68);
        window.x = p->x;
        y = p->y;
    }
    window.y = y * krFlowWindowShare;
    BuildFrustumPlanes(&planes, *(CMatrix *)(snap->data + 0x40), window, offset, *(float *)(FLOWPART_CTX(part) + 0x84),
                       *(float *)(FLOWPART_CTX(part) + 0x88));
    if (b) {
        float acc = 0.0f;
        FlowTreeQuery(part->m_record, (const CVec4 *)&planes, (SphereQueryFn)FlowStepCallback, &acc);
        return acc;
    }
    return part->m_record->GetFrustumInterest((const CVec4 *)&planes, snap->data + 0x70);
}

// ==== data this file owns ====
#include "core/startvalue.h"
// ==== end of data ====
