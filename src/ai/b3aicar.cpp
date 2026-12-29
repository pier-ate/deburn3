// CB3AICar (vtable 0x3B1204): a computer driver's car: its update, the simple movement while it is far away, and putting it
// back on the road.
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
#include "ai/b3aicar.h"
#include "game/racers.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "ai/aigaps.h"
#include "ai/airoad.h"
#include "ai/cargap.h"
#include "vehicle/vehiclesim.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include "world/entitymgr.h"
#include "core/maths.h"
#include <string.h>
#include "world/eventdata.h"
#include "camera/trackdata.h"
#include "core/matrix.h"
#include "vehicle/collidingbody.h"
#include "fx/fxtypes.h"
#include "physics/cardamage.h"
#include "core/loadsteps.h"
#include "vehicle/driverkind.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
extern const float g_k3A2928;                            // 0x003A2928 100.0f (aituning.cpp: the copy all code reads)
#define krFarGap g_k3A2928
const float krFarthestGap = 200.0f;
const float krFullPace    = 1.0f;
const float krFastGap     = 75.0f;
const float krMediumGap   = 70.0f;
const float krOncomingLanePeriod    = 50.0f;
const float krRoadDepthAllowed    = 1.0f;
const float krRoadDepthSunk   = 5.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants469(float r) { return r * krFarGap + r * krFarthestGap + r * krFullPace + r * krFastGap + r * krMediumGap; }

extern void __stdcall RepositionCarInLane(CB3PlayerCar *self);     // 0x18E3E0 (vehiclemodel.cpp)

extern void ResetCarInSlice(int value, void *carField, CRacer *driver);    // 0x1714F0 (below)

// FUNCTION: 0x001706a0 ?Prepare@CB3AICar@@UAE_NXZ
// Loads the model, then (once a track is chosen) resets the driver's steering state and the
// lane/boost tuning. Returns false if the model failed or the planner could not start.
bool CB3AICar::Prepare()
{
    if (!((CB3RaceCar *)this)->CB3RaceCar::Prepare())
        return false;
    if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
        goto done;
    CRacer *r = RacerOf(this);
    switch (m_loadState) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        m_loadState = LOADSTEP_READY;
    case LOADSTEP_READY:
        break;
    default:
        goto done;
    }
    m_driveDir.v = _mm_setzero_ps();
    m_lastDriveDir.v = _mm_setzero_ps();
    r->progress.skipNextUpdate = false;
    r->progress.crashProtected = false;
    r->progress.carLength = r->Definition().model->boxMax.z - r->Definition().model->boxMin.z;
    r->progress.carWidth = r->Definition().model->boxMax.x - r->Definition().model->boxMin.x;
    r->progress.roadHeight = 0.0f;
    r->progress.nextCheckpoint = -1;
    r->progress.framesBelowRoad = 0;
    r->progress.lastCheckpointTime = 0.0f;
    r->progress.lastSlice = 0xFFFF;
    r->progress.lastGoodSlice = 0xFFFF;
    // Must be cleared byte by byte.
    for (int i = 0; i < 0x20; i++)
        ((unsigned char *)r->progress.checkpointTimes)[i] = 0;
    CB3StageLogic *mode = g_session->mode;
    if (mode)
        r->progress.attackMode = mode->GetAIMode();
    else
        r->progress.attackMode = AIMODE_NORMAL;
    if (!r->progress.Driver().Prepare())
        return false;
    m_planner.m_73c = 20.0f;
    m_planner.m_oncomingWait = krOncomingLanePeriod;
    m_planner.m_oncomingTimeLeft = 0.0f;
    m_planner.m_1f2 = true;
    m_planner.m_oncomingAllowed = false;
    m_planner.m_driftCornerRadius = 170.0f;      // a radius in metres: corners tighter than this are drifted
done:
    return true;
}

// FUNCTION: 0x00170820
// Per-frame driver update: the driver may use the oncoming lanes for 50 s, then not for 50 s, in turn. Steps the shared
// model; then, for an active driver on the road, takes a car without lives out of the race, puts a car back that has been off
// the road for 200 frames, and otherwise runs the driver; a car without full physics is moved by UpdateOutOfRange.
void CB3AICar::Update()
{
    CRacer *r = RacerOf(this);
    if (m_planner.m_oncomingAllowed) {
        m_planner.m_oncomingTimeLeft -= g_frameTime;
        if (m_planner.m_oncomingTimeLeft < 0.0f) {
            m_planner.m_oncomingAllowed = false;
            m_planner.m_oncomingWait = krOncomingLanePeriod;
        }
    } else {
        m_planner.m_oncomingWait -= g_frameTime;
        if (m_planner.m_oncomingWait < 0.0f) {
            m_planner.m_oncomingAllowed = true;
            m_planner.m_oncomingTimeLeft = krOncomingLanePeriod;
        }
    }
    CB3RaceCar::Update();
    if (!r->progress.roadSegment || !m_car || !m_active)
        return;
    if (r->progress.skipNextUpdate) {
        r->progress.skipNextUpdate = false;
        return;
    }
    if (r->progress.livesLeft == 0) {
        UpdateDead();
        return;
    }
    UpdateAICheckpoint();
    if (r->progress.framesOffRoad > 200) {
        ResetCarInSlice(r->progress.lastGoodSlice - 8, 0, r);
        // Converts mph to m/s, though the value is in m/s: 4.5 instead of 10 (probably a mistake of the original).
        ((CVehicle *)m_car)->SetForwardSpeed(g_aiTuning.m_minSpeedMps * 0.44704f);
        r->progress.framesOffRoad = 0;
        r->progress.framesBelowRoad = 0;
        return;
    }
    if (!m_crashing) {
        r->progress.Driver().Update();
        CheckSunkBelowRoad();
        if (!r->HasFullPhysics())
            UpdateOutOfRange();
        return;
    }
    r->progress.lastGoodSlice = (unsigned short)r->progress.slice;
    r->progress.roadHeight = 0.0f;
    r->progress.framesBelowRoad = 0;
}

// FUNCTION: 0x00170990
void CB3AICar::Release()
{
    m_checkpoint = 0xFF;
    ReleaseBase();
    m_loadState = LOADSTEP_RELEASED;
}

// FUNCTION: 0x001709b0
void CB3AICar::StopCrashing()
{
    PutBackOnRoad(this, g_raceState.roadDirection);
    m_crashing = false;
    m_stoppedCrashing = true;
    m_driveDir.v = _mm_setzero_ps();
    m_lastDriveDir.v = _mm_setzero_ps();
    m_planner.Reset();
}

// FUNCTION: 0x001709f0 ?PutBackOnRoad@CB3AICar@@SGXPAV1@_N@Z
// Puts the car back on the road after a restart, a crash or a drive off it: goes sideways from lane to lane (to the right when
// `fromRight`, else to the left; all callers pass g_raceState.roadDirection) to the outermost one, then searches backwards from three nodes before for the first free node
// (FindFreeRoadNode stores it in the racer) and re-bases the model there (0x18E3E0).
void __stdcall CB3AICar::PutBackOnRoad(CB3AICar *d, bool fromRight)
{
    CRacer *r = RacerOf(d);
    CRoadSeg *seg = r->progress.roadSegment;
    if (!seg)
        return;
    int side = fromRight != 0;
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned short *pnode = &r->progress.roadNode;
    int node = *pnode;
    unsigned char id = nodes[node].m_seg[side];
    unsigned short next = nodes[node].m_next[side];
    MATCH_VOLATILE bool found = false;   // MATCH_VOLATILE: the only form found (ONLY-MATCHING); it is always false
    while (id != 0xFF) {
        seg = &g_roadSegs[id];
        node = next;
        nodes = seg->m_track->m_nodes;
        id = nodes[node].m_seg[side];
        next = nodes[node].m_next[side];
    }
    node -= 3;
    if (node < 0) {
        if (seg->m_track->m_loops)
            node += seg->m_track->m_count;
        else
            node = 0;
    }
    CRoadSeg **pseg = &r->progress.roadSegment;
    bool ok = seg->FindFreeRoadNode(node, r, fromRight, pseg, pnode) ? true : found;
    int start = node;
    while (!ok) {
        node--;
        if (node < 0) {
            if (seg->m_track->m_loops)
                node += seg->m_track->m_count;
            else
                node = start;
        }
        if (seg->FindFreeRoadNode(node, r, fromRight, pseg, pnode) || node == start)
            break;
    }
    if ((*pseg)->m_track->m_nodes[*pnode].m_flags & PUTBACK_MASK)
        RepositionCarInLane((CB3PlayerCar *)d);
    else
        RepositionCarInLane((CB3PlayerCar *)d);
}

// The track's data with the checkpoints of the AI drivers.
static inline const CTrackData *TrackData() { return (const CTrackData *)g_trackDataTables[0]; }

// The game calls Normalise (0x11640), Rotation (0x11900) and TransformPoint (0x13CA0) out of line here and expands the
// other CVec4 helpers: only this wrapper may stand under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void AiNormalise(CVec4 &v) { v.Normalise(); }
#pragma inline_depth()

static __forceinline bool AiIsZero(const CVec4 &d)
{
    return d.x == 0.0f && d.y == 0.0f && d.z == 0.0f;
}

// FUNCTION: 0x00170b30
// Slot 9 of the driver/model vtables (called through the vtable only): the simple movement of a car without real physics.
// Aims the model matrix along the road (the previous direction turned towards the wanted one by at most the tuning angle),
// moves the car on, keeps it inside the lane edges, writes the matrix to the car and steps its speed towards the wanted one.
// The turn (degrees) and the change of speed are limits per frame, not scaled by the frame time.
// Must stay: roadNode read a second time for `lanePair`, seg->m_track read again in the edge arms, one Rotation call per arm.
void CPlannedCar::UpdateOutOfRange()
{
    CRacer *racer = RacerOf(this);
    CMatrix &carMatrix = racer->Matrix();
    CRoadSeg *seg = racer->progress.roadSegment;
    unsigned short node = racer->progress.roadNode;
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    const CAILaneLink *lanePair = &pts[racer->progress.roadNode];     // this lane point and the next (lanePair[1])
    CVec4 &prev = racer->progress.LastDriveDir();
    unsigned ptA = lanePair[0].m_a, ptB = lanePair[1].m_a;
    prev.v = racer->progress.DriveDir().v;
    if (!AiIsZero(prev) && AngleBetween(&racer->progress.Driver().m_wantedDir, &prev) > g_aiTuning.m_maxDesDirAngleChangeOOR) {
        CVec4 want;
        want.v = racer->progress.Driver().m_wantedDir.v;
        CVec4 sideways;
        sideways = Vec4Cross(racer->progress.LastDriveDir(), g_vecUp);
        float side = sideways.Dot(want);
        CMatrix rot;
        if (side > 0.0f)
            rot = CMatrix::Rotation(g_vecUp, 0.0f - g_aiTuning.m_maxDesDirAngleChangeOOR);
        else
            rot = CMatrix::Rotation(g_vecUp, g_aiTuning.m_maxDesDirAngleChangeOOR);
        racer->progress.DriveDir().v = TransformPoint(rot, racer->progress.LastDriveDir()).v;
    } else {
        racer->progress.DriveDir().v = racer->progress.Driver().m_wantedDir.v;
    }
    CVec4 dir = Vec4Sub(((const CVec4 *)g_trackDataTables[4])[ptB], ((const CVec4 *)g_trackDataTables[4])[ptA]);   // must be used again below as the outward vector of a lane edge
    AiNormalise(dir);
    carMatrix.row[2].v = racer->progress.DriveDir().v;
    carMatrix.row[2].y = carMatrix.row[2].y + dir.y;
    CVec4 &pos = carMatrix.row[3];
    pos.y = (pos.y - racer->progress.roadHeight) + racer->progress.car->m_wheels[0].m_radius;
    carMatrix.row[1].v = g_vecUp.v;
    carMatrix.row[0].v = Vec4Cross(carMatrix.row[1], carMatrix.row[2]).v;
    AiNormalise(carMatrix.row[0]);
    carMatrix.row[1].v = Vec4Cross(carMatrix.row[2], carMatrix.row[0]).v;
    AiNormalise(carMatrix.row[1]);
    carMatrix.row[3] += racer->progress.DriveDir() * (racer->progress.car->m_speed * g_frameTime);
    // Off a blocked lane, to the one beside it.
    {
        unsigned short n = node;
        unsigned short cnt = 1;
        CRoadTrack *track = seg->m_track;
        do {
            cnt--;
            if ((track->m_nodes[n].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
                CRoadSeg *homeSeg = racer->progress.roadSegment;
                node = racer->progress.roadNode;
                seg = homeSeg->FollowLink((unsigned short *)&node, 0);
                if (!seg) {
                    node = racer->progress.roadNode;
                    seg = homeSeg->FollowLink((unsigned short *)&node, 1);
                    if (!seg)
                        seg = homeSeg;
                }
                break;
            }
            n++;
            if (n >= track->m_count) {
                if (!track->m_loops)
                    break;
                n = 0;
            }
        } while (cnt);
    }
    // Back inside where the lane has no drivable one beside it: half a car's width from its edge.
    seg = WalkDrivableLanesToFindPosition(0, seg, (unsigned short *)&node, (CWorldPos *)&carMatrix.row[3]);
    unsigned flags = ((CAILaneView *)seg)->SideFlags(&carMatrix.row[3], node, racer->progress.carWidth * -0.5f);
    CRoadTrack *track;                  // must be a local kept over ClearAhead
    if (flags & OUTSIDE_SIDE0) {
        track = seg->m_track;
        const CRoadNode *link = &track->m_nodes[node];
        if (link->m_seg[0] == 0xFF || !g_roadSegs[link->m_seg[0]].m_track->ClearAhead(link->m_next[0], 1)) {
            ((CAILaneView *)seg)->OutwardLeft(node, &dir);
            AiNormalise(dir);
            carMatrix.row[3] += dir * (0.0f - (racer->progress.carWidth * 0.5f + dir.Dot(Vec4Sub(carMatrix.row[3], ((const CVec4 *)g_trackDataTables[4])[((const unsigned short *)track->m_points)[node * 2]]))));
            goto placed;
        }
    }
    if (flags & OUTSIDE_SIDE1) {
        unsigned n = node;
        track = seg->m_track;
        const CRoadNode *link = &track->m_nodes[node];
        if (link->m_seg[1] == 0xFF || !g_roadSegs[link->m_seg[1]].m_track->ClearAhead(link->m_next[1], 1)) {
            ((CAILaneView *)seg)->OutwardRight(node, &dir);
            AiNormalise(dir);
            carMatrix.row[3] += dir * (0.0f - (racer->progress.carWidth * 0.5f + dir.Dot(Vec4Sub(carMatrix.row[3], ((const CVec4 *)g_trackDataTables[4])[((const unsigned short *)track->m_points)[n * 2 + 1]]))));
        }
    }
placed:
    carMatrix.Orthonormalise();
    SetCarMatrix((CB3CollidingBody *)racer->progress.car, &carMatrix);
    CCarEntity *car = racer->progress.car;
    float diff = car->m_speed - racer->progress.Driver().m_desiredSpeed;
    float fallLimit = g_aiTuning.m_outRangeSpeedDecreaseRate;
    float riseLimit = car->m_maxSpeedInBoost * 0.0010309279f;
    if (diff > fallLimit) {
        ((CVehicle *)car)->SetForwardSpeed(car->m_speed - fallLimit);
    } else if (diff < 0.0f - riseLimit) {
        ((CVehicle *)car)->SetForwardSpeed(car->m_speed + riseLimit);
    } else {
        ((CVehicle *)car)->SetForwardSpeed(racer->progress.Driver().m_desiredSpeed);
    }
}

// FUNCTION: 0x00171100 ?PrepareSound@CB3AICar@@UAE_NXZ
// Claims an AI engine voice (as the shared CB3NetworkCar::PrepareSound does) and starts it; nothing to do
// until a track is chosen.
bool CB3AICar::PrepareSound()
{
    CB3NetworkCar *car = (CB3NetworkCar *)this;
    if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)   // the order of the two must stay
        return true;
    if (car->m_voice == 0) {
        CVehicleAudioAI *found = 0;
        if (g_session != &g_carViewer && g_session != &g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!set->m_ai[i].m_inUse) {
                    set->m_ai[i].m_inUse = true;
                    found = &set->m_ai[i];
                    goto have;
                }
            }
        }
        found = 0;
    have:
        car->m_voice = found;
    }
    CVehicleAudioAI *v = car->m_voice;
    if (v) {
        CgsID id = *(CgsID *)&car->m_carIdLo;
        return v->Init(id, car->m_slot);
    }
    return true;
}

// FUNCTION: 0x001711b0
// Tracks which checkpoint the car comes to. While the car's slice moves by one at most: when it is at nextCheckpoint, stores the time
// since the one before in checkpointTimes and goes on to the next one of the lap. After a jump, or at the start: takes the last
// checkpoint before the position and does the same at once.
void CB3AICar::UpdateAICheckpoint()
{
    CRacer *r = RacerOf(this);
    if (!TrackData() || !TrackData()->numCheckpoints)
        return;
    int pos = r->progress.lastSlice;
    int diff;
    if (pos > r->progress.slice)
        diff = AbsInt(pos - TrackData()->numSplits - r->progress.slice);
    else
        diff = AbsInt(pos - r->progress.slice);
    if (r->progress.nextCheckpoint != -1 && diff <= 1) {
        if (TrackData()->checkpoints[r->progress.nextCheckpoint].slice != r->progress.slice)
            goto done;
    } else {
        for (unsigned i = 0; i < TrackData()->numCheckpoints; i++) {
            if (TrackData()->checkpoints[i].slice < r->progress.slice)
                r->progress.nextCheckpoint = (signed char)i;
        }
        if (r->progress.nextCheckpoint == -1)
            goto done;
    }
    {
        int slot = r->progress.nextCheckpoint;
        r->progress.checkpointTimes[slot] = r->progress.time - r->progress.lastCheckpointTime;
        r->progress.lastCheckpointTime = r->progress.time;
        r->progress.nextCheckpoint = (signed char)((unsigned)(r->progress.nextCheckpoint + 1) % TrackData()->numCheckpoints);
    }
done:
    r->progress.lastSlice = (unsigned short)r->progress.slice;
}

// FUNCTION: 0x001712e0
// Checks how far the car has sunk below the road (its height minus the road's at the planner's place along and across the lane, less
// the radius of its wheels): down to 1 m below the slice is remembered (lastGoodSlice); more than 5 m below for 60 frames and
// the driver is put back (0x1714F0). acrossShare is 0 at the lane's left edge, but here it leads from the right edge (rightPoint,
// nextRight) to the left one (leftPoint, nextLeft): probably a mistake in the original, which only shows on a banked road.
// Must stay: the order in which n, pts, lanePair, the four points, leftHeight and rightHeight are declared, and lanePair as a pointer.
void CB3AICar::CheckSunkBelowRoad()
{
    CRacer *racer = RacerOf(this);
    if (racer->progress.roadSegment && racer->progress.roadNode != 0xFFFF && (unsigned short)m_planner.m_node != 0xFFFF) {
        unsigned n = racer->progress.roadNode;
        const CAILaneLink *pts = (const CAILaneLink *)racer->progress.roadSegment->m_track->m_points;
        const CAILaneLink *lanePair = &pts[n];         // this lane point and the next (lanePair[1])
        unsigned leftPoint = lanePair[0].m_a, nextLeft = lanePair[1].m_a, rightPoint = lanePair[0].m_b, nextRight = lanePair[1].m_b;
        float alongShare = ClampF(m_planner.m_carAlong, 0.0f, 1.0f);
        float acrossShare = ClampF(m_planner.CarAcrossShare(), 0.0f, 1.0f);
        const CVec4 *points = (const CVec4 *)g_trackDataTables[4];
        float leftHeight = points[leftPoint].y;
        float rightHeight = points[rightPoint].y;
        float rightEdge = (points[nextRight].y - rightHeight) * alongShare + rightHeight;
        float leftEdge = (points[nextLeft].y - leftHeight) * alongShare + leftHeight;
        float roadY = (leftEdge - rightEdge) * acrossShare + rightEdge;
        racer->progress.roadHeight = racer->Position().y - roadY;
        float diff = racer->progress.roadHeight - racer->progress.car->m_wheels[0].m_radius;
        if (diff > -krRoadDepthAllowed) {
            racer->progress.lastGoodSlice = (unsigned short)racer->progress.slice;
            racer->progress.framesBelowRoad = 0;
        } else if (-krRoadDepthSunk > diff) {
            if (++racer->progress.framesBelowRoad > 60) {
                ResetCarInSlice(racer->progress.lastGoodSlice - 8, 0, racer);
                racer->progress.framesBelowRoad = 0;
            }
        } else
            racer->progress.framesBelowRoad = 0;
        return;
    }
    racer->progress.roadHeight = 0.0f;
    racer->progress.lastGoodSlice = (unsigned short)racer->progress.slice;
    racer->progress.framesBelowRoad = 0;
}

// FUNCTION: 0x001714c0
// Takes a car without lives left out of the race, once its crash is over (called at 0x1708E4 by Update).
void CB3AICar::UpdateDead()
{
    if (!m_crashing && m_kind == RACERKIND_AI && m_active) {
        m_active = false;
        OnSetActive(0);
    }
}

extern void StopImmediately(CPlayerCar *car);       // 0x10A960 (src/vehicle/rigidbody.cpp)

// FUNCTION: 0x001714f0 ?ResetCarInSlice@@YAXHPAXPAUCRacer@@@Z
// Puts the AI driver at the road slice `value` (wrapped round the number of splits, or clamped on a point-to-point
// track): takes the node of that slice in the leftmost lane, clears the car's force accumulators and the steering
// state, replans, and re-places the car on the road. `carField` is the matrix to apply first, when given.
// The two tests `node > m_count` let node == m_count through, one past the last: probably a mistake of the original.
void ResetCarInSlice(int value, void *carField, CRacer *driver)
{
    if (carField)
        SetMasterMatrix((SMatHolder *)driver->progress.car, (const SMat4 *)carField);
    driver->progress.slice = value;
    if (value >= g_raceState.numSplits) {
        if (g_raceState.pointToPoint)
            driver->progress.slice = g_raceState.numSplits - 1;
        else
            driver->progress.slice = value % g_raceState.numSplits;
    }
    driver->progress.lastGoodSlice = (unsigned short)driver->progress.slice;
    CRoadSeg *seg = driver->progress.roadSegment;
    int node = driver->progress.roadNode;
    unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
    unsigned short next = seg->m_track->m_nodes[node].m_next[0];
    while (id != 0xFF) {
        seg = &g_roadSegs[id];
        node = next;
        id = seg->m_track->m_nodes[node].m_seg[0];
        next = seg->m_track->m_nodes[node].m_next[0];
    }
    int start = seg->m_track->m_nodes[node].m_slice;
    driver->progress.roadSegment = seg;
    int delta = driver->progress.slice - start;
    bool loops = seg->m_track->m_loops;
    node += delta;
    if (loops) {
        if (node < 0)
            node += seg->m_track->m_count;
        if (node > seg->m_track->m_count)
            node -= seg->m_track->m_count;
    } else {
        if (node < 0)
            node = 0;
        if (node > seg->m_track->m_count)
            node = seg->m_track->m_count - 1;
    }
    driver->progress.roadNode = (unsigned short)node;
    CCarEntity *car = driver->progress.car;
    car->m_force.v = _mm_setzero_ps();
    car->m_torque.v = _mm_setzero_ps();
    car->m_impulse.v = _mm_setzero_ps();
    car->m_angImpulse.v = _mm_setzero_ps();
    car->m_pushOut.v = _mm_setzero_ps();
    CB3AICar *a = (CB3AICar *)driver;
    a->m_driveDir.v = _mm_setzero_ps();
    a->m_lastDriveDir.v = _mm_setzero_ps();
    a->m_planner.Reset();
    CB3AICar::PutBackOnRoad(a, g_raceState.roadDirection);
    StopImmediately((CPlayerCar *)driver->progress.car);
}

// FUNCTION: 0x00171650
// Slot 8: the car comes into the race (`active` true: the AI clears its steering state and is put on the road) or leaves it
// (false: the car is moved 100 km below the track).
void CPlannedCar::OnSetActive(bool active)
{
    CB3AICar *car = (CB3AICar *)this;
    ((CB3NetworkCar *)this)->CB3NetworkCar::OnSetActive(active);
    if (active) {
        car->m_driveDir.v = _mm_setzero_ps();
        car->m_lastDriveDir.v = _mm_setzero_ps();
        car->m_planner.Reset();
        CB3AICar::PutBackOnRoad(car, g_raceState.roadDirection);
        car->m_skipNextUpdate = true;
        return;
    }
    SMat4 *m = (SMat4 *)car->m_matrix;
    m->r[3].y = -100000.0f;
    SetMasterMatrix((SMatHolder *)car->m_car, m);
}

// FUNCTION: 0x001716d0
// How far apart a and b are sideways: |(a - b) . left|, both flattened (the vector to a's left,
// used as-is when it has no horizontal length).
float CarGapOther(const CRacer *a, const CRacer *b)
{
    CVec4 diff = Vec4Sub(a->Position(), b->Position());
    CVec4 dir = a->Left();
    dir.y = 0.0f;
    diff.y = 0.0f;
    CVec4 u;
    if (!(LengthSq(dir) < kVec4ZeroLenSq)) {
        dir.Normalise();
        u = dir;
    } else
        u = a->Left();
    return Abs(diff.Dot(u));
}
