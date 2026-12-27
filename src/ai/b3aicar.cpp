// CB3AICar (vtable 0x3B1204): a computer driver's car: its update, the simple movement while it is far away, and putting it
// back on the road. Names are placeholders.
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
#include "ai/aidriver.h"
#include "game/racers.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "ai/aigaps.h"
#include "ai/airoad.h"
#include "ai/aicar.h"
#include "vehicle/vehiclesim.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include "debug/entitymgr.h"
#include "core/maths.h"
#include <string.h>
#include "world/worldenv.h"
#include "core/matrix.h"
#include "vehicle/vtcar.h"
#include "fx/fxtypes.h"
#include "physics/cardamage.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
extern const float g_k3A2928;                            // 0x003A2928 100.0f (aituning.cpp: the copy all code reads)
#define krFarGap g_k3A2928
const float krFarthestGap = 200.0f;
const float krFullPace    = 1.0f;
const float krFastGap     = 75.0f;
const float krMediumGap   = 70.0f;
const float krStartGap    = 50.0f;
const float krGapAhead    = 1.0f;
const float krGapBehind   = 5.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants469(float r) { return r * krFarGap + r * krFarthestGap + r * krFullPace + r * krFastGap + r * krMediumGap; }

// CRaceState +0x16 (0x0073A19A), still inside pad15 in game/racers.h: the direction the road is driven in.
static inline bool RaceState16() { return *((bool *)&g_raceState + 0x16); }

// The road position of the AI driver (+0x18C4 segment, +0x18C8 node), as 0x1709F0 reads it.
struct CAIDriverRoadView
{
    char           pad00[0x18C4];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
};
extern void __stdcall RepositionCarInLane(CB3PlayerCar *self);     // 0x18E3E0 (vehiclemodel.cpp)

// The driver fields Update (0x170820) touches.
struct CAIDriverUpdateView
{
    char           pad00[0x16C8];
    int            m_livesLeft;              // +0x16C8
    char           pad16CC[0x18C4 - 0x16CC];
    CRoadSeg      *m_seg;               // +0x18C4
    char           pad18C8[0x18D0 - 0x18C8];
    int            m_slice;              // +0x18D0
    char           pad18D4[0x1904 - 0x18D4];
    int            m_framesOffRoad;              // +0x1904
    char           pad1908[0x1BE4 - 0x1908];
    float          m_oncomingWait;              // +0x1BE4
    float          m_oncomingTimeLeft;              // +0x1BE8
    char           pad1BEC[4];
    bool           m_oncomingAllowed;              // +0x1BF0
    char           pad1BF1[0x2440 - 0x1BF1];
    void          *m_car;               // +0x2440
    char           pad2444[0x244C - 0x2444];
    float          m_roadHeight;              // +0x244C
    char           pad2450[0x245A - 0x2450];
    unsigned short m_lastGoodSlice;              // +0x245A
    char           pad245C[2];
    bool           m_skipNextUpdate;              // +0x245E
    char           pad245F;
    int            m_framesBelowRoad;              // +0x2460
};
extern void ResetCarInSlice(int value, void *carField, CRacer *driver);    // 0x1714F0 (below)
// Only slot 9 is called (jmp [vtable+0x24]); never instantiated, so no vtable is emitted.
struct CAIDriverSlotView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
};

// What Prepare (0x1706A0) reads off the session: the object at +0x1B8 whose vtable slot 14 returns a car.
// Never instantiated, so no vtable is emitted.
struct CSessionSlotObj
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5(); virtual void S6(); virtual void S7(); virtual void S8(); virtual void S9();
    virtual void S10(); virtual void S11(); virtual void S12(); virtual void S13();
    virtual CRacer *GetAIMode();
};
struct CSnapSessionView
{
    char             pad00[0x1B8];
    CSessionSlotObj *m_obj;             // +0x1B8
};

// The driver fields Prepare (0x1706A0) sets up.
struct CAIDriverStartView
{
    char           pad00[0x50];
    SCarPartModel *m_model;             // +0x50 the car's model (SCarDefinition::model)
    char           pad54[0x19E0 - 0x54];
    float          m_checkpointTimes[8];           // +0x19E0
    char           pad1A00[0x1BE4 - 0x1A00];
    float          m_oncomingWait;              // +0x1BE4
    float          m_oncomingTimeLeft;              // +0x1BE8
    float          m_driftCornerSpeed;              // +0x1BEC
    unsigned char  m_oncomingAllowed;              // +0x1BF0
    char           pad1BF1;
    unsigned char  m_1bf2;              // +0x1BF2
    char           pad1BF3[0x213C - 0x1BF3];
    float          m_213c;              // +0x213C
    char           pad2140[0x2444 - 0x2140];
    float          m_carWidth;              // +0x2444
    float          m_carLength;              // +0x2448
    float          m_roadHeight;              // +0x244C
    CRacer        *m_attackMode;              // +0x2450
    float          m_lastCheckpointTime;              // +0x2454
    unsigned short m_lastSlice;              // +0x2458
    unsigned short m_lastGoodSlice;              // +0x245A
    signed char    m_nextCheckpoint;              // +0x245C
    bool           m_crashProtected;              // +0x245D
    bool           m_skipNextUpdate;              // +0x245E
    char           pad245F;
    int            m_framesBelowRoad;              // +0x2460
    int            m_loadState;              // +0x2464
};

// FUNCTION: 0x001706a0 ?Prepare@CB3AICar@@UAE_NXZ
// Loads the model, then (once a race is set up) resets the driver's steering state and the
// lane/boost tuning. Returns false if the model failed or the planner could not start.
bool CB3AICar::Prepare()
{
    if (!((CB3RaceCar *)this)->CB3RaceCar::Prepare())
        return false;
    if ((g_raceState.f10 | g_raceState.f0c) == 0)
        goto done;
    CAIDriverStartView *v = (CAIDriverStartView *)this;
    switch (m_loadState) {
    case 1:
    case 0x18:
        m_loadState = 0x17;
    case 0x17:
        break;
    default:
        goto done;
    }
    m_driveDir.v = _mm_setzero_ps();
    m_lastDriveDir.v = _mm_setzero_ps();
    v->m_skipNextUpdate = false;
    v->m_crashProtected = false;
    v->m_carLength = v->m_model->anchorA.z - v->m_model->anchorB.z;
    v->m_carWidth = v->m_model->anchorA.x - v->m_model->anchorB.x;
    v->m_roadHeight = 0.0f;
    v->m_nextCheckpoint = -1;
    v->m_framesBelowRoad = 0;
    v->m_lastCheckpointTime = 0.0f;
    v->m_lastSlice = 0xFFFF;
    v->m_lastGoodSlice = 0xFFFF;
    // Must be cleared byte by byte.
    for (int i = 0; i < 0x20; i++)
        ((unsigned char *)v->m_checkpointTimes)[i] = 0;
    CSessionSlotObj *obj = ((CSnapSessionView *)g_session)->m_obj;
    if (obj)
        v->m_attackMode = obj->GetAIMode();
    else
        v->m_attackMode = 0;
    if (!((CB3AIDriver *)&m_planner)->Prepare())
        return false;
    v->m_213c = 20.0f;
    v->m_oncomingWait = krStartGap;
    v->m_oncomingTimeLeft = 0.0f;
    v->m_1bf2 = 1;
    v->m_oncomingAllowed = 0;
    v->m_driftCornerSpeed = 170.0f;
done:
    return true;
}

// FUNCTION: 0x00170820
// Per-frame driver update: runs the two-phase (down, then up) timer pair at +0x1BE4/+0x1BE8, steps the shared model,
// then, once the car is on the road and the driver is active, keeps the spline position (rebasing the car when the
// position drifts past 200) and runs the planner; a driver that is not flagged finished re-enters slot 9.
void CB3AICar::Update()
{
    CAIDriverUpdateView *v = (CAIDriverUpdateView *)this;
    if (v->m_oncomingAllowed) {
        v->m_oncomingTimeLeft -= g_frameTime;
        if (v->m_oncomingTimeLeft < 0.0f) {
            v->m_oncomingAllowed = false;
            v->m_oncomingWait = krStartGap;
        }
    } else {
        v->m_oncomingWait -= g_frameTime;
        if (v->m_oncomingWait < 0.0f) {
            v->m_oncomingAllowed = true;
            v->m_oncomingTimeLeft = krStartGap;
        }
    }
    CB3RaceCar::Update();
    if (!v->m_seg || !v->m_car || !m_active)
        return;
    if (v->m_skipNextUpdate) {
        v->m_skipNextUpdate = false;
        return;
    }
    if (v->m_livesLeft == 0) {
        UpdateDead();
        return;
    }
    UpdateAICheckpoint();
    if (v->m_framesOffRoad > 200) {
        ResetCarInSlice(v->m_lastGoodSlice - 8, 0, (CRacer *)this);
        ((CVehicle *)v->m_car)->SetForwardSpeed(g_aiTuning.m_minSpeedMps * 0.44704f);
        v->m_framesOffRoad = 0;
        v->m_framesBelowRoad = 0;
        return;
    }
    if (!m_crashing) {
        ((CB3AIDriver *)&m_planner)->Update();
        CheckSunkBelowRoad();
        if (!((CAIDriver *)this)->IsCarFlag1550())
            ((CAIDriverSlotView *)this)->S9();
        return;
    }
    v->m_lastGoodSlice = (unsigned short)v->m_slice;
    v->m_roadHeight = 0.0f;
    v->m_framesBelowRoad = 0;
}

// FUNCTION: 0x00170990
void CB3AICar::Release()
{
    m_checkpoint = 0xFF;
    ReleaseBase();
    m_loadState = 0x18;
}

// FUNCTION: 0x001709b0
void CB3AICar::StopCrashing()
{
    PutBackOnRoad(this, RaceState16());
    m_crashing = false;
    m_stoppedCrashing = true;
    m_driveDir.v = _mm_setzero_ps();
    m_lastDriveDir.v = _mm_setzero_ps();
    m_planner.Reset();
}

// FUNCTION: 0x001709f0 ?PutBackOnRoad@CB3AICar@@SGXPAV1@_N@Z
// Puts the car back on the road after a restart: walks the road links (link 1 when `toPoint`, else link 0) to the
// end of the road, then searches backwards from three nodes before it for the first free node (FindFreeRoadNode
// stores it in the driver's +0x18C4/+0x18C8) and re-bases the model there (0x18E3E0).
void __stdcall CB3AICar::PutBackOnRoad(CB3AICar *d, bool toPoint)
{
    CAIDriverRoadView *v = (CAIDriverRoadView *)d;
    CRoadSeg *seg = v->m_seg;
    if (!seg)
        return;
    int side = toPoint != 0;
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned short *pnode = &v->m_node;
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
    CRoadSeg **pseg = &v->m_seg;
    bool ok = seg->FindFreeRoadNode(node, (CRacer *)d, toPoint, pseg, pnode) ? true : found;
    int start = node;
    while (!ok) {
        node--;
        if (node < 0) {
            if (seg->m_track->m_loops)
                node += seg->m_track->m_count;
            else
                node = start;
        }
        if (seg->FindFreeRoadNode(node, (CRacer *)d, toPoint, pseg, pnode) || node == start)
            break;
    }
    if ((*pseg)->m_track->m_nodes[*pnode].m_flags & 0xC0)
        RepositionCarInLane((CB3PlayerCar *)d);
    else
        RepositionCarInLane((CB3PlayerCar *)d);
}

// The spline table g_pickupState[0] points at (as 0x1711B0 reads it): a length at +0x8, the entry count at +0x10
// and 16-byte entries from +0x30 whose first word is the entry's position.
struct CAISplineEntry { unsigned short m_pos; char pad02[14]; };
struct CAISplineTable
{
    char            pad00[8];
    int             m_numSlices;
    char            pad0c[4];
    unsigned        m_count;            // +0x10
    char            pad14[0x30 - 0x14];
    CAISplineEntry  m_e[1];             // +0x30
};
// The driver fields 0x1711B0 touches.
struct CAIDriverSplineView
{
    char            pad00[0x10DC];
    float           m_time;             // +0x10DC
    char            pad10E0[0x18D0 - 0x10E0];
    int             m_slice;             // +0x18D0
    char            pad18D4[0x19E0 - 0x18D4];
    float           m_checkpointTimes[8];          // +0x19E0
    char            pad1A00[0x2454 - 0x1A00];
    float           m_lastCheckpointTime;             // +0x2454
    unsigned short  m_lastSlice;             // +0x2458
    char            pad245A[2];
    signed char     m_nextCheckpoint;             // +0x245C
};

static inline CAISplineTable *SplineTable() { return (CAISplineTable *)g_pickupState[0]; }
// The driver fields Func_170B30 touches: the model matrix (rows right, up, at, position) at +0x10, the road
// position, the wanted direction and its previous value, and the car (the tuning/physics object at +0x2440).
struct CAIMoveCar
{
    char  pad00[0xBC];
    float m_speed;                         // +0xBC
    char  padC0[0x870 - 0xC0];
    float m_wheelRadius;                        // +0x870
    char  pad874[0x13D4 - 0x874];
    float m_maxSpeedInBoost;                       // +0x13D4
};
struct CAIDriverMoveView
{
    char           pad00[0x10];
    CMatrix        m_mat;               // +0x10
    char           pad50[0x18C4 - 0x50];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char           pad18CA[0x19C0 - 0x18CA];
    CVec4          m_driveDir;              // +0x19C0 direction
    CVec4          m_lastDriveDir;              // +0x19D0 previous direction
    char           pad19E0[0x21B0 - 0x19E0];
    CVec4          m_wantedDir;              // +0x21B0 desired direction
    char           pad21C0[0x23C4 - 0x21C0];
    float          m_desiredSpeed;              // +0x23C4
    char           pad23C8[0x2440 - 0x23C8];
    CAIMoveCar    *m_car;               // +0x2440
    float          m_carWidth;              // +0x2444
    char           pad2448[0x244C - 0x2448];
    float          m_roadHeight;              // +0x244C
};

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
// Must stay: v->m_node read a second time for `p`, seg->m_track read again in the edge arms, one Rotation call per arm.
void CPlannedCar::UpdateOutOfRange()
{
    CAIDriverMoveView *v = (CAIDriverMoveView *)this;
    CMatrix &m = v->m_mat;
    CRoadSeg *seg = v->m_seg;
    unsigned short node = v->m_node;
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    const CAILaneLink *p = &pts[v->m_node];     // this lane point and the next (p[1])
    CVec4 &prev = v->m_lastDriveDir;
    unsigned p0 = p[0].m_a, p1 = p[1].m_a;
    prev.v = v->m_driveDir.v;
    if (!AiIsZero(prev) && AngleBetween(&v->m_wantedDir, &prev) > g_aiTuning.m_maxDesDirAngleChangeOOR) {
        CVec4 want;
        want.v = v->m_wantedDir.v;
        CVec4 c;
        c = Vec4Cross(v->m_lastDriveDir, g_vecUp);
        float side = c.Dot(want);
        CMatrix rot;
        if (side > 0.0f)
            rot = CMatrix::Rotation(g_vecUp, 0.0f - g_aiTuning.m_maxDesDirAngleChangeOOR);
        else
            rot = CMatrix::Rotation(g_vecUp, g_aiTuning.m_maxDesDirAngleChangeOOR);
        v->m_driveDir.v = TransformPoint(rot, v->m_lastDriveDir).v;
    } else {
        v->m_driveDir.v = v->m_wantedDir.v;
    }
    CVec4 dir = Vec4Sub(((const CVec4 *)g_pickupState[4])[p1], ((const CVec4 *)g_pickupState[4])[p0]);   // must be used again below as the lane's right vector
    AiNormalise(dir);
    m.row[2].v = v->m_driveDir.v;
    m.row[2].y = m.row[2].y + dir.y;
    CVec4 &pos = m.row[3];
    pos.y = (pos.y - v->m_roadHeight) + v->m_car->m_wheelRadius;
    m.row[1].v = g_vecUp.v;
    m.row[0].v = Vec4Cross(m.row[1], m.row[2]).v;
    AiNormalise(m.row[0]);
    m.row[1].v = Vec4Cross(m.row[2], m.row[0]).v;
    AiNormalise(m.row[1]);
    m.row[3] += v->m_driveDir * (v->m_car->m_speed * g_frameTime);
    {
        unsigned short n = node;
        unsigned short cnt = 1;
        CRoadTrack *track = seg->m_track;
        do {
            cnt--;
            if ((track->m_nodes[n].m_flags & 7) == 5) {
                CRoadSeg *s = v->m_seg;
                node = v->m_node;
                seg = s->FollowLink((unsigned short *)&node, 0);
                if (!seg) {
                    node = v->m_node;
                    seg = s->FollowLink((unsigned short *)&node, 1);
                    if (!seg)
                        seg = s;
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
    seg = KeyLookupSeg(0, seg, (unsigned short *)&node, (CKeyCtx *)&m.row[3]);
    unsigned flags = ((CAILaneView *)seg)->SideFlags(&m.row[3], node, v->m_carWidth * -0.5f);
    CRoadTrack *track;                  // must be a local kept over ClearAhead
    if (flags & 1) {
        track = seg->m_track;
        const CRoadNode *nd = &track->m_nodes[node];
        if (nd->m_seg[0] == 0xFF || !g_roadSegs[nd->m_seg[0]].m_track->ClearAhead(nd->m_next[0], 1)) {
            ((CAILaneView *)seg)->Right0(node, &dir);
            AiNormalise(dir);
            m.row[3] += dir * (0.0f - (v->m_carWidth * 0.5f + dir.Dot(Vec4Sub(m.row[3], ((const CVec4 *)g_pickupState[4])[((const unsigned short *)track->m_points)[node * 2]]))));
            goto placed;
        }
    }
    if (flags & 2) {
        unsigned n = node;
        track = seg->m_track;
        const CRoadNode *nd = &track->m_nodes[node];
        if (nd->m_seg[1] == 0xFF || !g_roadSegs[nd->m_seg[1]].m_track->ClearAhead(nd->m_next[1], 1)) {
            ((CAILaneView *)seg)->Right1(node, &dir);
            AiNormalise(dir);
            m.row[3] += dir * (0.0f - (v->m_carWidth * 0.5f + dir.Dot(Vec4Sub(m.row[3], ((const CVec4 *)g_pickupState[4])[((const unsigned short *)track->m_points)[n * 2 + 1]]))));
        }
    }
placed:
    m.Orthonormalise();
    SetCarMatrix((CB3CollidingBody *)v->m_car, &m);
    CAIMoveCar *car = v->m_car;
    float diff = car->m_speed - v->m_desiredSpeed;
    float lim = g_aiTuning.m_outRangeSpeedDecreaseRate;
    float k = car->m_maxSpeedInBoost * 0.0010309279f;
    if (diff > lim) {
        ((CVehicle *)car)->SetForwardSpeed(car->m_speed - lim);
    } else if (diff < 0.0f - k) {
        ((CVehicle *)car)->SetForwardSpeed(car->m_speed + k);
    } else {
        ((CVehicle *)car)->SetForwardSpeed(v->m_desiredSpeed);
    }
}

// The in-use flag at +0xC5 of an AI engine voice (as in vehiclemodel.cpp).
struct CAIVoiceFlag
{
    char pad00[0xC5];
    bool m_inUse;
    char pad_c6[0x168 - 0xC6];
};

// FUNCTION: 0x00171100 ?PrepareSound@CB3AICar@@UAE_NXZ
// Claims an AI engine voice (as the shared CB3NetworkCar::PrepareSound does) and starts it; nothing to do
// until the race counters are set.
bool CB3AICar::PrepareSound()
{
    CB3NetworkCar *car = (CB3NetworkCar *)this;
    if ((g_raceState.f10 | g_raceState.f0c) == 0)   // the order of the two must stay
        return true;
    if (car->m_voice == 0) {
        CVehicleAudioAI *found = 0;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_frontEnd) {
            CVehicleAudioSet *set = &g_vehicleAudioMgr.m_set;
            for (unsigned i = 0; i < 5; i++) {
                if (!((CAIVoiceFlag *)&set->m_ai[i])->m_inUse) {
                    ((CAIVoiceFlag *)&set->m_ai[i])->m_inUse = true;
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
// Tracks which spline entry the car is at: if the car's position (+0x18D0) has not moved on from the remembered
// entry (+0x245C) by more than one, keep it, else search for the last entry before the position; when the entry is
// valid store the float change (+0x10DC - +0x2454) at +0x19E0[entry] and advance the entry round the table.
void CB3AICar::UpdateAICheckpoint()
{
    CAIDriverSplineView *v = (CAIDriverSplineView *)this;
    if (!SplineTable() || !SplineTable()->m_count)
        return;
    int pos = v->m_lastSlice;
    int diff;
    if (pos > v->m_slice)
        diff = AbsInt(pos - SplineTable()->m_numSlices - v->m_slice);
    else
        diff = AbsInt(pos - v->m_slice);
    if (v->m_nextCheckpoint != -1 && diff <= 1) {
        if (SplineTable()->m_e[v->m_nextCheckpoint].m_pos != v->m_slice)
            goto done;
    } else {
        for (unsigned i = 0; i < SplineTable()->m_count; i++) {
            if (SplineTable()->m_e[i].m_pos < v->m_slice)
                v->m_nextCheckpoint = (signed char)i;
        }
        if (v->m_nextCheckpoint == -1)
            goto done;
    }
    {
        int slot = v->m_nextCheckpoint;
        v->m_checkpointTimes[slot] = v->m_time - v->m_lastCheckpointTime;
        v->m_lastCheckpointTime = v->m_time;
        v->m_nextCheckpoint = (signed char)((unsigned)(v->m_nextCheckpoint + 1) % SplineTable()->m_count);
    }
done:
    v->m_lastSlice = (unsigned short)v->m_slice;
}

// The driver fields 0x1712E0 touches (the road position, the lane fraction and the progress counters).
struct CAIDriverFollowView
{
    char           pad00[0x44];
    float          m_posY;                // +0x44 height of the car
    char           pad48[0x18C4 - 0x48];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char           pad18CA[6];
    unsigned short m_slice;              // +0x18D0
    char           pad18D2[0x1BD8 - 0x18D2];
    unsigned short m_plannerNode;              // +0x1BD8 (0xFFFF = none)
    char           pad1BDA[6];
    float          m_carAcross;              // +0x1BE0
    char           pad1BE4[0x2440 - 0x1BE4];
    CAIMoveCar    *m_car;               // +0x2440
    char           pad2444[0x244C - 0x2444];
    float          m_roadHeight;              // +0x244C
    char           pad2450[0x245A - 0x2450];
    unsigned short m_lastGoodSlice;              // +0x245A
    char           pad245C[4];
    int            m_framesBelowRoad;              // +0x2460
};

// FUNCTION: 0x001712e0
// Checks how far the car has sunk below the road point it is following (the height of the point at the planner's
// distance and the lane fraction minus the car's height, relative to the car's own offset +0x870): above the
// threshold the progress is remembered (+0x245A), far below it for long enough the driver is put back (0x1714F0).
// Must stay: the order in which n, pts, p, a, c, b, d, ya and yb are declared, and `p` as a pointer.
void CB3AICar::CheckSunkBelowRoad()
{
    CAIDriverFollowView *v = (CAIDriverFollowView *)this;
    if (v->m_seg && v->m_node != 0xFFFF && v->m_plannerNode != 0xFFFF) {
        unsigned n = v->m_node;
        const CAILaneLink *pts = (const CAILaneLink *)v->m_seg->m_track->m_points;
        const CAILaneLink *p = &pts[n];         // this lane point and the next (p[1])
        unsigned a = p[0].m_a, c = p[1].m_a, b = p[0].m_b, d = p[1].m_b;
        float t1 = ClampF(v->m_carAcross, 0.0f, 1.0f);
        float t2 = ClampF(m_planner.DistanceToCarSegFwd(), 0.0f, 1.0f);
        const CVec4 *T = (const CVec4 *)g_pickupState[4];
        float ya = T[a].y;
        float yb = T[b].y;
        float bd = (T[d].y - yb) * t1 + yb;
        float ac = (T[c].y - ya) * t1 + ya;
        float y = (ac - bd) * t2 + bd;
        v->m_roadHeight = v->m_posY - y;
        float diff = v->m_roadHeight - v->m_car->m_wheelRadius;
        if (diff > -krGapAhead) {
            v->m_lastGoodSlice = v->m_slice;
            v->m_framesBelowRoad = 0;
        } else if (-krGapBehind > diff) {
            if (++v->m_framesBelowRoad > 60) {
                ResetCarInSlice(v->m_lastGoodSlice - 8, 0, (CRacer *)this);
                v->m_framesBelowRoad = 0;
            }
        } else
            v->m_framesBelowRoad = 0;
        return;
    }
    v->m_roadHeight = 0.0f;
    v->m_lastGoodSlice = v->m_slice;
    v->m_framesBelowRoad = 0;
}

// FUNCTION: 0x001714c0
// Caller 0x1708E4 (Update) calls this before 0x1711B0.
void CB3AICar::UpdateDead()
{
    if (!m_crashing && m_kind == 1 && m_active) {
        m_active = false;
        OnSetActive(0);
    }
}

// The driver fields 0x1714F0 touches, and the car's force accumulators it clears.
struct CAICarForces
{
    char  pad00[0xF0];
    CVec4 m_impulse, m_angImpulse, m_force, m_torque, m_pushOut; // +0xF0..+0x13F
};
struct CAIDriverPlaceView
{
    char           pad00[0x18C4];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    char           pad18CA[6];
    int            m_slice;              // +0x18D0
    char           pad18D4[0x2440 - 0x18D4];
    CAICarForces  *m_car;               // +0x2440
    char           pad2444[0x245A - 0x2444];
    short          m_lastGoodSlice;              // +0x245A
};
extern void StopImmediately(CPlayerCar *car);       // 0x10A960 (src/vehicle/rigidbody.cpp)

// FUNCTION: 0x001714f0 ?ResetCarInSlice@@YAXHPAXPAUCRacer@@@Z
// Puts the AI driver at spline position `value` (wrapped round the lap count, or clamped on a point-to-point
// track): re-bases the road node by the change in position, clears the car's force accumulators and the steering
// state, replans, and re-places the car on the road. `carField` is the matrix to apply first, when given.
void ResetCarInSlice(int value, void *carField, CRacer *driver)
{
    CAIDriverPlaceView *d = (CAIDriverPlaceView *)driver;
    if (carField)
        SetMasterMatrix((SMatHolder *)d->m_car, (const SMat4 *)carField);
    d->m_slice = value;
    if (value >= g_raceState.numSplits) {
        if (g_raceState.pointToPoint)
            d->m_slice = g_raceState.numSplits - 1;
        else
            d->m_slice = value % g_raceState.numSplits;
    }
    d->m_lastGoodSlice = (short)d->m_slice;
    CRoadSeg *seg = d->m_seg;
    int node = d->m_node;
    unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
    unsigned short next = seg->m_track->m_nodes[node].m_next[0];
    while (id != 0xFF) {
        seg = &g_roadSegs[id];
        node = next;
        id = seg->m_track->m_nodes[node].m_seg[0];
        next = seg->m_track->m_nodes[node].m_next[0];
    }
    int start = *(short *)&seg->m_track->m_nodes[node];
    d->m_seg = seg;
    int delta = d->m_slice - start;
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
    d->m_node = (unsigned short)node;
    CAICarForces *car = d->m_car;
    car->m_impulse.v = _mm_setzero_ps();
    car->m_angImpulse.v = _mm_setzero_ps();
    car->m_force.v = _mm_setzero_ps();
    car->m_torque.v = _mm_setzero_ps();
    car->m_pushOut.v = _mm_setzero_ps();
    CB3AICar *a = (CB3AICar *)driver;
    a->m_driveDir.v = _mm_setzero_ps();
    a->m_lastDriveDir.v = _mm_setzero_ps();
    a->m_planner.Reset();
    CB3AICar::PutBackOnRoad(a, RaceState16());
    StopImmediately((CPlayerCar *)d->m_car);
}

// FUNCTION: 0x00171650
// Slot 8: restart the (shared) vehicle model; on a restart the AI also clears its steering state,
// otherwise the car's matrix is reset (+0x10) and the car's master matrix is re-applied.
void CPlannedCar::OnSetActive(bool restart)
{
    CB3AICar *car = (CB3AICar *)this;
    ((CB3NetworkCar *)this)->CB3NetworkCar::OnSetActive(restart);
    if (restart) {
        car->m_driveDir.v = _mm_setzero_ps();
        car->m_lastDriveDir.v = _mm_setzero_ps();
        car->m_planner.Reset();
        CB3AICar::PutBackOnRoad(car, RaceState16());
        car->m_skipNextUpdate = true;
        return;
    }
    SMat4 *m = (SMat4 *)car->m_matrix;
    m->r[3].y = -100000.0f;
    SetMasterMatrix((SMatHolder *)car->m_car, m);
}

// FUNCTION: 0x001716d0
// How far apart a and b are sideways: |(a - b) . right|, both flattened (a's right vector,
// used as-is when it has no horizontal length).
float CarGapOther(const CCarEntity *a, const CCarEntity *b)
{
    CVec4 diff = Vec4Sub(a->m_world.row[3], b->m_world.row[3]);
    CVec4 dir = a->m_world.row[0];
    dir.y = 0.0f;
    diff.y = 0.0f;
    CVec4 u;
    if (!(LengthSq(dir) < kVec4ZeroLenSq)) {
        dir.Normalise();
        u = dir;
    } else
        u = a->m_world.row[0];
    return Abs(diff.Dot(u));
}
