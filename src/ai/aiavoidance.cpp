// How an AI driver avoids things: a map of 256 channels across the road (CB3AIAvoidanceMap) is filled with other cars,
// traffic and no-go zones, and CB3AIAvoidance picks the point to steer for and the speed from it.
extern const float krInvMoveTime;       // visible outside: aiavoidance.h's g_aiRiskScale
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/movetime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fardistance.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "core/rdataconst.h"
#include "ai/b3aicar.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/vehiclemodel.h"
#include "core/maths.h"
#include "core/conv.h"
#include "hud/playercars.h"
#include "ai/airoad.h"
#include "world/eventdata.h"
#include "race/flowrecord.h"
#include "core/normaliseone.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krFreeSpaceMargin = 0.2f;
const float krMinAvoidSpeed   = 50.0f;

extern int g_aiTotalMonitorId;                  // 0x003F72C4 (starts at -1)
extern int g_aiMonitorId;                  // 0x003F72C8
extern int g_aiCarMonitorId;                  // 0x003F72CC
extern int g_raceCarMonitorId;                  // 0x003F72D0
extern int g_aiDriverMonitorId;                  // 0x003F72D4

// These two are inline members that the compiler nevertheless calls from GenerateTarget 0x16C4B0. The local `n` must stay:
// GenerateTarget's code depends on it.
// FUNCTION: 0x0016c370 ?GetFreeSpace@CB3AIAvoidanceMap@@
// The free space of channel i: the time (0..8 s) until something is there.
inline float CB3AIAvoidanceMap::GetFreeSpace(int i) const
{
    int n = m_freeSpace[i];
    return (float)n * (8.0f / 255.0f);
}

// FUNCTION: 0x0016c390 ?GetCoverValue@CB3AIAvoidanceMap@@
// The distance (up to 500 m) to what is in channel i. For cars it is half as much again as given to AIAddSweptBox.
inline float CB3AIAvoidanceMap::GetCoverValue(int i) const
{
    int n = m_coverDist[i];
    return (float)n * (500.0f / 32767.0f);
}

// FUNCTION: 0x0016c3b0
// Resets the avoidance; called by the planner's InitSteering (0x16AAA8). m_tick spreads the racers over three frames.
bool CB3AIAvoidance::Prepare()
{
    CB3AIAvoidanceMap::Prepare(m_owner);
    m_target.v = _mm_setzero_ps();
    m_targetDir.v = _mm_setzero_ps();
    m_rightChannel = 0;
    m_leftChannel = 0;
    m_timeToTarget = 1.0f;
    m_480 = 0.0f;
    m_targetSpeed = 0.0f;
    m_leftRisk = 0.0f;
    m_rightRisk = 0.0f;
    m_leftRiskSum = 0.0f;
    m_rightRiskSum = 0.0f;
    m_48c = 0.0f;
    m_side = AVOID_NONE;
    m_tick = m_owner->progress.slot % 3;
    return true;
}

// FUNCTION: 0x0016c450
// Caller 0x16AADD (the planner's UpdateSteering): every third frame.
void CB3AIAvoidance::Update()
{
    if (++m_tick >= 3) {
        m_tick = 0;
        CCarEntity *car = m_owner->progress.car;
        CB3AIAvoidanceMap::Update(car ? car->m_fullPhysics : false);
        GenerateTarget();
    }
}

// The car's position. Must be returned by value: GenerateTarget's order of evaluation depends on it.
static __forceinline CVec4 CarPosition(CCarEntity *car)
{
    return car->m_matrix->row[3];
}

// The racer is turning: its planner knows the next corner and follows it (stage 1 or 2).
// Must stay three functions, each with its own result: GenerateTarget's code depends on it.
static __forceinline bool CornerIsKnown(CRacer *racer)
{
    if (racer->progress.Planner().m_cornerKind == CORNER_REAL)
        return true;
    return false;
}

static __forceinline bool IsCornerFollowed(int stage)
{
    return stage == CORNERSTAGE_APEX || stage == CORNERSTAGE_END;
}

static __forceinline bool IsTurning(CRacer *racer)
{
    return CornerIsKnown(racer) && IsCornerFollowed(racer->progress.Planner().m_cornerStage);
}

// FUNCTION: 0x0016c4b0
// Picks the point the AI aims at from the map. With less than 4 s free in the channels the car takes up itself, it looks for
// the nearest gap on each side and takes the one with less risk, except that in a corner it takes the one on the corner's inside
// (m_cornerSide is the outside); m_side says which. On a clear road it heads for the best channel.
// m_target is the point, m_targetDir the direction to it, m_timeToTarget the seconds to it at the present speed, and
// m_targetSpeed the speed to ask for: lower with something less than 10, 20 or 30 m ahead or with 0.9 of its own width blocked.
void CB3AIAvoidance::GenerateTarget()
{
    // In a corner its outside decides between two gaps.
    int outside = CORNERSIDE_NONE;
    if (IsTurning(m_owner))
        outside = m_owner->progress.Planner().m_cornerSide;
    // How long (s) and how far (m) the road is free over the car's own width.
    int first = m_carLowChannel;
    float minFree, minDist;
    m_rightRisk = 0.0f;
    m_leftRisk = 0.0f;
    m_side = AVOID_NONE;
    minFree = GetFreeSpace(first);
    minDist = GetCoverValue(first);
    for (int i = first + 1; i <= m_carHighChannel; i++) {
        float freeHere = GetFreeSpace(i);
        minFree = MinF(minFree, freeHere);
        float distHere = GetCoverValue(i);
        minDist = MinF(minDist, distHere);
    }
    int leftAim, rightAim;              // the channels in the middle of the two gaps
    if (4.0f > minFree) {
        // Something is close. The nearest gap towards the higher channels: go on until a car there would be clear of
        // where this one is now, and then to the end of the gap.
        int leftEnd = m_carLowChannel;
        float leftNeed = minFree - krFreeSpaceMargin;      // the free time that still counts as a gap
        float prev = minFree;
        if (leftNeed < 0.0f)
            leftNeed = 0.0f;
        if (leftEnd <= 0xFF) {
            int carHigh = m_carHighChannel;
            int leftBack = leftEnd - m_carChannels;        // the other side of a car driving here
            do {
                // The free space must be asked for at each use, without a local.
                if (leftBack > carHigh) {
                    if (leftNeed > GetFreeSpace(leftEnd)) {
                        leftEnd--;
                        break;
                    }
                } else if (leftNeed > GetFreeSpace(leftEnd)) {
                    if (!(GetFreeSpace(leftEnd) >= minFree))
                        break;
                    leftEnd++;
                    leftBack++;
                    continue;
                }
                if (GetFreeSpace(leftEnd) >= prev)
                    leftNeed = GetFreeSpace(leftEnd) - krFreeSpaceMargin;
                prev = GetFreeSpace(leftEnd);
                leftEnd++;
                leftBack++;
            } while (leftEnd <= 0xFF);
        }
        // Back from its far end to where the gap begins.
        int leftBegin = leftEnd;
        if (leftEnd > m_carLowChannel) {
            while (leftBegin > m_carLowChannel) {
                if (leftNeed > GetFreeSpace(leftBegin)) {
                    leftBegin++;
                    break;
                }
                leftBegin--;
            }
        }
        // The middle of the gap. Must go into leftAim itself and be clamped there (rightAim below as well).
        leftAim = (leftBegin + leftEnd) / 2;
        leftAim = Clamp(leftAim, 1, 0xFF);
        // The same towards the lower channels.
        float prev2 = minFree;
        int rightEnd = m_carHighChannel;
        float rightNeed = minFree - krFreeSpaceMargin;
        if (rightNeed < 0.0f)
            rightNeed = 0.0f;
        if (rightEnd >= 0) {
            int rightBack = m_carChannels + rightEnd;
            do {
                if (rightBack < m_carLowChannel) {
                    if (rightNeed > GetFreeSpace(rightEnd)) {
                        rightEnd++;
                        break;
                    }
                } else if (rightNeed > GetFreeSpace(rightEnd)) {
                    if (!(GetFreeSpace(rightEnd) >= minFree))
                        break;
                    rightEnd--;
                    rightBack--;
                    continue;
                }
                if (GetFreeSpace(rightEnd) >= prev2)
                    rightNeed = GetFreeSpace(rightEnd) - krFreeSpaceMargin;
                prev2 = GetFreeSpace(rightEnd);
                rightEnd--;
                rightBack--;
            } while (rightEnd >= 0);
        }
        int rightBegin = rightEnd;
        if (rightEnd < m_carHighChannel) {
            while (rightBegin < m_carHighChannel) {
                if (rightNeed > GetFreeSpace(rightBegin)) {
                    rightBegin--;
                    break;
                }
                rightBegin++;
            }
        }
        rightAim = (rightBegin + rightEnd) / 2;
        rightAim = Clamp(rightAim, 0, 0xFE);
        // The risk of each side: the average over the car's width there, plus the crowded channels on the way.
        m_leftRisk = 0.0f;
        for (int off = 0; off < m_carChannels; off++)
            m_leftRisk += 8.0f - GetFreeSpace(leftAim - off);
        float carChannels = (float)m_carChannels;
        // Both averages must stay in the members (no locals) and be written as divisions.
        m_leftRisk /= carChannels;
        m_leftRiskSum = 0.0f;
        for (int way = m_carLowChannel; way <= leftAim; way++) {
            if (GetFreeSpace(way) < 2.0f)
                m_leftRiskSum += 8.0f - GetFreeSpace(way);
        }
        m_rightRisk = 0.0f;
        for (int off = 0; off < m_carChannels; off++)
            m_rightRisk += 8.0f - GetFreeSpace(rightAim + off);
        m_rightRisk /= carChannels;
        m_rightRiskSum = 0.0f;
        for (int way = m_carHighChannel; way >= rightAim; way--) {
            if (GetFreeSpace(way) < 2.0f)
                m_rightRiskSum += 8.0f - GetFreeSpace(way);
        }
        float leftSum = m_leftRiskSum + m_leftRisk;
        float rightSum = m_rightRisk + m_rightRiskSum;
        // How much of the car's own width is blocked by things to go round: walls between lanes and traffic, not racers.
        float blocked = 0.0f;
        for (int off = 0; off < m_carChannels; off++) {
            // must be indexed off the member at each use, without a local for the index
            if (m_obstacleKind[m_carLowChannel + off] > OBSTACLE_BLOCKED_EDGE &&
                m_obstacleKind[m_carLowChannel + off] < OBSTACLE_CRASHING_RACER)
                blocked += 8.0f - GetFreeSpace(m_carLowChannel + off);
        }
        blocked /= carChannels * 8.0f;  // from here a share: 1 = all of it is blocked at once
        // Choose the side: never one that is blocked at once (risk 8) if the other is not, then the inside of the corner, then
        // the one with less risk.
        if ((m_rightRisk == 8.0f || (outside != CORNERSIDE_SIDE0 && m_leftRisk != 8.0f)) && m_carHighChannel != leftAim &&
            ((m_leftRisk != 8.0f && (outside == CORNERSIDE_SIDE1 || m_rightRisk == 8.0f)) || m_carLowChannel == rightAim ||
             rightSum > leftSum)) {
            m_target = m_owner->progress.Planner().m_spline.m_lastLeft * ((float)(leftAim - m_carHighChannel) * 0.2f);
            m_side = AVOID_LEFT;
        } else {
            m_target = m_owner->progress.Planner().m_spline.m_lastLeft * ((float)(rightAim - m_carLowChannel) * 0.2f);
            m_side = AVOID_RIGHT;
        }
        // The point lies the further ahead the further away the thing in front is, at least 5 m.
        float ahead = MaxF(5.0f, (minDist / g_aiTuning.m_avoidSteeringFactor) * 2.0f);
        CVec4 pos = CarPosition(m_owner->progress.car);
        m_target += Vec4Add(m_owner->progress.Planner().m_spline.m_lastDir * ahead, pos);
        // Slow down for what is right in front (the middle half of the car's width). Racers always count: m_48c is always 20.
        minDist = krFiveHundred;                 // must be the same variable again
        int quarter = (m_carHighChannel - m_carLowChannel) / 4;
        int midEnd = m_carHighChannel - quarter;
        int mid = m_carLowChannel + quarter;
        for (; mid < midEnd; mid++) {
            if (krMinAvoidSpeed > m_48c || m_obstacleKind[mid] != OBSTACLE_RACER)
                minDist = MinF(minDist, GetCoverValue(mid));
        }
        if (minDist < 10.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt10mAway;
        else if (minDist < 20.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt20mAway;
        else if (minDist < 30.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt30mAway;
        else if (blocked > 0.9f) {
            if (blocked > 0.95f)
                m_targetSpeed = g_aiTuning.m_speedRiskGt095;
            else
                m_targetSpeed = g_aiTuning.m_speedRiskGt09;
        } else {
            m_targetSpeed = m_planner->m_roadSpeed;
        }
    } else {
        // Nothing is close: head for the best channel, four seconds ahead (one second inside a corner).
        int best = AIFindBestChannel(this);
        m_target = m_owner->progress.Planner().m_spline.m_lastLeft * ((float)(best - 0x80) * 0.2f);
        // Both arms must set `car` (the address of the pointer), then `owner`, in front of the call; the car is read again
        // through it below.
        CRacer *owner;
        CCarEntity **car;
        float speed;
        if (m_planner->m_cornerKind == CORNER_REAL && m_planner->m_cornerStage != CORNERSTAGE_START) {
            car = &m_owner->progress.car;
            owner = m_owner;
            speed = ((CVehicle *)m_owner->progress.car)->GetSpeed();
        } else {
            car = &m_owner->progress.car;
            owner = m_owner;
            speed = ((CVehicle *)m_owner->progress.car)->GetSpeed() * 4.0f;
        }
        m_target = Vec4Add(CarPosition(*car), Vec4Add(owner->progress.Planner().m_spline.m_lastDir * speed, m_target));
        // Something right beside the car on the way there: drive straight on instead.
        for (int i = m_carLowChannel; i >= m_carLowChannel - 4; i--) {
            if (i >= 0 && GetFreeSpace(i) < 1.0f) {
                m_rightRisk = 1.0f;
                if (best < m_carLowChannel) {
                    CVec4 carPos = m_owner->progress.car->m_matrix->row[3];
                    float straightOn = ((CVehicle *)m_owner->progress.car)->GetSpeed() * 10.0f;
                    m_target = Vec4Add(carPos, m_owner->progress.Planner().m_spline.m_lastDir * straightOn);
                }
            }
        }
        for (int i = m_carHighChannel; i >= m_carHighChannel + 4; i++) {      // never runs: the game has the wrong comparison here (meant <=)
            if (i < 0x100 && GetFreeSpace(i) < 1.0f) {
                m_leftRisk = 1.0f;
                if (best > m_carHighChannel) {
                    CVec4 carPos = m_owner->progress.car->m_matrix->row[3];
                    float straightOn = ((CVehicle *)m_owner->progress.car)->GetSpeed() * 10.0f;
                    m_target = Vec4Add(carPos, m_owner->progress.Planner().m_spline.m_lastDir * straightOn);
                }
            }
        }
        leftAim = best;
        rightAim = best;
        // Slow down for what is right in front, as above.
        minDist = krFiveHundred;                 // must be the same variable again
        int quarter = (m_carHighChannel - m_carLowChannel) / 4;
        int midEnd = m_carHighChannel - quarter;
        int mid = m_carLowChannel + quarter;
        for (; mid < midEnd; mid++) {
            if (krMinAvoidSpeed > m_48c || m_obstacleKind[mid] != OBSTACLE_RACER)
                minDist = MinF(minDist, GetCoverValue(mid));
        }
        if (minDist < 10.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt10mAway;
        else if (minDist < 20.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt20mAway;
        else if (minDist < 30.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt30mAway;
        else
            m_targetSpeed = m_planner->m_roadSpeed;
    }
    // The direction to the point and the time to it.
    m_targetDir = Vec4Sub(m_target, CarPosition(m_owner->progress.car));
    if (IsNearZero(m_targetDir))
        m_targetDir = m_owner->progress.car->m_matrix->row[2];
    if (((CVehicle *)m_owner->progress.car)->GetSpeed() > 1.0f)
        m_timeToTarget = m_targetDir.Length() / ((CVehicle *)m_owner->progress.car)->GetSpeed();
    else
        m_timeToTarget = m_targetDir.Length();
    m_targetDir.Normalise();
    m_leftChannel = (unsigned char)leftAim;
    m_rightChannel = (unsigned char)rightAim;
}

// Clears the three per-channel tables (shared by Prepare and Update).
static __forceinline void ClearTables(CB3AIAvoidanceMap *map)
{
    for (int i = 0; i < 256; i++) {
        map->m_freeSpace[i] = 0xFF;
        float scaled = ClampF(krFiveHundred, -500.0f, krFiveHundred) * 32767.0f;
        map->m_coverDist[i] = (short)(scaled * 0.002f);
        map->m_obstacleKind[i] = OBSTACLE_NONE;
    }
}

// FUNCTION: 0x0016d200
bool CB3AIAvoidanceMap::Prepare(CRacer *racer)
{
    m_racer = racer;
    ClearTables(this);
    m_edgeRight.v = _mm_setzero_ps();
    m_edgeLeft.v = _mm_setzero_ps();
    m_carPos.v = _mm_setzero_ps();
    m_roadWidth = 0.0f;
    m_carFromLeft = 0.0f;
    m_carFromRight = 0.0f;
    m_acrossDir.v = _mm_setzero_ps();
    m_carChannels = 0;
    m_carHighChannel = 0;
    m_carLowChannel = 0;
    m_riskFade = 0.0f;
    return true;
}

// FUNCTION: 0x0016d2f0
// Fills the map again. For 2 s after a slam, and for m_longRubbedAICarGoesBlind after another car rubbed along it, the racer is
// "blind": nothing is entered, so it avoids nothing. Traffic is entered only for a car near a local player (`fullPhysics`).
void CB3AIAvoidanceMap::Update(bool fullPhysics)
{
    bool blind = false;
    ClearTables(this);
    CalculateCarPositionInMap();
    CRaceProgress *progress = &m_racer->progress;
    if (!(progress->racer->progress.slammedTime < 0.0f)) {
        if (!(progress->racer->progress.time > progress->racer->progress.slammedTime + 2.0f))
            blind = true;
    }
    if (!(m_racer->progress.rubbedTime + g_aiTuning.m_longRubbedAICarGoesBlind > m_racer->progress.time)) {
        if (!blind) {
            CheckNoGoZones();
            CheckRaceCar();
            if (fullPhysics) {
                CheckTraffic();
                CheckCrashingTraffic();
            }
        }
    }
    CalculateCarCoverage();
}

// CRoadTrack::ClearAhead (0x173C60) expanded in place (the game inlines it here).
static __forceinline bool ClearAheadInline(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
            return false;
        from++;
        if (from >= t->m_count) {
            if (!t->m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// LaneIsDriveable 0x173C40 expanded in place: node `node` of road segment `id` exists (0xFF = no link) and is not
// blocked.
static __forceinline bool LaneIsDriveable(unsigned char id, unsigned short node)
{
    if (id == 0xFF)
        return false;
    return ClearAheadInline(g_roadSegs[id].m_track, node, 1);
}

// ONLY-MATCHING, as in aiplanner.cpp, for AIAddSweptBox 0x16D420: the game reads fields again behind ClearAhead 0x173C60, which
// writes nothing. The compiler barrier forces that and makes no code of its own.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
extern "C" void _ReadWriteBarrier(void);       // an intrinsic of this compiler (/O2 turns intrinsics on)
#define FIELDS_READ_AGAIN() _ReadWriteBarrier()
#else
#define FIELDS_READ_AGAIN()
#endif
static __forceinline bool ClearAheadSeen(CRoadTrack *t, unsigned short from, unsigned short count)
{
    bool clear = t->ClearAhead(from, count);
    FIELDS_READ_AGAIN();
    return clear;
}

// AIAddSweptBox's walks must stay inlined helpers that work on their own copy of the (segment, node) pair and hand the
// result out through pointers at the end, like WalkLanesToFindPosition 0x175570.

// The road node that holds the position of `ctx`: starts at the racer's node (when `ahead` metres is positive, a node further on for
// every 6 m) and follows the node flags, at most 0x80 steps.
static __forceinline void SweepKey(CB3AIAvoidanceMap *map, float ahead, CWorldPos *ctx, CRoadSeg **outSeg, unsigned short *outNode)
{
    int dir = OUTSIDE_NO_STEP;          // the last step; the walk never turns back
    int iter = 0;
    unsigned short node;
    // MATCH_VOLATILE (ONLY-MATCHING): the game loads map->m_racer three times here (0x16D43B, 0x16D468, 0x16D47A).
    CRoadSeg *seg = (*(CRacer *MATCH_VOLATILE *)&map->m_racer)->progress.roadSegment;
    if (ahead > 0.0f)
        node = map->m_racer->progress.roadNode - (int)(ahead * (-1.0f / 6.0f));
    else
        node = map->m_racer->progress.roadNode;
    if (node >= seg->m_track->m_count) {
        if (seg->m_track->m_loops)
            node -= seg->m_track->m_count;
        else
            node = seg->m_track->m_count - 1;
    }
    unsigned f = seg->OutsideFlags(node, ctx);
    for (;;) {
        LOOP_UNROTATED();
        if (!f)
            break;
        if (++iter == 0x80)
            break;
        if (f & OUTSIDE_AHEAD) {
            if (dir == OUTSIDE_BEHIND)
                break;
            node++;
            if (node >= seg->m_track->m_count) {
                if (!seg->m_track->m_loops) {
                    node = seg->m_track->m_count - 1;
                    break;
                }
                node -= seg->m_track->m_count;
            }
            dir = OUTSIDE_AHEAD;
        } else if (f & OUTSIDE_BEHIND) {
            if (dir == OUTSIDE_AHEAD)
                break;
            if (node == 0) {
                if (!seg->m_track->m_loops)
                    break;
                node = seg->m_track->m_count - 1;
            } else {
                node--;
            }
            dir = OUTSIDE_BEHIND;
        } else if (f & OUTSIDE_SIDE0) {
            if (dir == OUTSIDE_SIDE1)
                break;
            unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
            unsigned short next = seg->m_track->m_nodes[node].m_next[0];
            if (id == 0xFF || !ClearAheadSeen(g_roadSegs[id].m_track, next, 1))
                break;
            node = next;
            dir = OUTSIDE_SIDE0;
            seg = &g_roadSegs[id];
        } else if (f & OUTSIDE_SIDE1) {
            if (dir == OUTSIDE_SIDE0)
                break;
            unsigned char id = seg->m_track->m_nodes[node].m_seg[1];
            unsigned short next = seg->m_track->m_nodes[node].m_next[1];
            if (id == 0xFF || !ClearAheadSeen(g_roadSegs[id].m_track, next, 1))
                break;
            node = next;
            dir = OUTSIDE_SIDE1;
            seg = &g_roadSegs[id];
        }
        f = seg->OutsideFlags(node, ctx);
    }
    *outSeg = seg;
    *outNode = node;
}

// Is segment `to` one of the lanes beside node `start` of `from`, on the side `link`? *out is the node there.
static __forceinline int SweepFind(CRoadSeg *from, unsigned short start, const CRoadSeg *to, int link, unsigned short *out)
{
    const CRoadNode *nd = &from->m_track->m_nodes[start];
    unsigned char id = nd->m_seg[link];
    unsigned short at = nd->m_next[link];
    while (LaneIsDriveable(id, at)) {
        CRoadSeg *s2 = &g_roadSegs[id];
        if (s2 == to) {
            *out = at;
            return 1;
        }
        nd = &s2->m_track->m_nodes[at];
        id = nd->m_seg[link];
        at = nd->m_next[link];
    }
    return 0;
}

// Steps the pair along the road by `ahead` metres, at most 0x10 nodes, when the node itself is blocked. `ahead` must be the
// caller's own parameter, and the subtraction must be written in each arm.
static __forceinline void SweepStep(CRoadSeg **outSeg, unsigned short *outNode, float &ahead)
{
#define DIST(n) (seg->m_track->m_distances[n].m_atEnd)
    CRoadSeg *seg = *outSeg;
    unsigned short node = *outNode;
    if (!seg->m_track->ClearAhead(node, 1)) {
        for (int n = 0; n < 0x10; n++) {
            if (ahead < 0.0f)
                break;
            if (node > 0)
                ahead -= DIST(node) - DIST(node - 1);
            else
                ahead -= DIST(node);
            node++;
            unsigned short count = seg->m_track->m_count;
            if (node >= count) {
                if (seg->m_track->m_loops) {
                    node -= count;
                } else {
                    node = count - 1;
                    unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
                    unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
                    if (id == 0xFF || !g_roadSegs[id].m_track->ClearAhead(nx, 1)) {
                        id = seg->m_track->m_nodes[node].m_seg[1];
                        nx = seg->m_track->m_nodes[node].m_next[1];
                        if (id == 0xFF || !g_roadSegs[id].m_track->ClearAhead(nx, 1))
                            continue;
                    }
                    node = nx;
                    seg = &g_roadSegs[id];
                }
            }
        }
    }
    *outSeg = seg;
    *outNode = node;
#undef DIST
}

// CVec4::Normalise and CVec4::Dot on a value held in a register: the game keeps the normalised b and c of AIAddSweptBox there.
static __forceinline __m128 NormalisedV(__m128 v)
{
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    __m128 inv = _mm_div_ss(NormaliseOne(), len);
    return _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
}

static __forceinline float DotV(__m128 a, const CVec4 &o)
{
    __m128 sq = _mm_mul_ps(a, o.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float r;
    _mm_store_ss(&r, len);
    return r;
}

// CVec4::Length expanded in place. AIAddSweptBox computes a length and never uses it (0x16DEEE..0x16DF26); a direct call
// there would be dropped by the compiler.
static __forceinline float LengthV(const CVec4 &a)
{
    return a.Length();
}

// The two sideways vectors of the lane at `node`, expanded in the second half of AIAddSweptBox: CRoadSeg::GetLeftVector 0x1746F0, which
// gives the one to the driver's left (up x forwards), and AILaneRight 0x174880, the one to the right. The forward
// vector must be the helper's own local.
static __forceinline void SweepLeftVec(CRoadSeg *s, unsigned short node, CVec4 *out)
{
    CVec4 v;
    s->GetRoadDirection(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}
static __forceinline void SweepRightVec(CRoadSeg *s, unsigned short node, CVec4 *out)
{
    CVec4 v;
    s->GetRoadDirection(node, &v);
    *out = Vec4Cross(v, g_vecUp);
}

// aiavoidance.h's g_aiRiskScale is this file's krInvMoveTime (core/consts/movetime.h) under another name.
#pragma comment(linker, "/alternatename:?g_aiRiskScale@@3MA=?krInvMoveTime@@3MB")          // 0x005A96EC

// FUNCTION: 0x0016d420
// Adds the box swept by a car to the map: the car drives from startPos to endPos, its forward row being startAt and endAt there, and `box` is
// its two corners (largest, then smallest coordinates). `dist` metres and `time` seconds are how far off it is. Finds the road node
// that holds startPos (walking the lanes from the racer's node), works out how far across the road the two ends lie, and lowers the
// free time and the distance of every channel between them where this car is nearer than what is there. The distance is entered as
// 1.5 times `dist`; both fade towards "nothing there" as the racer gets far from the players (m_riskFade). `ahead`: how many metres
// along the road it is ahead of the racer; the search for the node starts there.
void __stdcall AIAddSweptBox(CB3AIAvoidanceMap *map, int kind, float ahead, float dist, float time,
                             CVec4 *startPos, CVec4 *endPos, CVec4 *startAt, CVec4 *endAt, const CVec4 *box)
{
    CWorldPos *ctx = (CWorldPos *)startPos;
    CRoadSeg *seg;
    unsigned short node;
    unsigned short racerNode;                  // the node of `seg` beside the racer's (set when `found`)
    __m128 alongN, acrossN;                      // the normalised roadDir and rightDir
    float startAcross, endAcross, startHalf, endHalf, across, across2, lanesToRight, fromEdge, widthThere, widthAtRacer;

    // Must be one set of five vectors for both halves (places on the stack).
    CVec4 d, acrossDir, roadDir, rightDir, edgePoint;
    // The road node at startPos, and whether the racer's own lane leads there (`found`).
    CB3AIAvoidanceMap *const &mapRef = map;     // the walk must read `map` through a reference
    SweepKey(mapRef, ahead, ctx, &seg, &node);
    int found = seg->OutsideFlags(node, ctx) == 0;
    if (found) {
        CRoadSeg *lane = map->m_racer->progress.roadSegment;
        unsigned short start = map->m_racer->progress.roadNode;
        if (lane == seg) {
            racerNode = start;
        } else {
            found = SweepFind(lane, start, seg, 0, &racerNode);
            if (!found) {
                // ONLY-MATCHING: `found` is 0 here, so this is always the racer's lane; without `found ? lane :` the compiler
                // chooses other registers (0x16D744..0x16D764).
                CRoadSeg *again = found ? lane : map->m_racer->progress.roadSegment;
                found = SweepFind(again, map->m_racer->progress.roadNode, seg, 1, &racerNode);
            }
        }
    }

    // startAcross and endAcross: how far across the road startPos and endPos lie, counted from the racer and scaled from the width of the
    // road there to its width at the racer. startHalf and endHalf: half the width that the turned box takes up at each end.
    if (found) {
    // The racer's lane leads there: measure within that lane, from its right edge, and add the lanes to its right.
    {
        const CAILaneLink *links = (const CAILaneLink *)seg->m_track->m_points;
        edgePoint.v = ((const CVec4 *)g_trackDataTables[4])[links[node].m_b].v;
    }
    seg->GetLeftVector(node, &acrossDir);
    acrossDir.y = 0.0f;
    acrossDir.Normalise();
    d = Vec4Sub(*startPos, edgePoint);
    d.y = 0.0f;
    fromEdge = d.Dot(acrossDir);
    widthThere = ((CAILaneView *)seg)->GetWidth(node);
    widthAtRacer = ((CAILaneView *)seg)->GetWidth(racerNode);
    if (!IsNearZero(widthThere) && !IsNearZero(widthAtRacer))
        across = (fromEdge / widthThere) * widthAtRacer;
    else
        across = 0.0f;
    lanesToRight = 0.0f;
    {
        const CRoadNode *nd = &seg->m_track->m_nodes[racerNode];
        unsigned char id = nd->m_seg[1];
        unsigned short n = nd->m_next[1];
        while (LaneIsDriveable(id, n)) {
            CRoadSeg *beside = &g_roadSegs[id];
            lanesToRight = ((CAILaneView *)beside)->GetWidth(n) + lanesToRight;
            nd = &beside->m_track->m_nodes[n];
            id = nd->m_seg[1];
            n = nd->m_next[1];
        }
    }
    startAcross = lanesToRight + across - map->m_carFromRight;
    {
        seg->GetRoadDirection(node, &roadDir);
        AILaneRight(seg, node, &rightDir);
        roadDir.y = 0.0f;
        rightDir.y = 0.0f;
        roadDir.Normalise();
        rightDir.Normalise();
        // The weights must multiply the cosines, not the finished products (another rounding).
        {
            alongN = roadDir.v;
            float alongShare = Abs(DotV(alongN, *startAt));
            acrossN = rightDir.v;
            float acrossShare = Abs(DotV(acrossN, *startAt));
            startHalf = (box[0].z - box[1].z) * (acrossShare * 0.3f) + (box[0].x - box[1].x) * (alongShare * 0.5f);
        }
        d = Vec4Sub(*endPos, edgePoint);
        d.y = 0.0f;
        fromEdge = d.Dot(acrossDir);
        widthThere = ((CAILaneView *)seg)->GetWidth(node);
        widthAtRacer = ((CAILaneView *)seg)->GetWidth(racerNode);
        if (IsNearZero(widthThere) || IsNearZero(widthAtRacer))
            across = 0.0f;                      // must be across again, not a second variable
        else
            across = (fromEdge / widthThere) * widthAtRacer;
        endAcross = lanesToRight + across - map->m_carFromRight;
        {
            float alongShare = Abs(DotV(alongN, *endAt));
            float acrossShare = Abs(DotV(acrossN, *endAt));
            endHalf = (box[0].z - box[1].z) * (acrossShare * 0.3f) + (box[0].x - box[1].x) * (alongShare * 0.5f);
        }
    }
    } else {
    // The racer's lane does not reach the node: step along the road by `ahead` metres when the node is blocked, and measure from the right
    // edge of the whole road, or from its left edge when the car is on that half.
    SweepStep(&seg, &node, ahead);
    AILanePoint((CAISegHolder *)seg, node, ROADEDGE_SIDE1, &edgePoint);
    SweepLeftVec(seg, node, &acrossDir);
    acrossDir.y = 0.0f;
    acrossDir.v = NormalisedV(acrossDir.v);           // expanded in the game (0x16DD57..), while the other four are calls
    d = Vec4Sub(*startPos, edgePoint);
    d.y = 0.0f;
    fromEdge = d.Dot(acrossDir);
    if (fromEdge > map->m_roadWidth * 0.5f) {
        CVec4 edge, right;              // must be this arm's own pair
        AILanePoint((CAISegHolder *)seg, node, ROADEDGE_SIDE0, &edge);
        SweepRightVec(seg, node, &right);
        right.y = 0.0f;
        right.Normalise();
        d = Vec4Sub(*startPos, edge);
        d.y = 0.0f;
        float fromLeftEdge = d.Dot(right);
        LengthV(right);                 // the game drops the result too
        widthThere = AILaneTotalWidth(node, seg, node);
        if (IsNearZero(widthThere)) {
            across = 0.0f;
        } else {
            widthAtRacer = AILaneTotalWidth(map->m_racer->progress.roadNode, map->m_racer->progress.roadSegment, map->m_racer->progress.roadNode);
            across = widthAtRacer * (fromLeftEdge / widthThere);
        }
        startAcross = map->m_carFromLeft - across;
    } else {
        widthThere = AILaneTotalWidth(node, seg, node);
        if (IsNearZero(widthThere)) {
            across = 0.0f;
        } else {
            widthAtRacer = AILaneTotalWidth(map->m_racer->progress.roadNode, map->m_racer->progress.roadSegment, map->m_racer->progress.roadNode);
            across = widthAtRacer * (fromEdge / widthThere);
        }
        startAcross = across - map->m_carFromRight;
    }
    seg->GetRoadDirection(node, &roadDir);
    SweepRightVec(seg, node, &rightDir);
    roadDir.y = 0.0f;
    rightDir.y = 0.0f;
    alongN = roadDir.v;
    acrossN = rightDir.v;
    alongN = NormalisedV(alongN);
    acrossN = NormalisedV(acrossN);
    {
        float alongShare = Abs(DotV(alongN, *startAt));
        float acrossShare = Abs(DotV(acrossN, *startAt));
        float lengthWeight = acrossShare * 0.3f, boxLength = box[0].z - box[1].z, widthWeight = alongShare * 0.5f, boxWidth = box[0].x - box[1].x;
        startHalf = boxLength * lengthWeight + boxWidth * widthWeight;
    }
    d = Vec4Sub(*endPos, edgePoint);
    d.y = 0.0f;
    fromEdge = d.Dot(acrossDir);
    widthThere = AILaneTotalWidth(node, seg, node);
    if (IsNearZero(widthThere)) {
        across2 = 0.0f;                          // must be across2 here, although it is across at the same place of the first half
    } else {
        widthAtRacer = AILaneTotalWidth(map->m_racer->progress.roadNode, map->m_racer->progress.roadSegment, map->m_racer->progress.roadNode);
        across2 = widthAtRacer * (fromEdge / widthThere);
    }
    endAcross = across2 - map->m_carFromRight;
    {
        float alongShare = Abs(DotV(alongN, *endAt));
        float acrossShare = Abs(DotV(acrossN, *endAt));
        endHalf = (box[0].z - box[1].z) * (acrossShare * 0.3f) + (box[0].x - box[1].x) * (alongShare * 0.5f);
    }
    }

    // Lowers the free time and the distance of the channels between the two ends. The loop must stand in both arms with
    // `lo` itself as the index, as in AddSpan 0x16F400.
    time = (8.0f - time) * map->m_riskFade + time;
    dist = (500.0f - dist) * map->m_riskFade + dist;
    if (startAcross > endAcross) {
        int hi = (int)((startHalf + startAcross) * krInvMoveTime) + 0x80;
        if (hi >= 0) {
            int lo = (int)((endAcross - endHalf) * krInvMoveTime) + 0x80;
            if (lo < 0x100) {
                lo--;
                hi++;
                if (lo < 0)
                    lo = 0;
                if (hi >= 0x100)
                    hi = 0xFF;
                for (; lo <= hi; lo++) {
                    if (map->m_freeSpace[lo] * (8.0f / 255.0f) > time) {
                        float bytes = time * 255.0f;
                        map->m_freeSpace[lo] = (unsigned char)(bytes * 0.125f);
                        map->m_obstacleKind[lo] = (signed char)kind;
                    }
                    if (map->m_coverDist[lo] * (500.0f / 32767.0f) > dist * 1.5f) {
                        float scaled = ClampF(dist * 1.5f, -500.0f, 500.0f) * 32767.0f;
                        map->m_coverDist[lo] = (short)(scaled * 0.002f);
                    }
                }
            }
        }
    } else {
        int hi = (int)((endHalf + endAcross) * krInvMoveTime) + 0x80;
        if (hi >= 0) {
            int lo = (int)((startAcross - startHalf) * krInvMoveTime) + 0x80;
            if (lo < 0x100) {
                lo--;
                hi++;
                if (lo < 0)
                    lo = 0;
                if (hi >= 0x100)
                    hi = 0xFF;
                for (; lo <= hi; lo++) {
                    if (map->m_freeSpace[lo] * (8.0f / 255.0f) > time) {
                        float bytes = time * 255.0f;
                        map->m_freeSpace[lo] = (unsigned char)(bytes * 0.125f);
                        map->m_obstacleKind[lo] = (signed char)kind;
                    }
                    if (map->m_coverDist[lo] * (500.0f / 32767.0f) > dist * 1.5f) {
                        float scaled = ClampF(dist * 1.5f, -500.0f, 500.0f) * 32767.0f;
                        map->m_coverDist[lo] = (short)(scaled * 0.002f);
                    }
                }
            }
        }
    }
}

// A flow car's position. Must be returned by value.
static __forceinline CVec4 FlowCarPosition(const CAIFlowCar *c)
{
    return c->m_matrix->row[3];
}

// FUNCTION: 0x0016e5e0
// Adds one car (racecar or traffic) to the racer's avoidance map as a box:
// rel = our velocity - its velocity (normalised; the racer's forward row when tiny), dir/dist = from the racer
// to the car. A crashing racecar adds the box from where it is to where it will be in dtBetweenEndVehicle; any
// other car adds it at its position, with the time and the distance the racer needs to reach it: for traffic twice that time, for
// a racecar the time and distance plus the tuning's "aggression" variation. Within 12 m the time is 0.
void CB3AIAvoidanceMap::AddBox(const CMatrix *m, const CVec4 &v, bool crashing, bool racecar, int kind, const CVec4 *box)
{
    CONV_STACK(m); CONV_STACK_ASM(v); CONV_STACK(crashing); CONV_EXPOSE(racecar); CONV_STACK(kind); CONV_STACK(box);
    // m_racer->progress.car must be read again at every use, without a local.
#define car ((CAIFlowCar *)m_racer->progress.car)
    CVec4 rel(_mm_sub_ps(car->m_vel.v, v.v));
    float relSpeed;
    if (2.3283064e-10f > rel.Dot(rel)) {
        relSpeed = 0.1f;
        rel = m_racer->At();
    } else {
        relSpeed = rel.NormaliseLength();
        if (0.1f > relSpeed)
            relSpeed = 0.1f;
    }
    const CVec4 *pos = &m->row[3];                             // must be a pointer of its own
    CVec4 diff(_mm_sub_ps(pos->v, m_carPos.v));
    if (Abs(diff.y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
        return;
    CVec4 dir(diff.v);
    float dist = dir.NormaliseLength();
    CVec4 toBox;                                               // must be one variable for both ends
    if (crashing) {
        if (dist > g_aiTuning.m_distanceDiscardFatallyCollidingRacecar)
            return;
        CVec4 carDir = car->m_direction;
        if (-0.3f > carDir.Dot(dir))
            return;
        const CVec4 *racerPos = &car->m_matrix->row[3];         // the address first, copied only after `end`
        // `end` must start as the position and be moved in place, and `start` be built last from the saved position.
        CVec4 end(pos->v);
        __m128 from = end.v;
        end.v = _mm_add_ps(end.v, (v * g_aiTuning.m_dtBetweenEndVehicle).v);
        CVec4 carPos = *racerPos;
        CVec4 start(from);
        toBox.v = _mm_sub_ps(start.v, carPos.v);
        float ahead = m_racer->progress.Planner().m_spline.m_firstDir.Dot(toBox);
        AIAddSweptBox(this, kind, ahead, dist, g_aiTuning.m_dtBetweenEndVehicle * 0.5f, &start, &end,
                      (CVec4 *)&m->row[2], (CVec4 *)&m->row[2], box);
        return;
    }
    if (racecar && dist > g_aiTuning.m_avoidLookAheadDistRacecars)
        return;
    float alongRoad = m_racer->progress.Planner().m_spline.m_firstDir.Dot(diff);
    if (racecar && m_racer->progress.carLength * -0.5f > alongRoad)      // a racer behind it
        return;
    float closing = rel.Dot(dir);
    if (0.1f > closing)
        closing = 0.1f;
    float time, reach;
    if (12.0f > dist) {
        time = 0.0f;
        reach = 0.0f;
    } else {
        float t = dist / (closing * relSpeed);
        if (0.0f > t)
            return;
        time = t - g_aiTuning.m_dtBetweenEndVehicle * 0.5f;
        if (time > 8.0f)
            return;
        reach = car->m_vel.w * t * closing;
    }
    if (racecar) {
        time += g_aiTuning.m_aggressionTimeVariationFactor;
        reach += g_aiTuning.m_aggressionDistVariationFactor;
        time += g_aiTuning.m_aggressionTimeVariationOffset;
        reach += g_aiTuning.m_aggressionDistVariationOffset;
        time = MaxF(time, 0.0f);
        reach = MaxF(reach, 0.0f);
    } else {
        time = MaxF(time, 0.0f) * 2.0f;
    }
    toBox.v = _mm_sub_ps(pos->v, FlowCarPosition(car).v);
    float ahead = m_racer->progress.Planner().m_spline.m_firstDir.Dot(toBox);
    AIAddSweptBox(this, kind, ahead, reach * 0.6666667f, time, (CVec4 *)pos, (CVec4 *)pos,
                  (CVec4 *)&m->row[2], (CVec4 *)&m->row[2], box);
#undef car
}

// FUNCTION: 0x0016ea40
// Adds the racers close enough to matter as boxes. After the first 10 s it leaves out the racer
// this one chases and human drivers who are not crashing; also a wreck that it took down itself.
void CB3AIAvoidanceMap::CheckRaceCar()
{
    if (m_racer->progress.state == RACESTATE_ROLLING_START)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *other = g_raceState.racers[i];
        if (other == m_racer)
            continue;
        if (m_racer->progress.time > kTen) {
            if (other == m_racer->progress.Planner().m_chasedRacer)
                continue;
            if (!other->progress.crashing && other->progress.kind == RACERKIND_PLAYER && !other->progress.aiControlled)
                continue;
        }
        if (other->progress.crashing && other->progress.takenDownBy == m_racer)
            continue;
        if (Abs(m_racer->Position().y - other->Position().y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        AddBox(&other->Matrix(), CVec4(g_slotCars[other->progress.slot].car->Velocity().v), other->progress.crashing, 1,
               other->progress.crashing ? OBSTACLE_CRASHING_RACER : OBSTACLE_RACER, &((SCarPartModel *)other->model)->boxMax);
    }
}

// FUNCTION: 0x0016eb60
// Adds the near traffic cars as boxes unless they have crashed (flag 2 of m_flags). The velocity is the forward row
// of the car's frame (g_trafficFrames 0x642C10) times its route's speed; a car without a route takes its lead car's.
void CB3AIAvoidanceMap::CheckTraffic()
{
    int slot;
    for (int i = 0; i < g_aiNearCarCount[slot = m_racer->progress.slot]; i++) {
        CB3TrafficVehicle *d = &g_trafficDrivers[g_aiNearCarIds[slot][i]];
        CVec4 vel;
        if (!d->m_route) {
            // m_leader is the lead car. Must be read at every use, without a local.
            if (!d->m_leader || !d->m_leader->m_route)
                continue;
            vel = g_trafficFrames[d->m_leader->m_route->index].m.row[2] * d->m_leader->m_route->speedMps;
        } else
            vel = g_trafficFrames[d->m_route->index].m.row[2] * d->m_route->speedMps;
        if (d->m_flags & 2)
            continue;
        AddBox(&d->m_matrix, vel, false, 0, OBSTACLE_TRAFFIC, &d->m_body->boxMax);
    }
}

// FUNCTION: 0x0016ec70
// For every crashed traffic car that would cross the racer's path soon: the car's velocity relative to the racer gives
// the time until they meet (`time`, 0 when already within 12 m), and the box swept by the car's matrix from then on is
// added to the map. The end is moved by `time` + the end-vehicle time from the start that was already moved by `time`,
// so the sweep is longer than was probably meant.
void CB3AIAvoidanceMap::CheckCrashingTraffic()
{
    for (int i = 0; i < g_numCrashedTraffic; i++) {
        CAIFlowCar *car = (CAIFlowCar *)g_crashedTraffic[i];
        const CMatrix *wreckMatrix = car->m_matrix;          // must be a local with both its uses, in front of self
        CRacer *self = m_racer;
        CVec4 rel = Vec4Sub(((CAIFlowCar *)self->progress.car)->m_vel, wreckMatrix->row[2] * car->m_vel.w);
        float len;
        if (kVec4ZeroLenSq > LengthSq(rel)) {
            len = 0.01f;
            rel = self->At();
        } else {
            len = rel.NormaliseLength();
            if (len < 0.01f)
                len = 0.01f;
        }
        // Leave it out when it lies on another level of the road or behind the racer.
        CVec4 toWreck = Vec4Sub(wreckMatrix->row[3], m_carPos);
        if (Abs(toWreck.y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        CRacer *racer = m_racer;
        CVec4 dir;
        dir.v = racer->progress.Planner().m_spline.m_firstDir.v;
        float ahead = dir.Dot(toWreck);
        float lim = 0.0f - racer->progress.carLength;
        if (lim > ahead)
            continue;
        // Must be a block of its own from here (places on the stack).
        {
        // When do the two meet?
        float dist = toWreck.NormaliseLength();
        float time;
        if (dist < 12.0f) {
            time = 0.0f;
        } else {
            float closing = toWreck.Dot(rel);
            if (closing < 0.01f)
                continue;
            time = dist / (closing * len);
            if (time < 0.0f)
                continue;
            time = time - g_aiTuning.m_dtBetweenEndVehicle * 0.5f;
            if (time < 0.0f)
                time = 0.0f;
            else if (time > 8.0f)
                continue;
        }
        // The wreck then, and a little later: the box between the two goes into the map.
        CMatrix startMatrix;
        startMatrix = *car->m_matrix;
        CVec4 pos = startMatrix.row[3];
        CVec4 vel;
        vel.v = car->m_vel.v;
        float meetTime = time;
        // must be one expression, without a name for the product
        startMatrix.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(vel.v, _mm_load1_ps(&meetTime)));
        CMatrix endMatrix;
        endMatrix = startMatrix;
        float endTime = g_aiTuning.m_dtBetweenEndVehicle + time;
        CVec4 moved = vel * endTime;
        CVec4 racerPos = FlowCarPosition((CAIFlowCar *)racer->progress.car);
        endMatrix.row[3] = Vec4Add(startMatrix.row[3], moved);
        float aheadThen = dir.Dot(Vec4Sub(startMatrix.row[3], racerPos));
        AIAddSweptBox(this, OBSTACLE_CRASHED_TRAFFIC, aheadThen, dist, time, &startMatrix.row[3], &endMatrix.row[3], &startMatrix.row[2], &endMatrix.row[2],
                      &g_trafficDrivers[car->m_slot].m_body->boxMax);
        }
    }
}

// FUNCTION: 0x0016f000
// Picks the channel the AI should aim at: every channel between the two edges of the road (0 and m_roadWidth, seen from the
// car at m_carFromRight) is scored by how free its neighbourhood is (five samples of the free space byte), weighted by a triangle
// over the map and a triangle over the road; the best score wins. The order of the statements in the loop and the
// extra parentheses in `nearMiddle` must stay.
int __stdcall AIFindBestChannel(CB3AIAvoidanceMap *map)
{
    int lo = (int)((0.0f - map->m_carFromRight) * krInvMoveTime) + 0x80;
    if (lo < 0)
        lo = 0;
    else if (lo >= 0x100)
        lo = 0xFF;
    int hi = (int)((map->m_roadWidth - map->m_carFromRight) * krInvMoveTime) + 0x80;
    if (hi < 0)
        hi = 0;
    else if (hi >= 0x100)
        hi = 0xFF;
    float best = -0.1f;
    int pick = 0x80;
    for (int i = lo + 3; i < hi - 3; i++) {
        int sum = map->m_freeSpace[i - 3] + map->m_freeSpace[i - 1] + map->m_freeSpace[i] + map->m_freeSpace[i + 1] + map->m_freeSpace[i + 3];
        float w = (float)sum * 0.2f;
        w *= 8.0f / 255.0f;
        float nearCar = (float)i * (1.0f / 128.0f);
        float nearMiddle = ((float)((i - lo) * 2)) / (float)(hi - lo);
        if (nearCar > 1.0f)
            nearCar = 2.0f - nearCar;
        if (nearMiddle > 1.0f)
            nearMiddle = 2.0f - nearMiddle;
        float score = nearMiddle * nearCar * w;
        if (score >= best) {
            best = score;
            pick = i;
        }
    }
    return pick;
}

// FUNCTION: 0x0016f400
// Marks the channels that the lane `seg` takes up beside the racer: its two edges between the road point `node` and
// the next are interpolated by how far along its own node the racer is (sliceFrac), each turned into a signed
// channel by its distance across the map; every channel from one edge to the other whose stored free time is above
// `time` gets `time` (a byte: 255 is 8 s) and the kind, and any whose stored distance is above `dist` gets `dist`.
void CB3AIAvoidanceMap::AddSpan(CRoadSeg *seg, unsigned short node, signed char kind, float time, float dist)
{
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    unsigned leftHere = pts[node].m_a, rightHere = pts[node].m_b, leftNext = pts[node + 1].m_a, rightNext = pts[node + 1].m_b;
    float along = MaxF(MinF(m_racer->progress.sliceFrac, 1.0f), 0.0f);
    const CVec4 *points = (const CVec4 *)g_trackDataTables[4];
    CVec4 leftEdge = Lerp(points[leftHere], points[leftNext], along);
    float leftDist = Vec4Sub(leftEdge, m_edgeRight).Dot(m_acrossDir) - m_carFromRight;
    points = (const CVec4 *)g_trackDataTables[4];
    CVec4 rightEdge = Lerp(points[rightHere], points[rightNext], along);
    float rightDist = Vec4Sub(rightEdge, m_edgeRight).Dot(m_acrossDir) - m_carFromRight;
    int hi = (int)(krInvMoveTime * leftDist) + 0x80;
    int lo = (int)(rightDist * krInvMoveTime) + 0x80;
    if (hi < 0 || lo >= 0x100)
        return;
    if (lo < 0)
        lo = 0;
    if (hi >= 0x100)
        hi = 0xFF;
    for (; lo <= hi; lo++) {
        if (m_freeSpace[lo] * (8.0f / 255.0f) > time) {
            float bytes = time * 255.0f;
            m_freeSpace[lo] = (unsigned char)(bytes * 0.125f);
            m_obstacleKind[lo] = kind;
        }
        if (m_coverDist[lo] * (500.0f / 32767.0f) > dist) {
            float scaled = ClampF(dist, -500.0f, krFiveHundred) * 32767.0f;
            m_coverDist[lo] = (short)(scaled * 0.002f);
        }
    }
}

// FUNCTION: 0x0016f6c0
// Marks the road's no-go zones in the map: for its own node and the next nine (its own with the tuning's "hard" time, 0 s, and
// distance, the rest with the "soft" ones plus an extra that grows with i) the blocked nodes of its lane and of the lanes beside
// it are added as spans. Of the lanes beside it, a blocked one at the edge of the road counts only at the racer's own node.
// Then, unless it steers straight at a target (m_aimAtTarget), the lanes at its own node that it may use only with permission.
void CB3AIAvoidanceMap::CheckNoGoZones()
{
    CONV_STACK_THIS();
    float dist, time;
    int i;
    for (i = 0; i < 10; i++) {
        if (i == 0) {
            dist = g_aiTuning.m_hardNoGoOffsetDistance;
            time = g_aiTuning.m_hardNoGoOffsetTime;
        } else {
            dist = (float)i * g_aiTuning.m_extraSoftNoGoOffsetDistFuture + g_aiTuning.m_avoidSoftNoGoOffsetDistance;
            time = (float)i * g_aiTuning.m_extraSoftNoGoOffsetTimeFuture + g_aiTuning.m_avoidSoftNoGoOffsetTime;
        }
        CRoadSeg *seg = m_racer->progress.roadSegment;
        CRoadTrack *t = seg->m_track;
        unsigned short node = m_racer->progress.roadNode + i;
        if (node >= t->m_count) {
            if (!t->m_loops)
                break;
            node -= t->m_count;
        }
        // In all walks: every node field must be read through the segment again, without a local, and `id` before `nx`.
        if ((seg->m_track->m_nodes[node].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
            AddSpan(seg, node,
                    (seg->m_track->m_nodes[node].m_seg[0] == 0xFF || seg->m_track->m_nodes[node].m_seg[1] == 0xFF)
                        ? OBSTACLE_BLOCKED_EDGE : OBSTACLE_BLOCKED_BETWEEN,
                    time, dist);
        // The lanes beside it on side 0, then on side 1.
        unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
        unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
        while (id != 0xFF) {
            CRoadSeg *s = &g_roadSegs[id];
            if ((s->m_track->m_nodes[nx].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
                if (s->m_track->m_nodes[nx].m_seg[0] != 0xFF && s->m_track->m_nodes[nx].m_seg[1] != 0xFF)
                    AddSpan(s, nx, OBSTACLE_BLOCKED_BETWEEN, time, dist);
                else if (i == 0)
                    AddSpan(s, nx, OBSTACLE_BLOCKED_EDGE, time, dist);
            }
            id = s->m_track->m_nodes[nx].m_seg[0];
            nx = s->m_track->m_nodes[nx].m_next[0];
        }
        seg = m_racer->progress.roadSegment;
        node = m_racer->progress.roadNode + i;
        if (node >= seg->m_track->m_count && seg->m_track->m_loops)
            node -= seg->m_track->m_count;
        id = seg->Node(node)->m_seg[1];
        nx = seg->Node(node)->m_next[1];
        while (id != 0xFF) {
            CRoadSeg *s = &g_roadSegs[id];
            if ((s->m_track->m_nodes[nx].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) {
                if (s->m_track->m_nodes[nx].m_seg[0] != 0xFF && s->m_track->m_nodes[nx].m_seg[1] != 0xFF)
                    AddSpan(s, nx, OBSTACLE_BLOCKED_BETWEEN, time, dist);
                else if (i == 0)
                    AddSpan(s, nx, OBSTACLE_BLOCKED_EDGE, time, dist);
            }
            id = s->m_track->m_nodes[nx].m_seg[1];
            nx = s->m_track->m_nodes[nx].m_next[1];
        }
    }
    if (m_racer->progress.Planner().m_aimAtTarget)
        return;
    // The lanes it may use only with permission, at its own node.
    for (i = 0; i < 1; i++) {
        CRoadSeg *seg = m_racer->progress.roadSegment;
        unsigned short node = m_racer->progress.roadNode + i;
        dist = (float)i * g_aiTuning.m_extraSoftNoGoOffsetDistFuture + g_aiTuning.m_avoidSoftNoGoOffsetDistance;
        time = (float)i * g_aiTuning.m_extraSoftNoGoOffsetTimeFuture + g_aiTuning.m_avoidSoftNoGoOffsetTime;
        if (node >= seg->m_track->m_count) {
            if (!seg->m_track->m_loops)
                return;
            node -= seg->m_track->m_count;
        }
        if ((seg->m_track->m_nodes[node].m_flags & NODEKIND_MASK) == NODEKIND_RESTRICTED)
            AddSpan(seg, node, OBSTACLE_RESTRICTED, time, dist);
        unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
        unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
        // The `done` flag must stay in both walks (another loop shape otherwise); the segment's address is only taken once
        // the node ahead is clear.
        bool done = false;
        while (!done) {
            if (id == 0xFF) {
                done = true;
            } else {
                if (!ClearAheadInline(g_roadSegs[id].m_track, nx, 1))
                    break;
                CRoadSeg *s = &g_roadSegs[id];
                if ((s->m_track->m_nodes[nx].m_flags & NODEKIND_MASK) == NODEKIND_RESTRICTED)
                    AddSpan(s, nx, OBSTACLE_RESTRICTED, time, dist);
                id = s->m_track->m_nodes[nx].m_seg[0];
                nx = s->m_track->m_nodes[nx].m_next[0];
            }
        }
        seg = m_racer->progress.roadSegment;
        node = m_racer->progress.roadNode;
        id = seg->m_track->m_nodes[node].m_seg[1];
        nx = seg->m_track->m_nodes[node].m_next[1];
        done = false;
        while (!done) {
            if (id == 0xFF) {
                done = true;
            } else {
                if (!ClearAheadInline(g_roadSegs[id].m_track, nx, 1))
                    break;
                CRoadSeg *s = &g_roadSegs[id];
                if ((s->m_track->m_nodes[nx].m_flags & NODEKIND_MASK) == NODEKIND_RESTRICTED)
                    AddSpan(s, nx, OBSTACLE_RESTRICTED, time, dist);
                id = s->m_track->m_nodes[nx].m_seg[1];
                nx = s->m_track->m_nodes[nx].m_next[1];
            }
        }
    }
}

// FUNCTION: 0x0016fb50
// The risk at a position on any lane (`seg` is the node there): `pos` is turned into a fraction across
// the whole road there (`here` is its width), scaled to the width of the road at the racer and looked up in the map (GetChannelRisk).
// Returns the channel's kind (EObstacle); OBSTACLE_NONE with all three risks at 0 when there is no map or the lane has no width.
int CB3AIAvoidanceMap::CalcRiskOfPosition(CRoadSeg *lane, unsigned short seg, const CVec4 *pos,
                                          float *average, float *crowded, float *largest)
{
    *average = 0.0f;
    *crowded = 0.0f;
    *largest = 0.0f;
    if (m_roadWidth == 0.0f)
        return OBSTACLE_NONE;
    float here = AILaneTotalWidth(seg, lane, seg);
    if (Abs(here) <= kNearZero)
        return OBSTACLE_NONE;
    float len = (seg != m_racer->progress.roadNode || lane != m_racer->progress.roadSegment)
                    ? AILaneTotalWidth(m_racer->progress.roadNode, m_racer->progress.roadSegment, m_racer->progress.roadNode)
                    : here;
    CVec4 edge;
    AILanePoint((CAISegHolder *)lane, seg, ROADEDGE_SIDE0, &edge);
    CVec4 dir;
    AILaneRight(lane, seg, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float fromEdge = Vec4Sub(*pos, edge).Dot(dir);
    float fromCar = (fromEdge / here - (m_roadWidth - m_carFromRight) / m_roadWidth) * len;
    fromCar *= krInvMoveTime;
    int channel = (int)(-fromCar - -128.0f);
    channel = Max(channel, 0);
    int idx = Min(channel, 255);
    GetChannelRisk(idx, average, crowded, largest);
    return m_obstacleKind[idx];
}

// FUNCTION: 0x0016fcd0
// Risk summary of one channel (risk = 8 - free space): *average over the car's width (the m_carChannels channels from
// `channel` towards the car; one that only needs permission counts as 0), *crowded = the sum over the channels with less than 2 s
// free between `channel` and the car's edge, *largest = the largest risk inside the width.
// For *crowded the game looks up the kind at [way + channel] but the free space at [way]: probably a mistake in the original. On the
// left half (channel >= 0x80) that reads past the kinds, into m_freeSpace.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *average, float *crowded, float *largest)
{
    const float secondsPerStep = 8.0f / 255.0f;
    *average = 0.0f;
    *crowded = 0.0f;
    if (channel < 0x80)     // both arms are equal: ONLY-MATCHING (places on the stack)
        *largest = 0.0f;
    else
        *largest = 0.0f;
    if (m_roadWidth == 0.0f)
        return;
    unsigned char width = m_carChannels;
    float risk;
    if (channel < 0x80) {
        if (width != 0) {
            for (int i = 0; i < m_carChannels; i++) {
                risk = 8.0f - m_freeSpace[channel + i] * secondsPerStep;
                if (m_obstacleKind[channel + i] == OBSTACLE_RESTRICTED)
                    risk = 0.0f;
                *average = *average + risk;
                *largest = MaxF(*largest, risk);
            }
            *average = *average / (float)m_carChannels;
        } else {
            *average = 8.0f - m_freeSpace[channel] * secondsPerStep;
        }
        int way = m_carLowChannel;
        for (; way >= channel; way--) {
            float freeHere = m_freeSpace[way] * secondsPerStep;
            if (freeHere < 2.0f && m_obstacleKind[way + channel] != OBSTACLE_RESTRICTED)
                *crowded = (8.0f - freeHere) + *crowded;
        }
    } else {
        if (width != 0) {
            for (int i = 0; i < m_carChannels; i++) {
                risk = 8.0f - m_freeSpace[channel - i] * secondsPerStep;
                if (m_obstacleKind[channel - i] == OBSTACLE_RESTRICTED)
                    risk = 0.0f;
                *average = *average + risk;
                *largest = MaxF(*largest, risk);
            }
            *average = *average / (float)m_carChannels;
        } else {
            *average = 8.0f - m_freeSpace[channel] * secondsPerStep;
        }
        int way = m_carHighChannel;
        for (; way <= channel; way++) {
            float freeHere = m_freeSpace[way] * secondsPerStep;
            if (freeHere < 2.0f && m_obstacleKind[way + channel] != OBSTACLE_RESTRICTED)
                *crowded = (8.0f - freeHere) + *crowded;
        }
    }
}

// FUNCTION: 0x00170100
// Sets the channels the racer's own car covers around the middle (0x80): m_carLowChannel .. m_carHighChannel and their number m_carChannels, from the
// car's length and width and how far it is turned against the road.
void CB3AIAvoidanceMap::CalculateCarCoverage()
{
    float alongRoad = Abs(m_racer->progress.Planner().m_spline.m_firstDir.Dot(m_racer->progress.car->m_matrix->row[2]));
    float acrossRoad = Abs(m_racer->progress.Planner().m_spline.m_firstLeft.Dot(m_racer->progress.car->m_matrix->row[2]));
    float fromWidth = alongRoad * 0.5f;
    fromWidth *= m_racer->progress.carWidth;
    float fromLength = acrossRoad * 0.3f;
    fromLength *= m_racer->progress.carLength;
    float half = fromLength + fromWidth;        // half of what the car takes up across the road, in metres
    float perMetre = krInvMoveTime;
    float halfChannels = perMetre * half;
    int whole = (int)halfChannels;
    int high = whole + 0x81, low;
    if (high >= 0x100) {
        high = 0xFF;
        low = high - 2 * whole;
    } else {
        low = (int)((0.0f - half) * perMetre) + 0x7F;
        if (low < 0) {
            low = 0;
            high = 2 * whole;
        }
    }
    m_carHighChannel = (unsigned char)high;
    m_carLowChannel = (unsigned char)low;
    unsigned char channels = (unsigned char)halfChannels;
    m_carChannels = (unsigned char)((channels + 1) * 2);
}

// FUNCTION: 0x00170260
// Places the racer in the map: m_edgeLeft/m_edgeRight are the two edges of the road at the racer's position (the road
// points of its node and the next, interpolated by how far along it is), m_acrossDir the flat direction from
// edge 1 to edge 0 (the map's width axis; if the edges coincide it is made from the road's direction, but points the other way, to
// the right: probably a mistake of the original), m_roadWidth the road width, m_carPos the car's
// position, and m_carFromRight / m_carFromLeft its signed offsets from the two edges.
// Must stay as they are: the road segment read again through m_racer inside the first tests, one node index `n`, no local for
// the point table.
void CB3AIAvoidanceMap::CalculateCarPositionInMap()
{
    // The outermost lane on side 0, and the points of its outer edge here and at the next node.
    CRacer *racer = m_racer;
    unsigned short n = racer->progress.roadNode;
    CRoadSeg *lane = racer->progress.roadSegment;
    unsigned short leftNode;
    CRoadSeg *outer;
    unsigned char other = 0xFF;
    if (lane->m_track->m_nodes[n].m_seg[0] == 0xFF) {
        other = (m_racer->progress.roadSegment)->Node(n)->m_seg[1];
        leftNode = (m_racer->progress.roadSegment)->Node(n)->m_next[1];
    }
    if (other == 0xFF) {
        outer = lane->StepSeg(&n, 0);
    } else {
        outer = g_roadSegs[other].StepSeg(&leftNode, 0);
        n = leftNode;                   // the stepped node
    }
    const CAILaneLink *pts = &((const CAILaneLink *)outer->m_track->m_points)[n];
    unsigned short leftHere = pts[0].m_a, leftNext = pts[1].m_a;

    // The same on side 1.
    racer = m_racer;
    n = racer->progress.roadNode;
    lane = racer->progress.roadSegment;
    unsigned short rightNode;
    other = 0xFF;
    if (lane->m_track->m_nodes[n].m_seg[1] == 0xFF) {
        other = (m_racer->progress.roadSegment)->Node(n)->m_seg[0];
        rightNode = (m_racer->progress.roadSegment)->Node(n)->m_next[0];
    }
    if (other == 0xFF) {
        outer = lane->StepSeg(&n, 1);
    } else {
        outer = g_roadSegs[other].StepSeg(&rightNode, 1);
        n = rightNode;
    }
    pts = &((const CAILaneLink *)outer->m_track->m_points)[n];
    unsigned short rightHere = pts[0].m_b, rightNext = pts[1].m_b;

    // The two edges level with the car, the way across between them, and the car's distance from each.
    float along = m_racer->progress.sliceFrac;
    if (leftHere == rightHere)
        along = 1.0f;
    else if (leftNext == rightNext)
        along = 0.0f;
    m_edgeLeft = Lerp(((const CVec4 *)g_trackDataTables[4])[leftHere], ((const CVec4 *)g_trackDataTables[4])[leftNext], along);
    m_edgeRight = Lerp(((const CVec4 *)g_trackDataTables[4])[rightHere], ((const CVec4 *)g_trackDataTables[4])[rightNext], along);
    m_acrossDir = Vec4Sub(m_edgeLeft, m_edgeRight);
    m_acrossDir.y = 0.0f;
    if (kVec4ZeroLenSq > LengthSq(m_acrossDir))
        m_acrossDir = -Vec4Cross(g_vecUp, m_racer->progress.RoadDirection());
    m_roadWidth = m_acrossDir.NormaliseLength();
    CCarEntity *car = m_racer->progress.car;
    CVec4 pos = car->m_matrix->row[3];
    m_carPos = pos;
    m_carFromRight = Vec4Sub(m_carPos, m_edgeRight).Dot(m_acrossDir);
    m_carFromLeft = 0.0f - Vec4Sub(m_carPos, m_edgeLeft).Dot(m_acrossDir);
}

// FUNCTION: 0x001705f0
// Resets one AI driver and gives its parts their pointers to the car and the planner; called for each of them by
// CB3World::Construct (0x1A9EC0, 0x1A9F00). All pointers must be written through `raw`, planner+0 as well.
void ResetAIDriver(CB3AICar *self, int)
{
    if (g_aiTotalMonitorId == -1)
        g_aiTotalMonitorId = 0;
    if (g_raceCarMonitorId == -1)
        g_raceCarMonitorId = 0;
    if (g_aiMonitorId == -1)
        g_aiMonitorId = 0;
    if (g_aiCarMonitorId == -1)
        g_aiCarMonitorId = 0;
    self->m_loadState = 0;
    if (g_aiDriverMonitorId == -1)
        g_aiDriverMonitorId = 0;
    CAIPlanner *planner = &self->m_planner;
    AIResetShared();
    void **raw = (void **)self;
    raw[0x21A0 / 4] = self;
    raw[0x2160 / 4] = self;
    raw[0x2164 / 4] = planner;
    raw[0x1A00 / 4] = planner;
    raw[0x1A04 / 4] = self;
    raw[0x1A08 / 4] = planner;
    raw[0x2150 / 4] = planner;
    raw[0x2154 / 4] = self;
    raw[0x2158 / 4] = planner;
    ResetModelState(self);
    self->m_kind = RACERKIND_AI;
    self->m_loadState = 1;
}

// ==== data this file owns ====
int g_aiAvoidanceMonitorId = -1;                                     // 0x003F72C0
int g_aiTotalMonitorId = -1;                                     // 0x003F72C4
int g_aiMonitorId = -1;                                     // 0x003F72C8
int g_aiCarMonitorId = -1;                                     // 0x003F72CC
int g_raceCarMonitorId = -1;                                     // 0x003F72D0
int g_aiDriverMonitorId = -1;                                     // 0x003F72D4
int g_aiTargetMonitorId = -1;                                     // 0x003F72D8
// ==== end of data ====
