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
#include "ai/aidriver.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/vehiclemodel.h"
#include "core/maths.h"
#include "core/conv.h"
#include "hud/racestate.h"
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
// The distance (up to 500 m) to what is in channel i.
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
    m_side = 0x10;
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
    if (racer->progress.Planner().m_cornerKind == 0)
        return true;
    return false;
}

static __forceinline bool IsCornerFollowed(int state)
{
    return state == 1 || state == 2;
}

static __forceinline bool IsTurning(CRacer *racer)
{
    return CornerIsKnown(racer) && IsCornerFollowed(racer->progress.Planner().m_cornerStage);
}

// FUNCTION: 0x0016c4b0
// Picks the point the AI aims at from the map. With less than 4 s free in the channels the car takes up itself, it looks for
// the nearest gap on each side and takes the one with less risk, except where the corner it is taking asks for one side
// (m_cornerSide 4 / 2); m_side says which (1 = left, 2 = right, 0x10 = none). On a clear road it heads for the best channel.
// m_target is the point, m_targetDir the direction to it, m_timeToTarget the seconds to it at the present speed, and
// m_targetSpeed the speed to ask for: lower with something less than 10, 20 or 30 m ahead or with most channels risky.
void CB3AIAvoidance::GenerateTarget()
{
    int mode = 0;
    if (IsTurning(m_owner))
        mode = m_owner->progress.Planner().m_cornerSide;
    int first = m_carLowChannel;
    float minFree, minC;
    m_rightRisk = 0.0f;
    m_leftRisk = 0.0f;
    m_side = 0x10;
    minFree = GetFreeSpace(first);
    minC = GetCoverValue(first);
    for (int i = first + 1; i <= m_carHighChannel; i++) {
        float f = GetFreeSpace(i);
        minFree = MinF(minFree, f);
        float c = GetCoverValue(i);
        minC = MinF(minC, c);
    }
    int L, R;
    if (4.0f > minFree) {
        // The nearest gap towards the higher channels.
        int i = m_carLowChannel;
        float t1 = minFree - krFreeSpaceMargin;
        float prev = minFree;
        if (t1 < 0.0f)
            t1 = 0.0f;
        if (i <= 0xFF) {
            int hi8 = m_carHighChannel;
            int d = i - m_carChannels;
            do {
                // The free space must be asked for at each use, without a local.
                if (d > hi8) {
                    if (t1 > GetFreeSpace(i)) {
                        i--;
                        break;
                    }
                } else if (t1 > GetFreeSpace(i)) {
                    if (!(GetFreeSpace(i) >= minFree))
                        break;
                    i++;
                    d++;
                    continue;
                }
                if (GetFreeSpace(i) >= prev)
                    t1 = GetFreeSpace(i) - krFreeSpaceMargin;
                prev = GetFreeSpace(i);
                i++;
                d++;
            } while (i <= 0xFF);
        }
        int j = i;
        if (i > m_carLowChannel) {
            while (j > m_carLowChannel) {
                if (t1 > GetFreeSpace(j)) {
                    j++;
                    break;
                }
                j--;
            }
        }
        // The middle of the gap. Must go into L itself and be clamped there (R below as well).
        L = (j + i) / 2;
        L = Clamp(L, 1, 0xFF);
        // The same towards the lower channels.
        float prev2 = minFree;
        int k = m_carHighChannel;
        float t2 = minFree - krFreeSpaceMargin;
        if (t2 < 0.0f)
            t2 = 0.0f;
        if (k >= 0) {
            int d2 = m_carChannels + k;
            do {
                if (d2 < m_carLowChannel) {
                    if (t2 > GetFreeSpace(k)) {
                        k++;
                        break;
                    }
                } else if (t2 > GetFreeSpace(k)) {
                    if (!(GetFreeSpace(k) >= minFree))
                        break;
                    k--;
                    d2--;
                    continue;
                }
                if (GetFreeSpace(k) >= prev2)
                    t2 = GetFreeSpace(k) - krFreeSpaceMargin;
                prev2 = GetFreeSpace(k);
                k--;
                d2--;
            } while (k >= 0);
        }
        int m = k;
        if (k < m_carHighChannel) {
            while (m < m_carHighChannel) {
                if (t2 > GetFreeSpace(m)) {
                    m--;
                    break;
                }
                m++;
            }
        }
        R = (m + k) / 2;
        R = Clamp(R, 0, 0xFE);
        // The risk of each side: the average over the car's width there, plus the crowded channels on the way.
        m_leftRisk = 0.0f;
        for (int q = 0; q < m_carChannels; q++)
            m_leftRisk += 8.0f - GetFreeSpace(L - q);
        float n = (float)m_carChannels;
        // Both averages must stay in the members (no locals) and be written as divisions.
        m_leftRisk /= n;
        m_leftRiskSum = 0.0f;
        for (int j2 = m_carLowChannel; j2 <= L; j2++) {
            if (GetFreeSpace(j2) < 2.0f)
                m_leftRiskSum += 8.0f - GetFreeSpace(j2);
        }
        m_rightRisk = 0.0f;
        for (int q = 0; q < m_carChannels; q++)
            m_rightRisk += 8.0f - GetFreeSpace(R + q);
        m_rightRisk /= n;
        m_rightRiskSum = 0.0f;
        for (int j2 = m_carHighChannel; j2 >= R; j2--) {
            if (GetFreeSpace(j2) < 2.0f)
                m_rightRiskSum += 8.0f - GetFreeSpace(j2);
        }
        float leftSum = m_leftRiskSum + m_leftRisk;
        float rightSum = m_rightRisk + m_rightRiskSum;
        float acc = 0.0f;
        for (int q = 0; q < m_carChannels; q++) {
            // must be indexed off the member at each use, without a local for the index
            if (m_obstacleKind[m_carLowChannel + q] > 1 && m_obstacleKind[m_carLowChannel + q] < 5)
                acc += 8.0f - GetFreeSpace(m_carLowChannel + q);
        }
        acc /= n * 8.0f;                // from here the share of risky channels (0..1)
        if ((m_rightRisk == 8.0f || (mode != 4 && m_leftRisk != 8.0f)) && m_carHighChannel != L &&
            ((m_leftRisk != 8.0f && (mode == 2 || m_rightRisk == 8.0f)) || m_carLowChannel == R || rightSum > leftSum)) {
            m_target = m_owner->progress.Planner().m_spline.m_lastRight * ((float)(L - m_carHighChannel) * 0.2f);
            m_side = 1;
        } else {
            m_target = m_owner->progress.Planner().m_spline.m_lastRight * ((float)(R - m_carLowChannel) * 0.2f);
            m_side = 2;
        }
        float ms = MaxF(5.0f, (minC / g_aiTuning.m_avoidSteeringFactor) * 2.0f);
        CVec4 pos = CarPosition(m_owner->progress.car);
        m_target += Vec4Add(m_owner->progress.Planner().m_spline.m_lastDir * ms, pos);
        minC = k500;                    // must be the same variable again
        int q4 = (m_carHighChannel - m_carLowChannel) / 4;
        int b = m_carHighChannel - q4;
        int a = m_carLowChannel + q4;
        for (; a < b; a++) {
            if (krMinAvoidSpeed > m_48c || m_obstacleKind[a] != 6)
                minC = MinF(minC, GetCoverValue(a));
        }
        if (minC < 10.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt10mAway;
        else if (minC < 20.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt20mAway;
        else if (minC < 30.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt30mAway;
        else if (acc > 0.9f) {
            if (acc > 0.95f)
                m_targetSpeed = g_aiTuning.m_speedRiskGt095;
            else
                m_targetSpeed = g_aiTuning.m_speedRiskGt09;
        } else {
            m_targetSpeed = m_planner->m_roadSpeed;
        }
    } else {
        int best = AIFindBestChannel(this);
        m_target = m_owner->progress.Planner().m_spline.m_lastRight * ((float)(best - 0x80) * 0.2f);
        // Both arms must set `car` (the address of the pointer), then `owner`, in front of the call; the car is read again
        // through it below.
        CRacer *owner;
        CCarEntity **car;
        float speed;
        if (m_planner->m_cornerKind == 0 && m_planner->m_cornerStage != 0) {
            car = &m_owner->progress.car;
            owner = m_owner;
            speed = ((CVehicle *)m_owner->progress.car)->GetSpeed();
        } else {
            car = &m_owner->progress.car;
            owner = m_owner;
            speed = ((CVehicle *)m_owner->progress.car)->GetSpeed() * 4.0f;
        }
        m_target = Vec4Add(CarPosition(*car), Vec4Add(owner->progress.Planner().m_spline.m_lastDir * speed, m_target));
        for (int i = m_carLowChannel; i >= m_carLowChannel - 4; i--) {
            if (i >= 0 && GetFreeSpace(i) < 1.0f) {
                m_rightRisk = 1.0f;
                if (best < m_carLowChannel) {
                    CVec4 p = m_owner->progress.car->m_matrix->row[3];
                    float sp = ((CVehicle *)m_owner->progress.car)->GetSpeed() * 10.0f;
                    m_target = Vec4Add(p, m_owner->progress.Planner().m_spline.m_lastDir * sp);
                }
            }
        }
        for (int i = m_carHighChannel; i >= m_carHighChannel + 4; i++) {      // never runs: the game has the wrong comparison here (meant <=)
            if (i < 0x100 && GetFreeSpace(i) < 1.0f) {
                m_leftRisk = 1.0f;
                if (best > m_carHighChannel) {
                    CVec4 p = m_owner->progress.car->m_matrix->row[3];
                    float sp = ((CVehicle *)m_owner->progress.car)->GetSpeed() * 10.0f;
                    m_target = Vec4Add(p, m_owner->progress.Planner().m_spline.m_lastDir * sp);
                }
            }
        }
        L = best;
        R = best;
        minC = k500;                    // must be the same variable again
        int q4 = (m_carHighChannel - m_carLowChannel) / 4;
        int b = m_carHighChannel - q4;
        int a = m_carLowChannel + q4;
        for (; a < b; a++) {
            if (krMinAvoidSpeed > m_48c || m_obstacleKind[a] != 6)
                minC = MinF(minC, GetCoverValue(a));
        }
        if (minC < 10.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt10mAway;
        else if (minC < 20.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt20mAway;
        else if (minC < 30.0f)
            m_targetSpeed = g_aiTuning.m_speedCarLt30mAway;
        else
            m_targetSpeed = m_planner->m_roadSpeed;
    }
    m_targetDir = Vec4Sub(m_target, CarPosition(m_owner->progress.car));
    if (IsNearZero(m_targetDir))
        m_targetDir = m_owner->progress.car->m_matrix->row[2];
    if (((CVehicle *)m_owner->progress.car)->GetSpeed() > 1.0f)
        m_timeToTarget = m_targetDir.Length() / ((CVehicle *)m_owner->progress.car)->GetSpeed();
    else
        m_timeToTarget = m_targetDir.Length();
    m_targetDir.Normalise();
    m_leftChannel = (unsigned char)L;
    m_rightChannel = (unsigned char)R;
}

// Clears the three per-channel tables (shared by Prepare and Update).
static __forceinline void ClearTables(CB3AIAvoidanceMap *map)
{
    for (int i = 0; i < 256; i++) {
        map->m_freeSpace[i] = 0xFF;
        float scaled = ClampF(k500, -500.0f, k500) * 32767.0f;
        map->m_coverDist[i] = (short)(scaled * 0.002f);
        map->m_obstacleKind[i] = 0;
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
// "blind": nothing is entered, so it avoids nothing.
void CB3AIAvoidanceMap::Update(bool crashing)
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
            if (crashing) {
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
        if ((t->m_nodes[from].m_flags & 7) == 5)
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
// blocked (kind 5).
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

// The road node that holds the position of `ctx`: starts at the racer's node (`side` metres ahead of it when positive)
// and follows the node flags, at most 0x80 steps.
static __forceinline void SweepKey(CB3AIAvoidanceMap *map, float side, CWorldPos *ctx, CRoadSeg **outSeg, unsigned short *outNode)
{
    int dir = 0x10;
    int iter = 0;
    unsigned short node;
    // MATCH_VOLATILE (ONLY-MATCHING): the game loads map->m_racer three times here (0x16D43B, 0x16D468, 0x16D47A).
    CRoadSeg *seg = (*(CRacer *MATCH_VOLATILE *)&map->m_racer)->progress.roadSegment;
    if (side > 0.0f)
        node = map->m_racer->progress.roadNode - (int)(side * (-1.0f / 6.0f));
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
        if (f & 4) {
            if (dir == 8)
                break;
            node++;
            if (node >= seg->m_track->m_count) {
                if (!seg->m_track->m_loops) {
                    node = seg->m_track->m_count - 1;
                    break;
                }
                node -= seg->m_track->m_count;
            }
            dir = 4;
        } else if (f & 8) {
            if (dir == 4)
                break;
            if (node == 0) {
                if (!seg->m_track->m_loops)
                    break;
                node = seg->m_track->m_count - 1;
            } else {
                node--;
            }
            dir = 8;
        } else if (f & 1) {
            if (dir == 2)
                break;
            unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
            unsigned short next = seg->m_track->m_nodes[node].m_next[0];
            if (id == 0xFF || !ClearAheadSeen(g_roadSegs[id].m_track, next, 1))
                break;
            node = next;
            dir = 1;
            seg = &g_roadSegs[id];
        } else if (f & 2) {
            if (dir == 1)
                break;
            unsigned char id = seg->m_track->m_nodes[node].m_seg[1];
            unsigned short next = seg->m_track->m_nodes[node].m_next[1];
            if (id == 0xFF || !ClearAheadSeen(g_roadSegs[id].m_track, next, 1))
                break;
            node = next;
            dir = 2;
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

// Steps the pair along the road by `side` metres, at most 0x10 nodes, when the node itself is blocked. `side` must be the
// caller's own parameter, and the subtraction must be written in each arm.
static __forceinline void SweepStep(CRoadSeg **outSeg, unsigned short *outNode, float &side)
{
#define DIST(n) (seg->m_track->m_distances[n].m_atEnd)
    CRoadSeg *seg = *outSeg;
    unsigned short node = *outNode;
    if (!seg->m_track->ClearAhead(node, 1)) {
        for (int n = 0; n < 0x10; n++) {
            if (side < 0.0f)
                break;
            if (node > 0)
                side -= DIST(node) - DIST(node - 1);
            else
                side -= DIST(node);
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

// CRoadSeg::GetRightVector and AILaneRight 0x174880 (the two sideways vectors of the lane at `node`), expanded in the second half
// of AIAddSweptBox. The forward vector must be the helper's own local.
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
// Adds the box swept by a car (the two world rows p0/p1, at0/at1 the matching directions, `box` its two corner
// rows) to the map's channels: finds the road node holding p0 (walking the lanes from the racer node), turns
// p0/p1 into offsets along the road, and lowers the free-space (m_freeSpace, with its kind in m_obstacleKind) and cover (m_coverDist)
// of every channel between them. `side` > 0 starts that many metres ahead of the racer node.
void __stdcall AIAddSweptBox(CB3AIAvoidanceMap *map, int kind, float side, float dist, float cover,
                             CVec4 *p0, CVec4 *p1, CVec4 *at0, CVec4 *at1, const CVec4 *box)
{
    CWorldPos *ctx = (CWorldPos *)p0;
    CRoadSeg *seg;
    unsigned short node;
    unsigned short rn;                  // the node of `seg` beside the racer's (set when `found`)
    __m128 bn, cn;
    float A, B, E0, E1, t0, t1, acc, s, lenL, lenR;

    // Must be one set of five vectors for both halves (places on the stack).
    CVec4 d, cr, b, c, pt;
    // The road node at p0, and whether the racer's own lane leads there (`found`).
    CB3AIAvoidanceMap *const &mapRef = map;     // the walk must read `map` through a reference
    SweepKey(mapRef, side, ctx, &seg, &node);
    int found = seg->OutsideFlags(node, ctx) == 0;
    if (found) {
        CRoadSeg *lane = map->m_racer->progress.roadSegment;
        unsigned short start = map->m_racer->progress.roadNode;
        if (lane == seg) {
            rn = start;
        } else {
            found = SweepFind(lane, start, seg, 0, &rn);
            if (!found) {
                // ONLY-MATCHING: `found` is 0 here, so this is always the racer's lane; without `found ? lane :` the compiler
                // chooses other registers (0x16D744..0x16D764).
                CRoadSeg *again = found ? lane : map->m_racer->progress.roadSegment;
                found = SweepFind(again, map->m_racer->progress.roadNode, seg, 1, &rn);
            }
        }
    }

    // A and B: how far across the road p0 and p1 lie, counted from the racer and scaled from the width of the road there to its
    // width at the racer. E0 and E1: half the width that the turned box takes up at each end.
    if (found) {
    {
        const CAILaneLink *lk = (const CAILaneLink *)seg->m_track->m_points;
        pt.v = ((const CVec4 *)g_trackDataTables[4])[lk[node].m_b].v;
    }
    seg->GetRightVector(node, &cr);
    cr.y = 0.0f;
    cr.Normalise();
    d = Vec4Sub(*p0, pt);
    d.y = 0.0f;
    s = d.Dot(cr);
    lenL = ((CAILaneView *)seg)->GetWidth(node);
    lenR = ((CAILaneView *)seg)->GetWidth(rn);
    if (!IsNearZero(lenL) && !IsNearZero(lenR))
        t0 = (s / lenL) * lenR;
    else
        t0 = 0.0f;
    acc = 0.0f;
    {
        const CRoadNode *nd = &seg->m_track->m_nodes[rn];
        unsigned char id = nd->m_seg[1];
        unsigned short n = nd->m_next[1];
        while (LaneIsDriveable(id, n)) {
            CRoadSeg *s2 = &g_roadSegs[id];
            acc = ((CAILaneView *)s2)->GetWidth(n) + acc;
            nd = &s2->m_track->m_nodes[n];
            id = nd->m_seg[1];
            n = nd->m_next[1];
        }
    }
    A = acc + t0 - map->m_carFromRight;
    {
        seg->GetRoadDirection(node, &b);
        AILaneRight(seg, node, &c);
        b.y = 0.0f;
        c.y = 0.0f;
        b.Normalise();
        c.Normalise();
        // The weights must multiply the cosines, not the finished products (another rounding).
        {
            bn = b.v;
            float ax = Abs(DotV(bn, *at0));
            cn = c.v;
            float az = Abs(DotV(cn, *at0));
            E0 = (box[0].z - box[1].z) * (az * 0.3f) + (box[0].x - box[1].x) * (ax * 0.5f);
        }
        d = Vec4Sub(*p1, pt);
        d.y = 0.0f;
        s = d.Dot(cr);
        lenL = ((CAILaneView *)seg)->GetWidth(node);
        lenR = ((CAILaneView *)seg)->GetWidth(rn);
        if (IsNearZero(lenL) || IsNearZero(lenR))
            t0 = 0.0f;                      // must be t0 again, not a second variable
        else
            t0 = (s / lenL) * lenR;
        B = acc + t0 - map->m_carFromRight;
        {
            float ax = Abs(DotV(bn, *at1));
            float az = Abs(DotV(cn, *at1));
            E1 = (box[0].z - box[1].z) * (az * 0.3f) + (box[0].x - box[1].x) * (ax * 0.5f);
        }
    }
    } else {
    // The racer's lane does not reach the node: step along the road by `side` metres.
    SweepStep(&seg, &node, side);
    AILanePoint((CAISegHolder *)seg, node, 2, &pt);
    SweepLeftVec(seg, node, &cr);
    cr.y = 0.0f;
    cr.v = NormalisedV(cr.v);           // expanded in the game (0x16DD57..), while the other four are calls
    d = Vec4Sub(*p0, pt);
    d.y = 0.0f;
    s = d.Dot(cr);
    if (s > map->m_roadWidth * 0.5f) {
        CVec4 edge, right;              // must be this arm's own pair
        AILanePoint((CAISegHolder *)seg, node, 1, &edge);
        SweepRightVec(seg, node, &right);
        right.y = 0.0f;
        right.Normalise();
        d = Vec4Sub(*p0, edge);
        d.y = 0.0f;
        float s2 = d.Dot(right);
        LengthV(right);                 // the game drops the result too
        lenL = AILaneTotalWidth(node, seg, node);
        if (IsNearZero(lenL)) {
            t0 = 0.0f;
        } else {
            lenR = AILaneTotalWidth(map->m_racer->progress.roadNode, map->m_racer->progress.roadSegment, map->m_racer->progress.roadNode);
            t0 = lenR * (s2 / lenL);
        }
        A = map->m_carFromLeft - t0;
    } else {
        lenL = AILaneTotalWidth(node, seg, node);
        if (IsNearZero(lenL)) {
            t0 = 0.0f;
        } else {
            lenR = AILaneTotalWidth(map->m_racer->progress.roadNode, map->m_racer->progress.roadSegment, map->m_racer->progress.roadNode);
            t0 = lenR * (s / lenL);
        }
        A = t0 - map->m_carFromRight;
    }
    seg->GetRoadDirection(node, &b);
    SweepRightVec(seg, node, &c);
    b.y = 0.0f;
    c.y = 0.0f;
    bn = b.v;
    cn = c.v;
    bn = NormalisedV(bn);
    cn = NormalisedV(cn);
    {
        float ax = Abs(DotV(bn, *at0));
        float az = Abs(DotV(cn, *at0));
        float wz = az * 0.3f, ez = box[0].z - box[1].z, wx = ax * 0.5f, ex = box[0].x - box[1].x;
        E0 = ez * wz + ex * wx;
    }
    d = Vec4Sub(*p1, pt);
    d.y = 0.0f;
    s = d.Dot(cr);
    lenL = AILaneTotalWidth(node, seg, node);
    if (IsNearZero(lenL)) {
        t1 = 0.0f;                          // must be t1 here, although it is t0 at the same place of the first half
    } else {
        lenR = AILaneTotalWidth(map->m_racer->progress.roadNode, map->m_racer->progress.roadSegment, map->m_racer->progress.roadNode);
        t1 = lenR * (s / lenL);
    }
    B = t1 - map->m_carFromRight;
    {
        float ax = Abs(DotV(bn, *at1));
        float az = Abs(DotV(cn, *at1));
        E1 = (box[0].z - box[1].z) * (az * 0.3f) + (box[0].x - box[1].x) * (ax * 0.5f);
    }
    }

    // Lowers the free-space and cover values of the channels between the two ends. The loop must stand in both arms with
    // `lo` itself as the index, as in AddSpan 0x16F400.
    cover = (8.0f - cover) * map->m_riskFade + cover;
    dist = (k500 - dist) * map->m_riskFade + dist;
    if (A > B) {
        int hi = (int)((E0 + A) * krInvMoveTime) + 0x80;
        if (hi >= 0) {
            int lo = (int)((B - E1) * krInvMoveTime) + 0x80;
            if (lo < 0x100) {
                lo--;
                hi++;
                if (lo < 0)
                    lo = 0;
                if (hi >= 0x100)
                    hi = 0xFF;
                for (; lo <= hi; lo++) {
                    if (map->m_freeSpace[lo] * (8.0f / 255.0f) > cover) {
                        float bytes = cover * 255.0f;
                        map->m_freeSpace[lo] = (unsigned char)(bytes * 0.125f);
                        map->m_obstacleKind[lo] = (signed char)kind;
                    }
                    if (map->m_coverDist[lo] * (500.0f / 32767.0f) > dist * 1.5f) {
                        float scaled = ClampF(dist * 1.5f, -500.0f, k500) * 32767.0f;
                        map->m_coverDist[lo] = (short)(scaled * 0.002f);
                    }
                }
            }
        }
    } else {
        int hi = (int)((E1 + B) * krInvMoveTime) + 0x80;
        if (hi >= 0) {
            int lo = (int)((A - E0) * krInvMoveTime) + 0x80;
            if (lo < 0x100) {
                lo--;
                hi++;
                if (lo < 0)
                    lo = 0;
                if (hi >= 0x100)
                    hi = 0xFF;
                for (; lo <= hi; lo++) {
                    if (map->m_freeSpace[lo] * (8.0f / 255.0f) > cover) {
                        float bytes = cover * 255.0f;
                        map->m_freeSpace[lo] = (unsigned char)(bytes * 0.125f);
                        map->m_obstacleKind[lo] = (signed char)kind;
                    }
                    if (map->m_coverDist[lo] * (500.0f / 32767.0f) > dist * 1.5f) {
                        float scaled = ClampF(dist * 1.5f, -500.0f, k500) * 32767.0f;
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
// Adds one car (racecar or traffic) to the racer's avoidance map as a box swept along the closing direction:
// rel = our velocity - its velocity (normalised; the racer's forward row when tiny), dir/dist = from the racer
// to the car. A crashing racecar adds the box from where it is to where it will be in dtBetweenEndVehicle; any
// other car adds it at its position, with the time (m_freeSpace) and distance (cover) it will take to reach.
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
        float side = m_racer->progress.Planner().m_spline.m_firstDir.Dot(toBox);
        AIAddSweptBox(this, kind, side, dist, g_aiTuning.m_dtBetweenEndVehicle * 0.5f, &start, &end,
                      (CVec4 *)&m->row[2], (CVec4 *)&m->row[2], box);
        return;
    }
    if (racecar && dist > g_aiTuning.m_avoidLookAheadDistRacecars)
        return;
    float lat = m_racer->progress.Planner().m_spline.m_firstDir.Dot(diff);
    if (racecar && m_racer->progress.carLength * -0.5f > lat)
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
    float side = m_racer->progress.Planner().m_spline.m_firstDir.Dot(toBox);
    AIAddSweptBox(this, kind, side, reach * 0.6666667f, time, (CVec4 *)pos, (CVec4 *)pos,
                  (CVec4 *)&m->row[2], (CVec4 *)&m->row[2], box);
#undef car
}

// FUNCTION: 0x0016ea40
// Adds the racers close enough to matter as boxes (kind 5 for one that is crashing, else 6). After the first 10 s it leaves
// out the racer this one chases and human drivers who are not crashing; also a wreck that it took down itself.
void CB3AIAvoidanceMap::CheckRaceCar()
{
    if (m_racer->progress.state == RACESTATE_GRID)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *o = g_raceState.racers[i];
        if (o == m_racer)
            continue;
        if (m_racer->progress.time > kTen) {
            if (o == m_racer->progress.Planner().m_chasedRacer)
                continue;
            if (!o->progress.crashing && o->progress.kind == RACERKIND_PLAYER && !o->progress.aiControlled)
                continue;
        }
        if (o->progress.crashing && o->progress.takenDownBy == m_racer)
            continue;
        if (Abs(m_racer->Position().y - o->Position().y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        AddBox(&o->Matrix(), CVec4(g_slotCars[o->progress.slot].car->Velocity().v), o->progress.crashing, 1, o->progress.crashing ? 5 : 6,
               &((SCarPartModel *)o->model)->boxMax);
    }
}

// FUNCTION: 0x0016eb60
// Adds the near traffic cars as boxes (kind 4) unless they have crashed (flag 2 of m_flags). The velocity is the forward row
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
            vel = g_trafficFrames[d->m_leader->m_route->m_index].m.row[2] * d->m_leader->m_route->m_speed;
        } else
            vel = g_trafficFrames[d->m_route->m_index].m.row[2] * d->m_route->m_speed;
        if (d->m_flags & 2)
            continue;
        AddBox(&d->m_matrix, vel, false, 0, 4, &d->m_body->boxMax);
    }
}

// FUNCTION: 0x0016ec70
// For every crashed traffic car that would cross the racer's path soon: the car's velocity relative to the racer gives
// the time until they meet (`cover`, 0 when already within 12 m), and the box swept by the car's matrix from then on is
// added to the map. The end is moved by `cover` + the end-vehicle time from the start that was already moved by `cover`,
// so the sweep is longer than was probably meant.
void CB3AIAvoidanceMap::CheckCrashingTraffic()
{
    for (int i = 0; i < g_numCrashedTraffic; i++) {
        CAIFlowCar *car = (CAIFlowCar *)g_crashedTraffic[i];
        const CMatrix *cm = car->m_matrix;          // must be a local with both its uses, in front of r0
        CRacer *r0 = m_racer;
        CVec4 rel = Vec4Sub(((CAIFlowCar *)r0->progress.car)->m_vel, cm->row[2] * car->m_vel.w);
        float len;
        if (kVec4ZeroLenSq > LengthSq(rel)) {
            len = 0.01f;
            rel = r0->At();
        } else {
            len = rel.NormaliseLength();
            if (len < 0.01f)
                len = 0.01f;
        }
        CVec4 d = Vec4Sub(cm->row[3], m_carPos);
        if (Abs(d.y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        CRacer *r = m_racer;
        CVec4 dir;
        dir.v = r->progress.Planner().m_spline.m_firstDir.v;
        float side = dir.Dot(d);
        float lim = 0.0f - r->progress.carLength;
        if (lim > side)
            continue;
        // Must be a block of its own from here (places on the stack).
        {
        float dist = d.NormaliseLength();
        float cover;
        if (dist < 12.0f) {
            cover = 0.0f;
        } else {
            float dp = d.Dot(rel);
            if (dp < 0.01f)
                continue;
            cover = dist / (dp * len);
            if (cover < 0.0f)
                continue;
            cover = cover - g_aiTuning.m_dtBetweenEndVehicle * 0.5f;
            if (cover < 0.0f)
                cover = 0.0f;
            else if (cover > 8.0f)
                continue;
        }
        CMatrix m1;
        m1 = *car->m_matrix;
        CVec4 pos = m1.row[3];
        CVec4 vel;
        vel.v = car->m_vel.v;
        float t = cover;
        m1.row[3].v = _mm_add_ps(pos.v, _mm_mul_ps(vel.v, _mm_load1_ps(&t)));   // must be one expression, without a name for the product
        CMatrix m2;
        m2 = m1;
        float e = g_aiTuning.m_dtBetweenEndVehicle + cover;
        CVec4 v1 = vel * e;
        CVec4 racerPos = FlowCarPosition((CAIFlowCar *)r->progress.car);
        m2.row[3] = Vec4Add(m1.row[3], v1);
        float s2 = dir.Dot(Vec4Sub(m1.row[3], racerPos));
        AIAddSweptBox(this, 3, s2, dist, cover, &m1.row[3], &m2.row[3], &m1.row[2], &m2.row[2],
                      &g_trafficDrivers[car->m_slot].m_body->boxMax);
        }
    }
}

// FUNCTION: 0x0016f000
// Picks the channel the AI should aim at: every channel between the two edges of the road (0 and m_roadWidth, seen from the
// car at m_carFromRight) is scored by how free its neighbourhood is (five samples of the free space byte), weighted by a triangle
// over the map and a triangle over the road; the best score wins. The order of the statements in the loop and the
// extra parentheses in `b` must stay.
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
        float a = (float)i * (1.0f / 128.0f);
        float b = ((float)((i - lo) * 2)) / (float)(hi - lo);
        if (a > 1.0f)
            a = 2.0f - a;
        if (b > 1.0f)
            b = 2.0f - b;
        float score = b * a * w;
        if (score >= best) {
            best = score;
            pick = i;
        }
    }
    return pick;
}

// FUNCTION: 0x0016f400
// Marks the channels that the lane `seg` takes up beside the racer: its two edges between the road point `node` and
// the next are interpolated by how far along the racer is (+0x18CC), each turned into a signed
// channel by its distance across the map; every channel from one edge to the other whose stored free time is above
// `cover` gets `cover` (a byte, in 1/8 steps) and the kind `risk`, and whose stored distance (+0x240) is above `c` gets `c`.
void CB3AIAvoidanceMap::AddSpan(CRoadSeg *seg, unsigned short node, signed char risk, float cover, float c)
{
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    unsigned a0 = pts[node].m_a, b0 = pts[node].m_b, a1 = pts[node + 1].m_a, b1 = pts[node + 1].m_b;
    float t = MaxF(MinF(m_racer->progress.sliceFrac, 1.0f), 0.0f);
    const CVec4 *T = (const CVec4 *)g_trackDataTables[4];
    CVec4 q0 = Lerp(T[a0], T[a1], t);
    float d0 = Vec4Sub(q0, m_edgeRight).Dot(m_acrossDir) - m_carFromRight;
    T = (const CVec4 *)g_trackDataTables[4];
    CVec4 q1 = Lerp(T[b0], T[b1], t);
    float d1 = Vec4Sub(q1, m_edgeRight).Dot(m_acrossDir) - m_carFromRight;
    int hi = (int)(krInvMoveTime * d0) + 0x80;
    int lo = (int)(d1 * krInvMoveTime) + 0x80;
    if (hi < 0 || lo >= 0x100)
        return;
    if (lo < 0)
        lo = 0;
    if (hi >= 0x100)
        hi = 0xFF;
    for (; lo <= hi; lo++) {
        if (m_freeSpace[lo] * (8.0f / 255.0f) > cover) {
            float bytes = cover * 255.0f;
            m_freeSpace[lo] = (unsigned char)(bytes * 0.125f);
            m_obstacleKind[lo] = risk;
        }
        if (m_coverDist[lo] * (500.0f / 32767.0f) > c) {
            float scaled = ClampF(c, -500.0f, k500) * 32767.0f;
            m_coverDist[lo] = (short)(scaled * 0.002f);
        }
    }
}

// FUNCTION: 0x0016f6c0
// Marks the road's no-go zones in the map: for each of the next ten road points (the first with the hard
// offsets, the rest with the soft ones plus a growing future extra) the blocked nodes (kind 5) of its lane and of the
// lanes beside it are added as spans, entered as 1 at the edge of the road and as 2 between two lanes. Then, unless
// it steers straight at a target (m_aimAtTarget), the kind-4 nodes beside its own node, entered as 7.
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
        if ((seg->m_track->m_nodes[node].m_flags & 7) == 5)
            AddSpan(seg, node,
                    (seg->m_track->m_nodes[node].m_seg[0] == 0xFF || seg->m_track->m_nodes[node].m_seg[1] == 0xFF) ? 1 : 2,
                    time, dist);
        unsigned char id = seg->m_track->m_nodes[node].m_seg[0];
        unsigned short nx = seg->m_track->m_nodes[node].m_next[0];
        while (id != 0xFF) {
            CRoadSeg *s = &g_roadSegs[id];
            if ((s->m_track->m_nodes[nx].m_flags & 7) == 5) {
                if (s->m_track->m_nodes[nx].m_seg[0] != 0xFF && s->m_track->m_nodes[nx].m_seg[1] != 0xFF)
                    AddSpan(s, nx, 2, time, dist);
                else if (i == 0)
                    AddSpan(s, nx, 1, time, dist);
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
            if ((s->m_track->m_nodes[nx].m_flags & 7) == 5) {
                if (s->m_track->m_nodes[nx].m_seg[0] != 0xFF && s->m_track->m_nodes[nx].m_seg[1] != 0xFF)
                    AddSpan(s, nx, 2, time, dist);
                else if (i == 0)
                    AddSpan(s, nx, 1, time, dist);
            }
            id = s->m_track->m_nodes[nx].m_seg[1];
            nx = s->m_track->m_nodes[nx].m_next[1];
        }
    }
    if (m_racer->progress.Planner().m_aimAtTarget)
        return;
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
        if ((seg->m_track->m_nodes[node].m_flags & 7) == 4)
            AddSpan(seg, node, 7, time, dist);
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
                if ((s->m_track->m_nodes[nx].m_flags & 7) == 4)
                    AddSpan(s, nx, 7, time, dist);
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
                if ((s->m_track->m_nodes[nx].m_flags & 7) == 4)
                    AddSpan(s, nx, 7, time, dist);
                id = s->m_track->m_nodes[nx].m_seg[1];
                nx = s->m_track->m_nodes[nx].m_next[1];
            }
        }
    }
}

// FUNCTION: 0x0016fb50
// The risk at a position on any lane: `pos` is turned into a fraction across that lane (divided by the width of the road
// there, `here`), scaled to the width of the road at the racer and looked up in the map (GetChannelRisk: a, b, c).
// Returns the channel's kind (m_obstacleKind); 0 with a, b and c at 0 when there is no map or the lane has no width.
int CB3AIAvoidanceMap::CalcRiskOfPosition(CRoadSeg *lane, unsigned short seg, const CVec4 *pos,
                                          float *a, float *b, float *c)
{
    *a = 0.0f;
    *b = 0.0f;
    *c = 0.0f;
    if (m_roadWidth == 0.0f)
        return 0;
    float here = AILaneTotalWidth(seg, lane, seg);
    if (Abs(here) <= kNearZero)
        return 0;
    float len = (seg != m_racer->progress.roadNode || lane != m_racer->progress.roadSegment)
                    ? AILaneTotalWidth(m_racer->progress.roadNode, m_racer->progress.roadSegment, m_racer->progress.roadNode)
                    : here;
    CVec4 p;
    AILanePoint((CAISegHolder *)lane, seg, 1, &p);
    CVec4 dir;
    AILaneRight(lane, seg, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float d = Vec4Sub(*pos, p).Dot(dir);
    float v = (d / here - (m_roadWidth - m_carFromRight) / m_roadWidth) * len;
    v *= krInvMoveTime;
    int iv = (int)(-v - -128.0f);
    iv = Max(iv, 0);
    int idx = Min(iv, 255);
    GetChannelRisk(idx, a, b, c);
    return m_obstacleKind[idx];
}

// FUNCTION: 0x0016fcd0
// Risk summary of one channel (risk = 8 - free space): *a = average over the car's width (the m_carChannels channels from
// `channel` towards the car; a kind 7 channel counts as 0), *b = the sum over the crowded channels (free space below 2) between
// `channel` and the car's edge, *c = the largest risk inside the width.
// For *b the game looks up the kind at [j + channel] but the free space at [j]: probably a mistake in the original.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *a, float *b, float *c)
{
    const float k = 8.0f / 255.0f;
    *a = 0.0f;
    *b = 0.0f;
    if (channel < 0x80)     // both arms are equal: ONLY-MATCHING (places on the stack)
        *c = 0.0f;
    else
        *c = 0.0f;
    if (m_roadWidth == 0.0f)
        return;
    unsigned char width = m_carChannels;
    float v;
    if (channel < 0x80) {
        if (width != 0) {
            for (int i = 0; i < m_carChannels; i++) {
                v = 8.0f - m_freeSpace[channel + i] * k;
                if (m_obstacleKind[channel + i] == 7)
                    v = 0.0f;
                *a = *a + v;
                *c = MaxF(*c, v);
            }
            *a = *a / (float)m_carChannels;
        } else {
            *a = 8.0f - m_freeSpace[channel] * k;
        }
        int j = m_carLowChannel;
        for (; j >= channel; j--) {
            float f = m_freeSpace[j] * k;
            if (f < 2.0f && m_obstacleKind[j + channel] != 7)
                *b = (8.0f - f) + *b;
        }
    } else {
        if (width != 0) {
            for (int i = 0; i < m_carChannels; i++) {
                v = 8.0f - m_freeSpace[channel - i] * k;
                if (m_obstacleKind[channel - i] == 7)
                    v = 0.0f;
                *a = *a + v;
                *c = MaxF(*c, v);
            }
            *a = *a / (float)m_carChannels;
        } else {
            *a = 8.0f - m_freeSpace[channel] * k;
        }
        int j = m_carHighChannel;
        for (; j <= channel; j++) {
            float f = m_freeSpace[j] * k;
            if (f < 2.0f && m_obstacleKind[j + channel] != 7)
                *b = (8.0f - f) + *b;
        }
    }
}

// FUNCTION: 0x00170100
// Sets the channels the racer's own car covers around the middle (0x80): m_carLowChannel .. m_carHighChannel and their number m_carChannels, from the
// car's length and width and how far it is turned against the road.
void CB3AIAvoidanceMap::CalculateCarCoverage()
{
    float a = Abs(m_racer->progress.Planner().m_spline.m_firstDir.Dot(m_racer->progress.car->m_matrix->row[2]));
    float b = Abs(m_racer->progress.Planner().m_spline.m_firstRight.Dot(m_racer->progress.car->m_matrix->row[2]));
    float sa = a * 0.5f;
    sa *= m_racer->progress.carWidth;
    float sb = b * 0.3f;
    sb *= m_racer->progress.carLength;
    float sum = sb + sa;
    float k = krInvMoveTime;
    float s = k * sum;
    int t = (int)s;
    int l = t + 0x81, r;
    if (l >= 0x100) {
        l = 0xFF;
        r = l - 2 * t;
    } else {
        r = (int)((0.0f - sum) * k) + 0x7F;
        if (r < 0) {
            r = 0;
            l = 2 * t;
        }
    }
    m_carHighChannel = (unsigned char)l;
    m_carLowChannel = (unsigned char)r;
    unsigned char c = (unsigned char)s;
    m_carChannels = (unsigned char)((c + 1) * 2);
}

// FUNCTION: 0x00170260
// Places the racer in the map: m_edgeLeft/m_edgeRight are the two edges of the road at the racer's position (the road
// points of its node and the next, interpolated by how far along it is), m_acrossDir the flat direction from
// edge 1 to edge 0 (the map's width axis, from the road's direction if the edges coincide), m_roadWidth the road
// width, m_carPos the car's position, and m_carFromRight / m_carFromLeft its signed offsets from the two edges.
// Must stay as they are: the road segment read again through m_racer inside the first tests, one node index `n`, no local for
// the point table.
void CB3AIAvoidanceMap::CalculateCarPositionInMap()
{
    CRacer *r = m_racer;
    unsigned short n = r->progress.roadNode;
    CRoadSeg *lane = r->progress.roadSegment;
    unsigned short a;
    CRoadSeg *s;
    unsigned char other = 0xFF;
    if (lane->m_track->m_nodes[n].m_seg[0] == 0xFF) {
        other = (m_racer->progress.roadSegment)->Node(n)->m_seg[1];
        a = (m_racer->progress.roadSegment)->Node(n)->m_next[1];
    }
    if (other == 0xFF) {
        s = lane->StepSeg(&n, 0);
    } else {
        s = g_roadSegs[other].StepSeg(&a, 0);
        n = a;                          // the stepped node
    }
    const CAILaneLink *pts = &((const CAILaneLink *)s->m_track->m_points)[n];
    unsigned short a0 = pts[0].m_a, a1 = pts[1].m_a;

    r = m_racer;
    n = r->progress.roadNode;
    lane = r->progress.roadSegment;
    unsigned short b;
    other = 0xFF;
    if (lane->m_track->m_nodes[n].m_seg[1] == 0xFF) {
        other = (m_racer->progress.roadSegment)->Node(n)->m_seg[0];
        b = (m_racer->progress.roadSegment)->Node(n)->m_next[0];
    }
    if (other == 0xFF) {
        s = lane->StepSeg(&n, 1);
    } else {
        s = g_roadSegs[other].StepSeg(&b, 1);
        n = b;
    }
    pts = &((const CAILaneLink *)s->m_track->m_points)[n];
    unsigned short b0 = pts[0].m_b, b1 = pts[1].m_b;

    float t = m_racer->progress.sliceFrac;
    if (a0 == b0)
        t = 1.0f;
    else if (a1 == b1)
        t = 0.0f;
    m_edgeLeft = Lerp(((const CVec4 *)g_trackDataTables[4])[a0], ((const CVec4 *)g_trackDataTables[4])[a1], t);
    m_edgeRight = Lerp(((const CVec4 *)g_trackDataTables[4])[b0], ((const CVec4 *)g_trackDataTables[4])[b1], t);
    m_acrossDir = Vec4Sub(m_edgeLeft, m_edgeRight);
    m_acrossDir.y = 0.0f;
    if (kVec4ZeroLenSq > LengthSq(m_acrossDir))
        m_acrossDir = -Vec4Cross(g_vecUp, m_racer->progress.RoadDirection());
    m_roadWidth = m_acrossDir.NormaliseLength();
    CCarEntity *car = m_racer->progress.car;
    CVec4 q = car->m_matrix->row[3];
    m_carPos = q;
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
    self->m_kind = 1;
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
