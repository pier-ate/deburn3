// The camera that shows a player's crash: it picks a crashed car, tries shots around it, weighs each by the cars it can
// see, and cuts or blends to the best (0x165140-0x166EB0). Also the still view behind the tally of a crash event.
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
#include "cg1/viewcamera.h"             // SFlowPose::m_view
#include "vehicle/carentity.h"
#include "ai/airoad.h"
#include "vehicle/surfacetypes.h"
#include <math.h>

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krFlowWindowShare  = 0.75f;
const float krShotAEyeHeight = 3.5f;
const float krShotAEyeRange    = 7.0f;
const float krShotBEyeRange    = 14.0f;
const float krFlowFull         = 1.0f;
const float krShotAHeight      = 3.5f;
const float krShotASide        = 3.5f;
const float krShotRightAngle   = 90.0f;
const float krShotAFov         = 60.0f;
const float krShotFovStep      = 30.0f;
const float krShotAAimDistance        = 3.0f;
const float krShotAValue3      = 3.0f;
const float krShotBAimDistance        = 6.0f;
const float krFlowEntryTime    = 1.5f;
const float krShotValue25      = 2.5f;
const float krShotCHeight    = 4.5f;
const float krShotCValue6      = 6.0f;
const float krImpactLeastAhead  = 8.0f;
const float krShotCRange       = 14.0f;
const float krFlowBetterScore  = 1.25f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
// Some of the same values stand in the code below as plain numbers and must stay so.
inline float UnplacedConstants448(float r) { return r * krFlowSpeedScale + r * krFlowFull + r * krShotAHeight + r * krShotASide + r * krShotRightAngle + r * krShotFovStep + r * krShotAValue3 + r * krFlowEntryTime + r * krShotValue25 + r * krShotCValue6 + r * krShotCRange; }

int g_frustumTestMonitorId = -1;      // 0x003F7278
float g_introRotateParams[5] = { 3.5f, 20.0f, -0.1f, 0.8f, 135.0f }; // 0x003F727C (nothing reads them)

// ONLY-MATCHING: nothing reads this. It takes the address of g_numCrashedTraffic, so that loops read the count again each time.
__declspec(selectany) void *volatile g_linkEscapeFlow[] = { &g_numCrashedTraffic };
struct CFlowMsgSrc;
struct CFlowMsgArg;
bool FlowStepCallback(CFlowMsgSrc *src, int msg, CFlowMsgArg *arg, float *out);      // 0x164C30
// 0x1942F0 is CRaceProgress::RacerAhead (game/racers.h; src/score/score.cpp).

// Aligns the stack frame of its caller (0x166DA0; also needed in 0x164200). Must be a helper.
static __forceinline void FlowAlign16()
{
    CVec4 align16;                      // ONLY-MATCHING: unused
    (void)align16;
}

CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec);     // 0x164830 (defined below)

// The name under which src/camera/pathcamera.cpp passes the record to FlowProjectCars.
struct CFlowRecordV : CB3CrashAnalyser
{
};

// 0x166DA0 (and 0x164C80) must call CSphereQueryTree::Query (0x1BF640) through this wrapper.
static __forceinline void FlowTreeQuery(void *tree, const CVec4 *query, SphereQueryFn fn, void *ctx)
{
    ((CSphereQueryTree *)tree)->Query(query, fn, ctx);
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

// One segment of the path below.
struct CFlowPathNodeV
{
    CVec4 m_pos;                        // +0x00
    char  pad10[0x10];
    float m_len;                        // +0x20 segment length
    char  pad24[0x0C];
};
// The flow camera's path (CCamPathObj, camera/pathcamera.h): 50 segments of 0x30 bytes (start position, length at +0x20).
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
        CB3ChildBody *entry = &rec->m_entries[i];
        if (entry->m_dead)
            continue;
        CVec4 carPos;
        carPos.v = entry->m_car->m_matrix->row[3].v;
        float run = 0.0f;
        float bestAlong = 3.402823466e+38f;
        float bestDist = 3.402823466e+38f;
        for (int n = 0; n < path->m_count - 1; n++) {
            const CFlowPathNodeV *seg = &path->m_nodes[n];
            CVec4 segDir = Vec4Sub(seg[1].m_pos, seg->m_pos);
            CVec4 toCar = Vec4Sub(carPos, seg->m_pos);
            segDir.Normalise();
            float alongSeg = ClampF(segDir.Dot(toCar), 0.0f, seg->m_len);
            CVec4 proj = segDir * alongSeg;
            CVec4 offPath = Vec4Sub(toCar, proj);
            float dist = offPath.Length();
            if (proj.y - toCar.y > kTen)
                dist += kTen;
            if (dist < bestDist) {
                bestDist = dist;
                bestAlong = alongSeg + run;
            }
            run += seg->m_len;
        }
        entry->m_pathDist = bestDist;
        entry->m_pathAlong = bestAlong;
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
// For the flight along the wrecks (camera/pathcamera.cpp): counts the live entries whose place along the path is between t0 and
// t0 + dt (metres, not times). At most every 0.25 s one of them that has not been counted is flagged and added to the crash score
// (CrashScoreAddWreck). Which one depends on the order of the entries: each in the near half of that stretch replaces the choice so far,
// one in the far half only if it is further from the path than those of the far half before it.
int FlowScanEntries(CB3CrashAnalyser *rec, float t0, float dt)
{
    int count = 0;
    CB3ChildBody *best = 0;
    float bestWeight = 0.0f;
    float timer = g_raceFrameTime + rec->m_sinceAward;
    rec->m_sinceAward = timer;
    for (int i = 0; i < rec->m_numEntries; i++) {
        CB3ChildBody *e = &rec->m_entries[i];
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
        CrashScoreAddWreck(&g_crashScore, (char *)best->m_car);   // 0x17E150 (fxtypes.h)
        best->m_awarded = true;
        rec->m_sinceAward = 0.0f;
    }
    return count;
}

// FUNCTION: 0x00165460
void CB3CrashCameraDirector::Init(CB3PlayerCameraManager *flow)
{
    m_randB = 0x2B9D6F8;
    m_randA = 0xFD462907;
    if (g_frustumTestMonitorId == -1)
        g_frustumTestMonitorId = 0;
    m_context = &flow->m_pose;
    m_flow = flow;
    m_record = &g_flowRecords[flow->m_index];
    m_camera = (SClusterCamera *)flow->m_crashCamera;
    m_impactShot = 0;
    m_flowIndex = flow->m_index;
    m_active = false;
}

// FUNCTION: 0x001654c0
bool CB3CrashCameraDirector::Start(bool tallyView)
{
    m_numShots = 0;
    m_shotState = 0;
    m_insideVehicle = false;
    m_elapsed = 0.0f;
    m_timeLeft = 0.0f;
    m_tallyView = tallyView;
    m_active = true;
    return true;
}

// Camera control block filled by CCamCtl::Select: the shot's matrix first.
struct CFlowShotCtl
{
    CMatrix m_look;
};
// 0x159E80: sets up a flow camera shot; `height` above the car, `distance` from it. `aspect` is the aspect ratio of the
// player's view, as its bits.
void __fastcall FlowShotSetup(int mode, const CVec4 *pos, float angle, CMatrix *out, int aim, CB3ChildBody *e,
                              float height, float distance, float fov, float aimDistance, CFlowShotCtl *ctl, CMatrix *look,
                              int aspect, int idx, bool one1, bool one2);

// The aspect ratio as FlowShotSetup and CCamRig::Start take it. Must be a macro, not a function: an int copy of a float.
#define VIEW_ASPECT_BITS(director) (*(const int *)&(director)->m_context->m_view->m_aspect)

// FUNCTION: 0x001654f0
// The first shot of a crash: 7 m straight behind the car and 3.5 m above it, looking at a point 3 m in front of it. Must be a free
// function with the entry last, and must use the pointer `pc`.
void __stdcall FlowStartShot(CB3CrashCameraDirector *part, CMatrix *out, CB3ChildBody *entry)
{
    CONV_STACK(part);
    CONV_STACK(out);
    CVec4 pos;
    CFlowShotCtl ctl;
    CFlowShotCtl *pc = &ctl;
    ((CCamCtl *)pc)->Select(entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    InvertRigid(&look);
    int aspect = VIEW_ASPECT_BITS(part);
    FlowShotSetup(1, &CVec4(entry->node.m_sphere.v), 180.0f, out, 6, entry, krShotAEyeHeight, krShotAEyeRange, krShotAFov, krShotAAimDistance, pc, &look, aspect, part->m_flowIndex, 1, 1);
}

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
// A shot of a car that is about to hit another: the camera stands still beside it, in turn at one of four places. Three of them
// lie ahead of the car: by the way it goes until the impact (times 1.5, held to 8..30 m) or a quarter of that; one lies 8 m behind.
// The rig's mode 4 is none of ERigMove, so the rig is not moved; its aim is 2, RIGAIM_CHASE_FAST.
void CB3CrashCameraDirector::GetRigImpact(CCamRig *rig, CRigOwner *owner)
{
    CONV_STACK(rig);
    CONV_STACK(owner);
    CVec4 pos;
    CB3ChildBody *entry = (CB3ChildBody *)owner;
    CCarEntity *car = entry->m_car;
    float hi = kThirty;
    float fov;                          // first how far ahead the camera stands, then the field of view
    ClampInto(fov, car->m_speed * entry->m_passTime * 1.5f, krImpactLeastAhead, hi);   // must not be ClampF
    switch (m_impactShot) {             // in the car's frame, where +x is its left side
    case IMPACTSHOT_LEFT:
        pos.x = 11.0f;
        pos.y = 5.2f;
        pos.z = fov * 0.25f;
        fov = krShotAFov;
        break;
    case IMPACTSHOT_BEHIND:
        pos.x = krShotAEyeRange;
        pos.y = 5.5f;
        pos.z = -8.0f;
        fov = 45.0f;
        break;
    case IMPACTSHOT_RIGHT:
        pos.x = -11.0f;
        pos.y = 5.2f;
        pos.z = fov;
        fov = krShotAFov;
        break;
    case IMPACTSHOT_AHEAD:
        pos.x = krShotAEyeRange;
        pos.y = 5.5f;
        pos.z = fov;
        fov = 45.0f;
        break;
    }
    m_impactShot = (m_impactShot + 1) % 4;
    const CMatrix *place = entry->m_car->m_matrix;
    bool ok = IsAboveGround((CWorldPos *)&place->row[3]);
    RigStart(rig, 4, owner, &pos, 2, fov, VIEW_ASPECT_BITS(this), m_flowIndex, ok);
}

static __forceinline int PickShot(CB3CrashCameraDirector *part, CB3ClusterRig *snap, void *out, CB3ChildBody *e, int keep, bool countCars)
{
    return part->GetMostInterestingRigRotate(snap, out, e, keep, countCars);
}

// FUNCTION: 0x00165750
// A still shot of the entry's car, from the side that shows most (GetMostInterestingRigRotate): 14 m away and 5.5 m up.
void CB3ClusterRig::BuildStill(CB3CrashCameraDirector *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    CB3ChildBody *entry = (CB3ChildBody *)leaf;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select(entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    InvertRigid(&look);
    {
        int ok;
        PickShot(part, this, &ok, entry, 0, true);
    }
    const CMatrix *place = entry->m_car->m_matrix;
    bool r = part->IsAboveGround((CWorldPos *)&place->row[3]);
    int idx = part->m_flowIndex;
    int aspect = VIEW_ASPECT_BITS(part);
    FlowShotSetup(2, &CVec4(m_carPos.v), m_angle, (CMatrix *)this, 4, m_owner, 5.5f, krShotBEyeRange, 75.0f, krShotBAimDistance, &ctl, &look,
                  aspect, idx, r, 0);
}

// FUNCTION: 0x00165840
// Like BuildStill, but the camera moves with the car (mode 0) and turns after it (m_aim 2, RIGAIM_CHASE_FAST).
void CB3ClusterRig::BuildFollowing(CB3CrashCameraDirector *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    CB3ChildBody *entry = (CB3ChildBody *)leaf;
    CFlowShotCtl ctl;
    ((CCamCtl *)&ctl)->Select(entry->m_car);
    CMatrix look;
    look = ctl.m_look;
    InvertRigid(&look);
    {
        int ok;
        PickShot(part, this, &ok, entry, 0, false);
    }
    const CMatrix *place = entry->m_car->m_matrix;
    bool r = part->IsAboveGround((CWorldPos *)&place->row[3]);
    int idx = part->m_flowIndex;
    int aspect = VIEW_ASPECT_BITS(part);
    FlowShotSetup(0, &CVec4(m_carPos.v), m_angle, (CMatrix *)this, 4, m_owner, 5.5f, krShotBEyeRange, 75.0f, krShotBAimDistance, &ctl, &look,
                  aspect, idx, r, 0);
    m_aim = RIGAIM_CHASE_FAST;
}

// FUNCTION: 0x00165940
// The camera's step for this frame. Its caller is 0x167F50.
void CB3CrashCameraDirector::Update(float dt)
{
    if (g_game.IsCrashMode()) {
        if (m_tallyView)
            UpdateTally(dt);
        else
            UpdateCrashMode(dt);
    } else {
        UpdateCrash(dt);
    }
}

// CFlowTimer::Start (0x15D090, camera/blendcamera.cpp), expanded in 0x165FA0 and 0x1662A0: starts a blend from one
// camera to another.
static __forceinline void FlowTimerStart(CFlowTimer *t, int mode, int from, float seconds, int to, int curve)
{
    t->curve = curve;
    t->fromState = from;
    t->toState = to;
    t->mode = mode;
    t->duration = seconds;
    switch (mode) {
    case BLENDCLOCK_GAME:
        t->startTime = ((CB3PlayerCameraManager *)t->owner)->m_time;
        break;
    case BLENDCLOCK_REAL:
        t->startTime = ((CB3PlayerCameraManager *)t->owner)->m_timeNoSlowMo;
        break;
    case BLENDCLOCK_OWN:
        t->startTime = 0.0f;
        t->ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *o = (CB3PlayerCameraManager *)t->owner;
    o->m_flags &= ~(1ui64 << from);
    o = (CB3PlayerCameraManager *)t->owner;
    if (o->m_live)
        o->m_states[CAMVIEW_BLEND]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_BLENDING;
}

// Whether one of the `ahead` route nodes from `idx` on is blocked (kind 5; stops at the end of an open route).
static __forceinline bool FlowRouteIsBlocked(CRoadTrack *r, unsigned short idx, unsigned short ahead)
{
    do {
        ahead--;
        if ((r->m_nodes[idx].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
            return true;
        idx++;
        if (idx >= r->m_count) {
            if (!r->m_loops)
                return false;
            idx = 0;
        }
    } while (ahead != 0);
    return false;
}

// FlowTimerStart for a timer whose +0x170 (the sub-state being left) the caller has already set.
static __forceinline void FlowTimerRestart(CFlowTimer *t, int mode, float seconds, int to, int curve)
{
    t->curve = curve;
    t->toState = to;
    t->mode = mode;
    t->duration = seconds;
    switch (mode) {
    case BLENDCLOCK_GAME:
        t->startTime = ((CB3PlayerCameraManager *)t->owner)->m_time;
        break;
    case BLENDCLOCK_REAL:
        t->startTime = ((CB3PlayerCameraManager *)t->owner)->m_timeNoSlowMo;
        break;
    case BLENDCLOCK_OWN:
        t->startTime = 0.0f;
        t->ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *o = (CB3PlayerCameraManager *)t->owner;
    o->m_flags &= ~(1ui64 << t->fromState);
    o = (CB3PlayerCameraManager *)t->owner;
    if (o->m_live)
        o->m_states[CAMVIEW_BLEND]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_BLENDING;
}

// What a triangle of the track is made of: road, wall, grass ...
struct CFlowObj60
{
    char pad00[4];
    unsigned short m_surface;                // +0x04
};
// A triangle of the track that a ray has met.
struct CFlowCbObj
{
    char pad00[0x60];
    CFlowObj60 *m_poly;                   // +0x60
};
bool FlowKindCallback(CFlowCbObj *obj, bool *out);

// FUNCTION: 0x001659a0 ?UpdateCrashMode@CB3CrashCameraDirector@@QAEXM@Z
// The camera of a crash event while the crash goes on. First it asks g_game to stop the world in the middle of a move to a new
// shot (not in split screen, and online only when the players crash in turns). Then the shots (ECrashShot): the first one;
// the player's wreck when its crashbreaker is ready or has gone off; when a shot's time is over, the fastest car that is about
// to hit another; after 10 s, if there is none, the largest group of cars. If scenery stands
// between the old place and the new one it cuts, else it glides there. The early exits must not all jump to `done`.
void CB3CrashCameraDirector::UpdateCrashMode(float dt)
{
    CONV_STACK(dt);
    CB3ChildBody *best;
    bool mayStop = true;                // the world may be stopped
    CB3StageLogic *mode = g_game.current->mode;
    if (g_onlineStage) {
        if (mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_TURNS) {
            mayStop = false;
            goto noted;
        }
    } else if (g_session == &g_splitScreenStage) {
        mayStop = false;
        goto noted;
    }
    // The same block for both sub-states; must be written out twice.
    if (m_shotState == CRASHSHOT_IMPACT) {
        if (m_flow->m_flags & PLAYERFLOW_BLENDING) {
            float p = m_flow->m_timer.Progress();
            if (p > kFifth && kPoint8 > p)
                g_game.stopWorldRequest = true;
            else
                g_game.runWorldRequest = true;
        }
    } else if (m_shotState == CRASHSHOT_CRASHBREAKER) {
        if (m_flow->m_flags & PLAYERFLOW_BLENDING) {
            float p = m_flow->m_timer.Progress();
            if (p > kFifth && kPoint8 > p)
                g_game.stopWorldRequest = true;
            else
                g_game.runWorldRequest = true;
        }
    }
noted:
    if (!(g_game.worldRunning && *(bool *)&g_app) && !(m_flow->m_flags & PLAYERFLOW_BLENDING))
        g_game.runWorldRequest = true;
    CB3CrashAnalyser *rec = m_record;
    CVehicle *car = (CVehicle *)rec->m_entries[rec->m_cur].m_car;
    float blendTime = 0.0f;
    bool built = false;
    float left = m_timeLeft;
    m_timeLeft = left - dt;
    CB3ClusterRig snap;
    if (m_elapsed == 0.0f) {
        FlowStartShot(this, (CMatrix *)&snap, &rec->m_entries[rec->m_cur]);
        m_timeLeft = 2.5f;
        m_shotState = CRASHSHOT_FIRST;
        blendTime = 0.5f;
    } else if (!(car->m_crashbreakerReady || car->m_lastExplosionTime > 0.0f)) {
        if (!(0.0f >= m_timeLeft)) {
            m_elapsed = dt + m_elapsed;
            return;
        }
        best = FlowFastestEntry(rec);
        if (best) {
            GetRigImpact((CCamRig *)&snap, (CRigOwner *)best);
            float c = ClampF(best->m_passTime * 1.5f, 0.75f, 1.5f);
            m_timeLeft = c;
            m_shotState = CRASHSHOT_IMPACT;
            float glide = mayStop ? 1.0f : 0.3f;
            blendTime = glide;
            m_timeLeft = m_timeLeft + glide;
        } else {
            if (!(m_elapsed > kTen) || m_shotState == CRASHSHOT_CLUSTER) {
                m_elapsed = dt + m_elapsed;
                return;
            }
            CFlowNode *n = rec->LargestCluster();
            if (!n)
                goto done;
            snap.BuildStill(this, rec->BestLeaf(n));
            m_timeLeft = 5.0f;
            blendTime = 1.0f;
            m_shotState = CRASHSHOT_CLUSTER;
        }
    } else {
        if (m_shotState != CRASHSHOT_CRASHBREAKER) {
            if (m_shotState != CRASHSHOT_FIRST) {
                snap.BuildFollowing(this, (CFlowLeaf *)&rec->m_entries[rec->m_cur]);
                built = true;
                blendTime = 0.5f;
            }
            m_timeLeft = 0.5f;
            m_shotState = CRASHSHOT_CRASHBREAKER;
        }
        m_timeLeft = 0.5f;
        if (!built)
            goto done;
    }
    // To the new shot: a cut if scenery stands in between, a blend from wherever the camera is for the first shot, else a glide.
    {
        int stream = m_flowIndex;
        CVec4 seg[2];
        seg[0] = m_flow->m_pose.Position();
        seg[1] = snap.m_mat.row[3];
        int slot = WorldSectionAt(&g_worldStreams[stream], &seg[0]);
        bool hit = false;
        SStreamBlock *block = g_worldStreams[stream].ReadyB(slot);
        if (block) {
            ((CShotTree *)block->collision)->Cast(seg, (bool (*)(CShotPick *, float *))FlowKindCallback, (float *)&hit);
            if (hit) {
                m_flow->m_cutThisFrame = true;
                FlowSnapCopy(&m_camera->m_rig, &snap);
                goto shot;
            }
        }
        if (m_numShots == 0) {
            FlowSnapCopy(&m_camera->m_rig, &snap);
            CB3PlayerCameraManager *flow = m_flow;
            flow->m_timer.fromState = flow->m_curState;
            FlowTimerRestart(&flow->m_timer, BLENDCLOCK_REAL, blendTime, CAMVIEW_CRASH, BLENDCURVE_LINEAR);
        } else {
            FlowSnapCopy(&((SClusterCamera *)m_flow->m_lastCrashCamera)->m_rig, &m_camera->m_rig);
            m_flow->m_flags = 0x80;
            FlowSnapCopy(&m_camera->m_rig, &snap);
            FlowTimerStart(&m_flow->m_timer, BLENDCLOCK_REAL, CAMVIEW_LAST_CRASH, blendTime, CAMVIEW_CRASH, BLENDCURVE_VERY_SMOOTH);
        }
    }
shot:
    m_numShots = m_numShots + 1;
done:
    m_elapsed = dt + m_elapsed;
}

// FUNCTION: 0x00165ef0
// Ray callback of UpdateCrashMode: sets *out if the triangle hides what is behind it: not the four kinds that wrecks pass
// through, though one of them is SURFACE_CAMERA_COLLISION_ONLY, nor a surface with the flags 0x400 or 0x800, which cameras see through.
bool FlowKindCallback(CFlowCbObj *obj, bool *out)
{
    CFlowObj60 *c0 = obj->m_poly;
    unsigned kind = c0->m_surface & 0xFF;
    if (kind != SURFACE_CAMERA_COLLISION_ONLY) {
        if (kind == SURFACE_SHADOW || kind == SURFACE_DRIVE_COLLIDE_ONLY || (kind == SURFACE_GAME_CHEVRONS)) {
            return true;
        }
    } else {
        return true;
    }
    if (!(c0->m_surface & 0xC00)) {
        *out = true;
    }
    return true;
}

// FUNCTION: 0x00165f30
// The view behind the tally at the end of a crash event (Start's one caller, for the event 0x19 of
// frontend/screens/resulttally.cpp). On the first frame it takes the most interesting car of the largest group of wrecks and shows it
// with the crash camera (CAMVIEW_CRASH), which then stands still.
void CB3CrashCameraDirector::UpdateTally(float dt)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING: Update (0x165940) needs it
    if (m_elapsed == 0.0f) {
        CFlowNode *n = m_record->LargestCluster();
        if (n) {
            CFlowLeaf *leaf = m_record->BestLeaf(n);
            CB3ClusterRig snap;
            CB3ClusterRig *shot = &snap;        // must go through a pointer
            shot->BuildStill(this, leaf);
            FlowSnapCopy(&m_camera->m_rig, shot);
            m_flow->SetActiveBehaviour(CAMVIEW_CRASH);
        }
    }
    m_elapsed = dt + m_elapsed;
}

// FUNCTION: 0x00165fa0
// The camera of a crash in all other events. On the first frame it frames the record's
// current entry (CRASHSHOT_FOLLOWING); later, once m_timeLeft has run out, it looks for a better shot (FindInterpRig).
// When scenery came between the camera and the car, or the camera is over a blocked part of the road, it stands still
// and turns after the car for at least 1.5 s (CRASHSHOT_STANDING); if the car itself then is at a blocked node, the camera also
// rises to 5 m above the ground, in a glide of 1 s.
void CB3CrashCameraDirector::UpdateCrash(float dt)
{
    if (m_elapsed == 0.0f) {
        CB3ClusterRig snap;
        int ctl;
        PickShot(this, &snap, &ctl, &m_record->m_entries[m_record->m_cur], 0, false);
        snap.FinishShot(this);
        m_shotState = CRASHSHOT_FOLLOWING;
        m_timeLeft = 0.0f;
        FlowSnapCopy(&m_camera->m_rig, &snap);
        m_flow->SetActiveBehaviour(CAMVIEW_CRASH);
    } else if (m_timeLeft <= 0.0f && FindInterpRig(m_camera)) {
        m_shotState = CRASHSHOT_FOLLOWING;
    }
    const CVec4 &pos = m_context->Position();
    int slot = m_record->m_entries[m_record->m_cur].m_car->m_racer->progress.slot;
    if (IsCameraInVehicle(pos, slot))
        m_insideVehicle = true;
    if (m_shotState != CRASHSHOT_STANDING) {
        if (!(m_flow->m_flags & PLAYERFLOW_BLENDING) &&
            (m_camera->m_moved || !IsPlaceOnRoad((CWorldPos *)m_context->m_position))) {
            m_camera->m_rig.m_mode = RIGMOVE_STILL_PUSHED;
            m_camera->m_rig.m_aim = RIGAIM_CHASE;
            m_shotState = CRASHSHOT_STANDING;
            m_timeLeft = 1.5f;
            m_raised = false;
        }
        if (m_shotState != CRASHSHOT_STANDING)
            goto done;
    }
    if (!m_raised) {
        CRacer *driver = m_record->m_entries[m_record->m_cur].m_car->m_racer;
        if (FlowRouteIsBlocked(driver->progress.roadSegment->m_track, driver->progress.roadNode, 1)) {
            CB3ClusterRig snap;
            FlowSnapCopy(&snap, &m_camera->m_rig);
            snap.m_mat.row[3].y = 5.0f - m_camera->m_rig.m_offset.y + snap.m_mat.row[3].y;
            FlowSnapCopy(&((SClusterCamera *)m_flow->m_lastCrashCamera)->m_rig, &m_camera->m_rig);
            FlowSnapCopy(&m_camera->m_rig, &snap);
            m_flow->m_flags = 0x80;
            FlowTimerStart(&m_flow->m_timer, BLENDCLOCK_REAL, CAMVIEW_LAST_CRASH, 1.0f, CAMVIEW_CRASH, BLENDCURVE_LINEAR);
            m_timeLeft = 1.5f;
            m_raised = true;
        }
    }
done:
    m_timeLeft = m_timeLeft - dt;
    m_elapsed = dt + m_elapsed;
}

// How wide a shot is.
struct CFlowTangent
{
    float m_tan;                        // tangent of a half view angle
};

// The view window of a view's camera: the tangents of the half view angles.
#define VIEW_WINDOW(view) (*(const CVec2 *)&(view)->m_camera->viewWindowX)

// ShotWeight without countCars, as the game inlines it into 0x1664E0 (ownFov true) and 0x1662A0
// (ownFov false); the out-of-line 0x166DA0 is only called from 0x166790.
// The owner must be read again into a local after the branch, and the window's horizontal tangent must be copied as a
// struct.
static __forceinline float FlowSnapWeight(CB3CrashCameraDirector *part, CB3ClusterRig *snap, bool ownFov)
{
    CVec2 offset(0.0f, 0.0f);
    CFrustumPlanes planes;
    CVec2 window;
    float x, y;
    if (ownFov) {
        float half = snap->m_fov * 0.5f;
        float rad = half * kDegToRad;
        x = Tan(rad);
        window.x = x;
        y = x / part->m_context->m_view->m_aspect;
    } else {
        const CVec2 &half = VIEW_WINDOW(part->m_context->m_view);
        *(CFlowTangent *)&window.x = *(const CFlowTangent *)&half.x;
        y = half.y;
    }
    window.y = y * krFlowWindowShare;
    const SFlowPose *owner = part->m_context;
    BuildFrustumPlanes(&planes, snap->m_mat, window, offset, owner->m_view->m_nearClip, owner->m_view->m_farClip);
    return part->m_record->GetFrustumInterest((const CVec4 *)&planes, &snap->m_mat.row[3]);
}

// PickShot for another candidate. Must read the current entry (the camera's m_owner) itself.
static __forceinline int PickOtherShot(CB3CrashCameraDirector *part, CB3ClusterRig *snap, float *out, SClusterCamera *camera)
{
    return part->GetMostInterestingRigRotate(snap, out, camera->m_rig.m_owner, 1, false);
}

// FUNCTION: 0x001662a0 ?FindInterpRig@CB3CrashCameraDirector@@QAE_NPAX@Z
// Looks for a better shot of the same car (p = the crash camera): scores the current shot, builds the best other candidate and
// switches to it when it scores more than 1.25x better or the current one is no longer usable (scenery hid the car from it, or in
// CRASHSHOT_FOLLOWING the camera is over a blocked part of the road or inside a vehicle). A candidate that can be reached without
// passing a blocked place (result 1) is set as the goal that the rig glides to round the car, if the rig follows the car (RIGMOVE_ROAD);
// otherwise the flow blends to it over 0.75 s (timer mode 1, sub-state 10).
bool CB3CrashCameraDirector::FindInterpRig(void *p)
{
    CONV_STACK(p);
    SClusterCamera *camera = (SClusterCamera *)p;
    CB3ClusterRig *cur = &camera->m_rig;
    float now = FlowSnapWeight(this, cur, false);
    CB3ClusterRig snap;
    FlowSnapCopy(&snap, cur);
    float score;
    int r = PickOtherShot(this, &snap, &score, camera);
    if (!r)
        return false;
    float weight = snap.FinishShot(this);
    bool asked = camera->m_moved;
    score = weight;
    bool force = asked ||
                 (m_shotState == CRASHSHOT_FOLLOWING && (!IsPlaceOnRoad((CWorldPos *)m_context->m_position) || IsPointInsideVehicle(&camera->m_rig.m_mat.row[3])));
    if (!(score > now * krFlowBetterScore) && !force)
        return false;
    if (r == 1 && camera->m_rig.m_mode == RIGMOVE_ROAD) {
        FlowSnapCopy(&camera->m_goal, &snap);
        camera->m_hasGoal = true;
        m_timeLeft = 0.0f;
        return true;
    }
    m_timeLeft = 1.5f;
    FlowSnapCopy(&((SClusterCamera *)m_flow->m_lastCrashCamera)->m_rig, cur);
    FlowSnapCopy(cur, &snap);
    FlowTimerStart(&m_flow->m_timer, BLENDCLOCK_REAL, CAMVIEW_LAST_CRASH, 0.75f, CAMVIEW_CRASH, BLENDCURVE_VERY_SMOOTH);
    return true;
}

// Whether `pos` is inside a vehicle near the record's current car (IsCameraInVehicle). The slot must go through an int local.
static __forceinline bool IsPointInsideVehicleInl(CB3CrashCameraDirector *part, const CVec4 &pos)
{
    int slot = part->m_record->m_entries[part->m_record->m_cur].m_car->m_racer->progress.slot;
    return IsCameraInVehicle(pos, slot);
}

// FUNCTION: 0x001664e0
// Final setup of the chosen shot: re-runs the shot setup with RIGAIM_CHASE_PITCH from the snapshot's own angle and distance
// (at 1.5 m above the car, or 4.5 m once the camera has been inside a vehicle, or would be) and returns how much of interest the
// resulting frustum holds.
float CB3ClusterRig::FinishShot(CB3CrashCameraDirector *part)
{
    CONV_STACK(part);
    CMatrix look;
    look = m_look;
    InvertRigid(&look);
    float height;
    if (part->m_insideVehicle || IsPointInsideVehicleInl(part, m_mat.row[3])) {
        height = krShotCHeight;
        part->m_insideVehicle = true;
    } else {
        height = 1.5f;
    }
    const CMatrix *place = m_owner->m_car->m_matrix;
    bool ok = part->IsAboveGround((CWorldPos *)&place->row[3]);
    CVec4 pos;
    pos.v = m_carPos.v;
    FlowShotSetup(0, &pos, m_angle, (CMatrix *)this, 3, m_owner, height, m_carPos.w,
                  m_fov, m_aimDistance, (CFlowShotCtl *)this, &look,
                  VIEW_ASPECT_BITS(part), part->m_flowIndex, ok, 0);
    return FlowSnapWeight(part, this, true);
}

// FUNCTION: 0x001666a0
// Picks height, distance and field of view by the number of cars that the crash has set off, and forwards to
// GetBestFitRigRotate: above five cars, or once the camera has been inside a vehicle, 14 m away; below three (in a race only if
// no racer comes close behind) 6 m; else 8 m. Must be called through PickShot.
int CB3CrashCameraDirector::GetMostInterestingRigRotate(CB3ClusterRig *snap, void *out, CB3ChildBody *e, int keep, bool countCars)
{
    CONV_STACK(snap);
    CONV_STACK(out);
    CONV_STACK(e);
    CONV_STACK(keep);
    CONV_STACK(countCars);
    float height, distance, fov;
    int numCrashed = m_record->m_numCrashed;
    if (m_insideVehicle || numCrashed > 5) {
        height = krShotCHeight;
        distance = 14.0f;
        fov = 45.0f;
    } else {
        bool wide = true;
        if (numCrashed < 3 && (g_game.IsCrashMode() || !m_record->m_racerClose))
            wide = false;
        if (wide) {
            height = 2.5f;
            distance = 8.0f;
            fov = 60.0f;
        } else {
            height = 1.5f;
            distance = 6.0f;
            fov = 60.0f;
        }
    }
    return GetBestFitRigRotate(e, snap, out, height, distance, fov, keep, countCars);
}

// FUNCTION: 0x00166790
// Builds 16 candidate shots of the entry's car, 22.5 degrees apart from 0 (or, with `keep`, 360/17
// degrees apart starting one step past the current shot's angle), marks the ones whose place is
// not over a blocked part of the road (kind 5), scores those (ShotWeight; doubled within 25 degrees of straight behind the car
// while a racer is close behind) visiting them 0..8 then 15 down, and applies one to `snap`: the best; with `keep` the best of
// those before the first unusable one on its side if that scores at least as well; without `keep`, when every candidate is usable
// (and it is no crash event, on or offline, and no racer is close) a random one. *out = the best score, also of a random one;
// returns 0 (none usable), 1 (reached without passing an unusable place) or 2.
int CB3CrashCameraDirector::GetBestFitRigRotate(CB3ChildBody *e, CB3ClusterRig *snap, void *out, float height, float distance, float fov,
                                int keep, bool countCars)
{
    CONV_STACK(snap);
    CONV_STACK(out);
    CONV_STACK(height);
    CONV_STACK(distance);
    CONV_STACK(fov);
    CONV_STACK(keep);
    CONV_STACK(countCars);
    float angle, step;
    CFlowShotCtl ctl;
    if ((char)keep) {
        ctl.m_look = snap->m_look;
        step = 360.0f / 17.0f;
        angle = snap->m_angle + step;
    } else {
        ((CCamCtl *)&ctl)->Select(e->m_car);
        angle = 0.0f;
        step = 22.5f;
    }
    CMatrix look;
    look = ctl.m_look;
    InvertRigid(&look);
    bool noneOk = true;
    bool allOk = true;
    bool ok[16];
    CB3ClusterRig cand[16];
    int i;                              // must be one counter for both loops
    for (i = 0; i < 16; i++) {
        CB3ClusterRig *shot = &cand[i];
        CVec4 pos;
        pos.v = e->node.m_sphere.v;     // must copy the .v member
        FlowShotSetup(0, &pos, angle, (CMatrix *)shot, 4, e, height, distance, fov, 0.0f, &ctl, &look,
                      VIEW_ASPECT_BITS(this), m_flowIndex, 1, 1);
        CRacer *d = m_record->m_entries[m_record->m_cur].m_car->m_racer;
        unsigned short idx = d->progress.roadNode;
        bool good = (NODEKIND_MASK & ((CRoadSeg *)WalkLanesToFindPosition(idx, (unsigned)d->progress.roadSegment, &idx, (CWorldPos *)&shot->m_mat.row[3]))
                             ->m_track->m_nodes[idx].m_flags) != NODEKIND_BLOCKED;
        ok[i] = good;
        if (good)
            noneOk = false;
        else
            allOk = false;
        angle += step;
    }
    float best = 0.0f;
    float reachable = 0.0f;             // the best that the camera can glide to without passing a blocked one
    int bestIdx = 0;
    int reachableIdx = 0;
    int j = 0;
    bool sawBad = false;
    for (i = 0; i < 16; i++) {
        if (ok[j]) {
            float s = ShotWeight(true, &cand[j], countCars);
            if (m_record->m_racerClose && Abs(180.0f - cand[j].m_angle) <= kTwentyFive)
                s *= 2.0f;
            if (s > best) {
                bestIdx = j;
                best = s;
            }
            if (!sawBad && s > reachable) {
                reachableIdx = j;
                reachable = s;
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
        if (best > reachable) {
            FlowSnapCopy(snap, &cand[bestIdx]);
            *(float *)out = best;
            return 2;
        }
        FlowSnapCopy(snap, &cand[reachableIdx]);
        *(float *)out = reachable;
        return 1;
    }
    if (allOk) {
        CStageBase *cur = g_game.current;
        CB3StageLogic *mode;
        if ((cur == 0 || (mode = cur->mode) == 0 ||
             (mode->GetOfflineGameModeType() != OFFLINETYPE_CRASH && mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_TURNS && mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_COMPETITIVE && mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_COOPERATIVE)) &&
            !m_record->m_racerClose) {
            m_randA = (m_randA << 16) + ((int)m_randA >> 16);
            m_randA += m_randB;
            m_randB += m_randA;
            FlowSnapCopy(snap, &cand[m_randA & 15]);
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
// Whether the place at `ctx`, looked up from the road node the record's current car is on, is not a blocked node (kind 5).
bool CB3CrashCameraDirector::IsPlaceOnRoad(CWorldPos *ctx)
{
    unsigned short idx = m_record->m_entries[m_record->m_cur].m_car->m_racer->progress.roadNode;
    return (NODEKIND_MASK & ((CRoadSeg *)WalkLanesToFindPosition(idx,
                (unsigned)m_record->m_entries[m_record->m_cur].m_car->m_racer->progress.roadSegment, &idx, ctx))
                ->m_track->m_nodes[idx].m_flags) != NODEKIND_BLOCKED ? true : false;
}

// A position (CVec4), of which only the height is read.
struct CWorldPosY
{
    char  pad00[4];
    float m_y;                          // +0x04
};

// The point of node `idx`, blended by t towards the next node's (GetPositionAtParam 0x163440, written out). Must be __forceinline;
// the point table must be read again for each point and the first point stored through a reference.
static __forceinline CVec4 FlowPositionAtParam(float t, unsigned short idx, CRoadTrack *table, int base)
{
    unsigned ia = ((const CRoadEdgePair *)table->m_points)[idx].k[base], ib = ((const CRoadEdgePair *)table->m_points)[idx + 1].k[base];
    CVec4 v[2];
    __m128 &first = v[0].v;
    first = ((const CVec4 *)g_trackDataTables[4])[ia].v;
    v[1] = ((const CVec4 *)g_trackDataTables[4])[ib];
    return Vec4Add(v[0], Vec4Sub(v[1], v[0]) * t);
}

static __forceinline bool FlowAboveNode(unsigned short idx, CWorldPos *ctx, CRoadTrack *table)
{
    bool ok = true;
    const CVec4 &p = FlowPositionAtParam(0.0f, idx, table, 1);
    if (kMinusThree > ((CWorldPosY *)ctx)->m_y - p.y)
        ok = false;
    return ok;
}

// FUNCTION: 0x00166c90
// True while the place at `ctx` is no lower than 3 m (kMinusThree) below the second road point of the node it is on; false
// for nodes that have no segment on one of their two sides.
bool CB3CrashCameraDirector::IsAboveGround(CWorldPos *ctx)
{
    CRacer *d;
    d = m_record->m_entries[m_record->m_cur].m_car->m_racer;
    unsigned short idx = d->progress.roadNode;
    CRoadSeg *info = (CRoadSeg *)WalkLanesToFindPosition(idx, (unsigned)d->progress.roadSegment, &idx, ctx);
    CRoadTrack *table = info->m_track;
    // MATCH_VOLATILE: must be read once, here.
    unsigned short key = *(MATCH_VOLATILE unsigned short *)&idx;
    if (table->m_nodes[key].m_seg[0] == 0xFF || table->m_nodes[key].m_seg[1] == 0xFF)
        return false;
    return FlowAboveNode(key, ctx, table);
}

// FUNCTION: 0x00166d60
// Whether the place at `p` is inside a vehicle near the record's current car (IsCameraInVehicle).
bool CB3CrashCameraDirector::IsPointInsideVehicle(void *p)
{
    int c = m_record->m_entries[m_record->m_cur].m_car->m_racer->progress.slot;
    return IsCameraInVehicle(*(const CVec4 *)p, c);
}

struct __declspec(align(16)) AlignedPlanes
{
    CFrustumPlanes m_p;
};

// FUNCTION: 0x00166da0
// Builds the view frustum for a shot (from its own field of view with `ownFov`, else from the window that the view has now)
// and returns how much of interest is inside it: with
// `countCars` the number of the record's cars in view, else their scores (GetFrustumInterest).
float CB3CrashCameraDirector::ShotWeight(bool ownFov, CB3ClusterRig *snap, bool countCars)
{
    CONV_STACK(countCars);
    CB3CrashCameraDirector *part = this;
    CVec2 offset(0.0f, 0.0f);           // no shift off the view axis
    CVec2 window;                       // half extents: tan(fov / 2), and that over the aspect ratio
    FlowAlign16();
    CFrustumPlanes planes;
    float y;
    if (ownFov) {
        float half = snap->m_fov * 0.5f;
        float rad = half * kDegToRad;
        window.x = Tan(rad);
        y = window.x / part->m_context->m_view->m_aspect;
    } else {
        const CVec2 *p = &VIEW_WINDOW(part->m_context->m_view);
        window.x = p->x;
        y = p->y;
    }
    window.y = y * krFlowWindowShare;
    BuildFrustumPlanes(&planes, snap->m_mat, window, offset, part->m_context->m_view->m_nearClip,
                       part->m_context->m_view->m_farClip);
    if (countCars) {
        float acc = 0.0f;
        FlowTreeQuery(part->m_record, (const CVec4 *)&planes, (SphereQueryFn)FlowStepCallback, &acc);
        return acc;
    }
    return part->m_record->GetFrustumInterest((const CVec4 *)&planes, &snap->m_mat.row[3]);
}

// ==== data this file owns ====
#include "core/startvalue.h"
// ==== end of data ====
