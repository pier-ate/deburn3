// Traffic junction lanes (config/tu_split.csv, 0x19B890-0x19C640, .CRT$XCU segment; header blocks
// H1 H2 H3 H5 H4). Only the small helpers at the end of the TU are decompiled so far.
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
#include "core/conv.h"
#include "world/trafficjunction.h"
#include "world/trafficnode.h"

// The file's own constants, in the game's order (row 505 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krStoppedSpeed  = 0.1f;
const float krWreckStayTime = 19.0f;
const float krOffTrackTime  = 12.0f;
const float krUnseenTime    = 3.0f;

// Full view of the lane set (CJunctionLaneSet only declares the first four lanes' arrays).
struct CJunctionLaneSetFull
{
    int path[6];                        // +0x00 per lane: index into g_trafficPaths
    int minParam[4];                    // +0x18
    int maxParam[4];                    // +0x28
    int limit[6];                       // +0x38 per lane: cars past this parameter block the lane
    int m_50;
    int count;                          // +0x54 number of lanes
};

static __forceinline bool LaneIsClear(const CJunctionLaneSetFull *l, int lane)
{
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}


// The lane-clear test for lanes beyond the first two: every lane's cars past its limit block the junction.
static __forceinline bool LanesBeyondClear(CTrafficJunction *j, const CJunctionLaneSetFull *l)
{
    int n = l->count;
    if (!j->m_1C)
        n++;
    for (int i = 0; i < n; i++) {
        if (i == 1 && !j->m_1C)
            continue;
        int pathIndex = l->path[i];
        int base = (i > 3) ? 0 : l->maxParam[i] + 1;
        int limit = l->limit[i];
        unsigned char c = g_laneCars[g_trafficPaths[pathIndex].laneBase + base];
        if (c != TRAFFICCAR_NONE && (int)GetTrafficCar(c)->pathParam <= limit)
            return false;
    }
    return true;
}

static __forceinline void ReleaseQueued(CTrafficJunction *j, int lane)
{
    if (j->m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *car = &g_trafficCars[j->m_queued[lane]];
        if (car->mode == TRAFFICCAR_STOPPING) {
            car->mode = TRAFFICCAR_DRIVING;
            car->stopDistance = -1.0f;
        }
        j->m_queued[lane] = TRAFFICCAR_NONE;
    }
}

// Lanes 0 and 1 (the second only when m_1C) are blocked.
static __forceinline bool FrontBlocked(CTrafficJunction *j, const CJunctionLaneSetFull *l)
{
    return !(LaneIsClear(l, 0) && (!j->m_1C || LaneIsClear(l, 1)));
}

// FUNCTION: 0x0019b890 (MATCH m3s 15 -> 0: case 0's first wait behind a ternary with equal arms; the same at the second wait alone 6. History, score 15; tried after f15b: JunctionAllClear as `extern inline __declspec(noinline)` (the COMDAT clobber-all form, RULES f1d) gives 87, not kept. f15b: DIAGNOSTIC, the best lead: with `__asm xorps xmm0, xmm0` at the top of JunctionAllClear 0x19C4A0 (so the call kills XMM0) case 0 becomes the game's (now XMM1, 0.1 XMM2, both differences in XMM0; score 2, the two rows left being al/cl at lane3go). So the game's allocator keeps XMM0 away from the values that live across the JunctionAllClear calls; its final body has no XMM instruction (as ours, a MATCH), and dt survives FirstCar 0x19C250 in XMM0 in cases 1/2 although FirstCar has the same `cvttss2si reg,[mem]`. No source form found that makes JunctionAllClear kill XMM0 and keeps its MATCH: a `float param` local in the loop, a function-scope float assigned per iteration, a TruncParam(float) inline helper (Update 15 each). Also 15: `(dt = now - m_xx) > K` in case 0; a WaitedOver(now, since, limit) helper that subtracts in its own parameter 67; `float speed = car->m_2C;` before the first 0.1 test 67. Earlier: f5b 29 -> 15: `dt` declared once at function scope for cases 1 and 2 (block-local dt: 67) lets the second car of case 0 be GetTrafficCar(m_16) through a `car` local, which gives the game's unfolded `add eax,base`. Left: xmm numbering only, case 0 keeps now/0.1 in xmm1/xmm2 with both `now - m_xx` temps in xmm0 (ours xmm0/xmm1, temps xmm2/xmm1); no change from dt also holding the case-0 differences, an Elapsed(now, since) helper; `if (m_19) {..} else {..}` 79. esc454 620 -> 29: lane helpers written as LaneClear/JunctionAllClear's own bodies (maxP before the car read, GetTrafficCar), taking the l local; `b` one && chain after FirstCar (not pre-set false); the dead `test flag` = an if/else on flag with identical arms; JunctionAllClear(j, lane) param order (the game sets EAX before ECX). Left: case 0 keeps now/0.1 in xmm1/xmm2 (ours xmm0/xmm1) and the m_16 car address unfolded (`add eax,base`; GetTrafficCar(m_16) or a null-tested pointer cost 67/74); tried: a cached g_laneCars local (worse), empty `if (flag) {}`, flag ?: (113))
// f38h (15): a `float param` local in LaneCarPast (the copies inlined into JunctionAllClear's lane tests, not
// only its loop) changes neither function.
void CTrafficJunction::Update(bool flag, float now)
{
    CTrafficCar *car;
    float dt;
    switch (m_state) {
    case 0: {
        ReleaseQueued(this, 0);
        if (m_1C)
            ReleaseQueued(this, 1);
        UpdateLane(2, flag);
        UpdateLane(3, flag);
        unsigned char c = m_15;
        if (c != TRAFFICCAR_NONE) {
            car = GetTrafficCar(c);
            if (car->m_2C < krStoppedSpeed) {
                if (!m_19) {
                    m_04 = now;
                    m_19 = 1;
                // m3s: equal arms, matching only (no code): `car` is dereferenced above, so it is never null here; the
                // extra use gives the difference XMM0 and moves now / 0.1f to XMM1 / XMM2
                } else if ((car ? now - m_04 : now - m_04) > krWreckStayTime) {
                    m_17 = c;
                    m_15 = TRAFFICCAR_NONE;
                    m_19 = 0;
                    m_1B = 1;
                    m_state = 1;
                    m_0C = now;
                    return;
                }
            }
            if (JunctionAllClear(this, 0)) {
                m_17 = c;
                m_15 = TRAFFICCAR_NONE;
                m_19 = 0;
                m_state = 1;
                m_1B = 1;
                m_0C = now;
                return;
            }
        }
        if (m_16 == TRAFFICCAR_NONE)
            return;
        car = GetTrafficCar(m_16);
        if (!(car->m_2C < krStoppedSpeed))
            return;
        if (!m_1A) {
            m_08 = now;
            m_1A = 1;
        } else if (now - m_08 > krOffTrackTime)
            goto lane3go;
        if (!JunctionAllClear(this, 0))
            return;
        {
            const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
            if (!LaneIsClear(l, 2))
                return;
            if (!LanesBeyondClear(this, l))
                return;
        }
    lane3go:
        m_17 = m_16;
        m_16 = TRAFFICCAR_NONE;
        m_1A = 0;
        m_state = 2;
        m_1B = 1;
        m_0C = now;
        return;
    }
    case 1: {
        StepLane(0);
        StepLane(1);
        ReleaseQueued(this, 2);
        const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
        dt = now - m_0C;
        bool a = FrontBlocked(this, l);
        CTrafficCar *fc = FirstCar(2);
        bool b = (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK)) && LaneIsClear(l, 2) && LanesBeyondClear(this, l);
        if (((dt > krUnseenTime && a) || b)) {
            if (JunctionAllClear(this, -1)) {
                m_17 = TRAFFICCAR_NONE;
                m_1B = 0;
                m_state = 0;
                return;
            }
            StepLane(2);
        }
        return;
    }
    case 2: {
        if (m_18 == TRAFFICCAR_NONE) {
            CTrafficCar *fc = FirstCar(0);
            if (fc && (fc->m_flags & CARFLAG_PENDING_LINK))
                m_18 = NextCar(0, flag);
        }
        if (m_18 != TRAFFICCAR_NONE) {
            CTrafficCar *c = GetTrafficCar(m_16);
            if (c->m_flags & CARFLAG_PENDING_LINK) {
                // matching: identical arms; the game keeps the dead `test flag` this leaves (esc454)
                if (flag) {
                    if (c->m_4C == 0) {
                        c->mode = TRAFFICCAR_DRIVING;
                        c->stopDistance = -1.0f;
                    } else
                        m_18 = TRAFFICCAR_NONE;
                } else {
                    if (c->m_4C == 0) {
                        c->mode = TRAFFICCAR_DRIVING;
                        c->stopDistance = -1.0f;
                    } else
                        m_18 = TRAFFICCAR_NONE;
                }
            }
        }
        StepLane(0);
        StepLane(1);
        StepLane(2);
        ReleaseQueued(this, 3);
        const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
        dt = now - m_0C;
        bool a = FrontBlocked(this, l);
        CTrafficCar *fc = FirstCar(3);
        bool b = (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK)) && LaneIsClear(l, 3) && LanesBeyondClear(this, l);
        if (((dt > krUnseenTime && a) || b)) {
            if (JunctionAllClear(this, -1)) {
                m_18 = TRAFFICCAR_NONE;
                m_17 = TRAFFICCAR_NONE;
                m_1B = 0;
                m_state = 0;
                return;
            }
            StepLane(2);
        }
        return;
    }
    }
}

// FUNCTION: 0x0019bf30
// (formerly not matching: )
// Structure and ops agree; register assignment differs: the game keeps this in EBX at entry,
// maxParam in EAX and spills the XMM temp into the dead lane arg slot; ours has this in EDX,
// maxParam in EBX and a `push ecx` spill slot. Tried: CONV_STACK macros (the natural convention
// is already stack/ret 8), min/max loads after path, slot pointer local, for(;;) loop form, p528: min/max
// loaded only inside the arms that use them (this then arrives in EBX like the game, but path moves to EDI),
// minP at the top and maxP in the arms (this back in EDX).
// Steps one lane: releases or updates the car queued at the line, else picks the next car that
// has passed the lane's window start and queues it (mode 2, stop distance = distance to maxParam).
void CTrafficJunction::StepLane(int lane)
{
    if (lane == 1 && !m_1C)
        return;
    const CJunctionLaneSet *l = m_lanes;
    int pathIdx = l->path[lane];
    int minP = l->minParam[lane];
    int maxP = l->maxParam[lane];
    CTrafficPath *path = &g_trafficPaths[pathIdx];
    if (m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *held = &g_trafficCars[m_queued[lane]];
        if (held->path != pathIdx) {
            if (held->mode == TRAFFICCAR_STOPPING) {
                held->mode = TRAFFICCAR_DRIVING;
                held->stopDistance = -1.0f;
            }
            m_queued[lane] = TRAFFICCAR_NONE;
            return;
        }
        float d = path->curve.DistanceBetween((float)maxP, held->pathParam);
        if (d < 0.0f)
            d = 0.0f;
        if (held->mode == TRAFFICCAR_STOPPING)
            held->stopDistance = d;
        return;
    }
    unsigned char c = g_laneCars[path->laneBase + maxP];
    CTrafficCar *car;
    if (c != TRAFFICCAR_NONE)
        car = GetTrafficCar(GetTrafficCar(c)->ahead);
    else
        car = GetTrafficCar(path->firstCar);
    if (!car)
        return;
    unsigned char owner = car->m_49;
    if (owner == m_17)
        car = GetTrafficCar(GetTrafficCar(m_17)->ahead);
    else if (owner == m_18)
        car = GetTrafficCar(GetTrafficCar(m_18)->ahead);
    if (!car)
        return;
    float from = (float)maxP;
    do {
        float at = car->pathParam;
        float dStop = path->curve.DistanceAt(from) - path->curve.DistanceAt(at);
        float to = (float)minP;
        float dPast = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt(to);
        if (dStop > 0.0f && dPast > 0.0f) {
            car->mode = TRAFFICCAR_STOPPING;
            car->stopDistance = dStop;
            m_queued[lane] = car->m_49;
            return;
        }
        car = GetTrafficCar(car->ahead);
    } while (car);
}

// FUNCTION: 0x0019c1f0
// (formerly not matching:  lane arrives in EDX (game: ECX, first used by `cmp ecx,1`) and the game's maxParam load sits in EDX before the path lookup; ours loads the path first into ECX; tried: early-return + ternary (82 -> 61), nested if/else (69), maxP-first locals, path local, m_lanes direct, flag-first, int p local (66), !(c==NONE) ternary (76), lane!=1||m_1C shared-return (82), maxP-first shared r (71), local CJunctionLaneSet copy (66), c-before-maxP (61), explicit if for NONE (66), bool flag copy (61); suspect: lane register choice in the LTCG caller set-up; best score 61)
bool CTrafficJunction::LaneClear(int lane)
{
    if (lane == 1 && !m_1C)
        return true;
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}

// FUNCTION: 0x0019c250
// esc323: the car is GetTrafficCar() of the ahead/first-car byte in each arm of an if/else (as 0x1A8EE0 writes
// it), tested once after the join: the join keeps the game's `add eax,g_trafficCars` + separate `test eax,eax`
// (one GetTrafficCar of a ?: byte fuses the test into the add; three repeated calls gave a `lea`).
CTrafficCar *CTrafficJunction::FirstCar(int lane)
{
    if (LaneClear(lane)) {
        return 0;
    }
    CTrafficPath *path = (m_lanes->path[lane] + g_trafficPaths);
    int minP = m_lanes->minParam[lane];
    unsigned char c = g_laneCars[path->laneBase + (m_lanes->maxParam[lane])];
    CTrafficCar *car;
    if (c != TRAFFICCAR_NONE)
        car = GetTrafficCar(GetTrafficCar(c)->ahead);
    else
        car = GetTrafficCar(path->firstCar);
    if (car && (int) car->pathParam >= minP)
        return car;
    return 0;
}

// FUNCTION: 0x0019c2d0
// esc666: the "not pending" block holds both exits to the next car: `if (lane != 3) goto next;` and a second
// `if (!(car->m_flags & PENDING)) goto next;` after the link loop. That second test is reached only from the
// loop, so it reuses the byte the loop loaded (mov al,[car+0x4B]; test bl,al twice). One joined test after an
// `if (!pending && lane == 3)` block is reached from three paths and tests memory again (29). esc265: lo before
// hi, `while (p <= hi) { if (p < lo) break; ..}`, the UpdateLaneLink stand-in reads through path.
unsigned char CTrafficJunction::NextCar(int lane, bool flag)
{
    CTrafficCar *car = FirstCar(lane);
    if (!car)
        return TRAFFICCAR_NONE;
    const CJunctionLaneSet *l = m_lanes;
    int lo = l->minParam[lane];
    int hi = l->maxParam[lane];
    int p = (int)car->pathParam;
    while (p <= hi) {
        if (p < lo)
            break;
        if (!(car->m_flags & CARFLAG_PENDING_LINK)) {
            if (lane != 3)
                goto next;
            int i = 0;
            do {
                UpdateLaneLink((CPathLanes *)GetTrafficPath(car->path), i, car);
                if (car->m_flags & CARFLAG_PENDING_LINK)
                    break;
                i++;
            } while (i < 8);
            if (!(car->m_flags & CARFLAG_PENDING_LINK))
                goto next;
        }
        if (flag) {
            if (car->m_4C)
                return car->m_49;
        } else {
            if (!car->m_4C)
                return car->m_49;
        }
    next:
        if (car->ahead == TRAFFICCAR_NONE)
            break;
        car = &g_trafficCars[car->ahead];
        if (!car)
            break;
        p = (int)car->pathParam;
    }
    return TRAFFICCAR_NONE;
}

// FUNCTION: 0x0019c3b0
void CTrafficJunction::UpdateLane(int lane, bool flag)
{
    CONV_STACK_THIS();
    int stop = m_lanes->maxParam[lane];
    CTrafficPath *path = &g_trafficPaths[m_lanes->path[lane]];
    CTrafficCar *car = 0;
    if (lane == 3) {
        unsigned char c = m_16;
        if (c == TRAFFICCAR_NONE) {
            c = NextCar(3, flag);
            m_16 = c;
            if (c == m_17) {
                m_16 = TRAFFICCAR_NONE;
                c = TRAFFICCAR_NONE;
            }
        }
        car = GetTrafficCar(c);
    } else if (lane == 2) {
        unsigned char c = m_15;
        if (c == TRAFFICCAR_NONE) {
            c = NextCar(2, flag);
            m_15 = c;
            if (c == m_17) {
                m_15 = TRAFFICCAR_NONE;
                c = TRAFFICCAR_NONE;
            }
        }
        car = GetTrafficCar(c);
    }
    if (car) {
        float d = path->curve.DistanceBetween((float)stop, car->pathParam);
        car->mode = TRAFFICCAR_STOPPING;
        car->stopDistance = d;
        m_queued[lane] = car->m_49;
        return;
    }
    if (lane == 1 && !m_1C)
        return;
    if (m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *car = &g_trafficCars[m_queued[lane]];
        if (car->mode == TRAFFICCAR_STOPPING) {
            car->mode = TRAFFICCAR_DRIVING;
            car->stopDistance = -1.0f;
        }
        m_queued[lane] = TRAFFICCAR_NONE;
    }
}

// LaneClear's test without the lane-1 check: the lane's first car is past maxParam (or there is none).
static __forceinline bool LaneCarPast(CTrafficJunction *j, int lane)
{
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)j->m_lanes;
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}

// FUNCTION: 0x0019c4a0
// True when no traffic car is still in the way of a junction movement: the entry lane's cars must be past, and every lane checked in the lane set must be empty at its crossing point.
bool JunctionAllClear(CTrafficJunction *junction, int lane)
{
    if (lane == 0) {
        if (!LaneCarPast(junction, 0) || (junction->m_1C && !LaneCarPast(junction, 1)))
            return false;
    } else if (lane == 2) {
        if (!LaneCarPast(junction, 2))
            return false;
    } else if (lane == 3) {
        if (!LaneCarPast(junction, 3))
            return false;
    }
    bool hasSecondEntry = junction->m_1C;
    const CJunctionLaneSetFull *laneSet = (const CJunctionLaneSetFull *)junction->m_lanes;
    int laneCount = laneSet->count;
    if (!hasSecondEntry)
        laneCount++;
    for (int i = 0; i < laneCount; i++) {
        if (i == 1 && !hasSecondEntry)
            continue;
        int pathIndex = laneSet->path[i];
        int slotOffset = (i > 3) ? 0 : laneSet->maxParam[i] + 1;
        int paramLimit = laneSet->limit[i];
        unsigned char carId = g_laneCars[g_trafficPaths[pathIndex].laneBase + slotOffset];
        if (carId != TRAFFICCAR_NONE && (int)GetTrafficCar(carId)->pathParam <= paramLimit)
            return false;
    }
    return true;
}
