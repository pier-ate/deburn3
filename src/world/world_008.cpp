// Traffic junction lanes (config/tu_split.csv, 0x19B890-0x19C640, .CRT$XCU segment; header blocks
// H1 H2 H3 H5 H4). Only the small helpers at the end of the TU are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/conv.h"
#include "world/trafficjunction.h"
#include "world/trafficnode.h"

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

static __forceinline bool LaneIsClear(CTrafficJunction *j, int lane)
{
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)j->m_lanes;
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c != TRAFFICCAR_NONE)
        return (int)g_trafficCars[c].pathParam > l->maxParam[lane];
    return true;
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
        int base = (i > 3) ? 0 : l->maxParam[i] + 1;
        unsigned char c = g_laneCars[g_trafficPaths[l->path[i]].laneBase + base];
        if (c != TRAFFICCAR_NONE && (int)g_trafficCars[c].pathParam <= l->limit[i])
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
    if (!LaneIsClear(j, 0))
        return true;
    if (j->m_1C && !LaneIsClear(j, 1))
        return true;
    return false;
}

// FUNCTION: 0x0019b890 (NONMATCHING structure and block order follow the original but this lands in ESI (game EDI) and the callees FirstCar/NextCar/UpdateLane/JunctionAllClear, themselves NONMATCHING, take the wrong conventions (FirstCar lane ECX vs game ESI; AllClear args); the game's dead `test flag` before the m_4C test in state 2 is not reproduced, and its flag-slot reuse for `a` differs; tried: 1 form (switch, forceinline lane helpers))
void CTrafficJunction::Update(bool flag, float now)
{
    switch (m_state) {
    case 0: {
        ReleaseQueued(this, 0);
        if (m_1C)
            ReleaseQueued(this, 1);
        UpdateLane(2, flag);
        UpdateLane(3, flag);
        unsigned char c = m_15;
        if (c != TRAFFICCAR_NONE) {
            if (g_trafficCars[c].m_2C < 0.1f) {
                if (!m_19) {
                    m_04 = now;
                    m_19 = 1;
                } else if (now - m_04 > 19.0f) {
                    m_17 = c;
                    m_15 = TRAFFICCAR_NONE;
                    m_19 = 0;
                    m_1B = 1;
                    m_state = 1;
                    m_0C = now;
                    return;
                }
            }
            if (JunctionAllClear(0, this)) {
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
        if (!(g_trafficCars[m_16].m_2C < 0.1f))
            return;
        if (!m_1A) {
            m_08 = now;
            m_1A = 1;
        } else if (now - m_08 > 12.0f)
            goto lane3go;
        if (!JunctionAllClear(0, this))
            return;
        {
            const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
            if (!LaneIsClear(this, 2))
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
        float dt = now - m_0C;
        bool a = FrontBlocked(this, l);
        bool b = false;
        CTrafficCar *fc = FirstCar(2);
        if (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK))
            b = LaneIsClear(this, 2) && LanesBeyondClear(this, l);
        if (((dt > 3.0f && a) || b)) {
            if (JunctionAllClear(-1, this)) {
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
                if (c->m_4C == 0) {
                    c->mode = TRAFFICCAR_DRIVING;
                    c->stopDistance = -1.0f;
                } else
                    m_18 = TRAFFICCAR_NONE;
            }
        }
        StepLane(0);
        StepLane(1);
        StepLane(2);
        ReleaseQueued(this, 3);
        const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
        float dt = now - m_0C;
        bool a = FrontBlocked(this, l);
        bool b = false;
        CTrafficCar *fc = FirstCar(3);
        if (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK))
            b = LaneIsClear(this, 3) && LanesBeyondClear(this, l);
        if (((dt > 3.0f && a) || b)) {
            if (JunctionAllClear(-1, this)) {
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

// FUNCTION: 0x0019bf30 (NONMATCHING)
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
    unsigned char q = m_queued[lane];
    CTrafficPath *path = &g_trafficPaths[pathIdx];
    int minP = l->minParam[lane];
    int maxP = l->maxParam[lane];
    if (q != TRAFFICCAR_NONE) {
        CTrafficCar *held = &g_trafficCars[q];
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
    unsigned char next = (c != TRAFFICCAR_NONE) ? g_trafficCars[c].ahead : path->firstCar;
    if (next == TRAFFICCAR_NONE)
        return;
    CTrafficCar *car = GetTrafficCar(next);
    if (!car)
        return;
    unsigned char owner = car->m_49;
    if (owner == m_17) {
        unsigned char n = GetTrafficCar(m_17)->ahead;
        if (n == TRAFFICCAR_NONE)
            return;
        car = &g_trafficCars[n];
    } else if (owner == m_18) {
        unsigned char n = GetTrafficCar(m_18)->ahead;
        if (n == TRAFFICCAR_NONE)
            return;
        car = &g_trafficCars[n];
    }
    if (!car)
        return;
    do {
        float dStop = path->curve.DistanceAt((float)maxP) - path->curve.DistanceAt(car->pathParam);
        float dPast = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt((float)minP);
        if (dStop > 0.0f && dPast > 0.0f) {
            car->mode = TRAFFICCAR_STOPPING;
            car->stopDistance = dStop;
            m_queued[lane] = car->m_49;
            return;
        }
        if (car->ahead == TRAFFICCAR_NONE)
            return;
        car = &g_trafficCars[car->ahead];
    } while (car);
}

// FUNCTION: 0x0019c1f0 (NONMATCHING lane arrives in EDX (game: ECX, first used by `cmp ecx,1`) and the game's maxParam load sits in EDX before the path lookup; ours loads the path first into ECX; tried: early-return + ternary (82 -> 61), nested if/else (69), maxP-first locals, path local, m_lanes direct, flag-first, int p local (66), !(c==NONE) ternary (76), lane!=1||m_1C shared-return (82), maxP-first shared r (71), local CJunctionLaneSet copy (66), c-before-maxP (61), explicit if for NONE (66), bool flag copy (61); suspect: lane register choice in the LTCG caller set-up; best score 61)
bool CTrafficJunction::LaneClear(int lane)
{
    if (lane == 1 && !m_1C)
        return true;
    unsigned char c = g_laneCars[g_trafficPaths[m_lanes->path[lane]].laneBase + m_lanes->minParam[lane]];
    int maxP = m_lanes->maxParam[lane];
    return c == TRAFFICCAR_NONE ? true : (int)g_trafficCars[c].pathParam > maxP;
}

// FUNCTION: 0x0019c250 (NONMATCHING score 41; LaneClear 0x19C1F0 is the open cause: it must clobber ECX so lane moves to ESI across the call (not yet reproduced: best LaneClear 61); tried in FirstCar: ifelse next, direct car ptr (no change). Older note: p478: root cause is LaneClear 0x19C1F0's body, not this function's boundary; the game's LaneClear clobbers ECX (cvttss2si ecx; setg al) so lane must live in ESI across the call, ours uses EDX/EBX and leaves ECX intact so LTCG keeps lane in ECX; 3 LaneClear variants (maxP first, early return) did not get closer. caller of the unmatched LaneClear: the game keeps this in EDI and lane in ESI and loads minParam before maxParam; mine takes this in ESI/lane ECX; tried: minP/maxP local order, GetTrafficCar form; esc135: the lane car's `ahead` read through GetTrafficCar(c)->ahead gives the game's `add eax,g_trafficCars; mov al,[eax+0x45]` (51 -> 41); the final GetTrafficCar's `test eax,eax` is the open 0x1A8EE0 cause)
CTrafficCar *CTrafficJunction::FirstCar(int lane)
{
    if (LaneClear(lane))
        return 0;
    const CJunctionLaneSet *l = m_lanes;
    CTrafficPath *path = &g_trafficPaths[l->path[lane]];
    int minP = l->minParam[lane];
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[path->laneBase + maxP];
    unsigned char next = (c != TRAFFICCAR_NONE) ? GetTrafficCar(c)->ahead : path->firstCar;
    CTrafficCar *car = GetTrafficCar(next);
    if (car && (int)car->pathParam >= minP)
        return car;
    return 0;
}

// FUNCTION: 0x0019c2d0 (NONMATCHING score 78; the first row is the lane arg: the game keeps lane in ESI across the FirstCar call, ours EDX, which is the unmatched FirstCar/LaneClear chain (LaneClear must clobber ECX); then the game loads minParam (+0x18) first and keeps lo on the stack, ours loads maxParam first; tried: lo-first decl order (79), lo-first with p after hi (81), lo-first with no p local (80), for(;;) form, no locals, flag if/else; suspect: LaneClear 0x19C1F0 body; best score 78)
unsigned char CTrafficJunction::NextCar(int lane, bool flag)
{
    CTrafficCar *car = FirstCar(lane);
    if (!car)
        return TRAFFICCAR_NONE;
    const CJunctionLaneSet *l = m_lanes;
    int hi = l->maxParam[lane];
    int lo = l->minParam[lane];
    int p = (int)car->pathParam;
    if (p <= hi) {
        while (lo <= p) {
            if (!(car->m_flags & CARFLAG_PENDING_LINK) && lane == 3) {
                int i = 0;
                do {
                    UpdateLaneLink((CPathLanes *)GetTrafficPath(car->path), i, car);
                    if (car->m_flags & CARFLAG_PENDING_LINK)
                        break;
                    i++;
                } while (i < 8);
            }
            if (car->m_flags & CARFLAG_PENDING_LINK) {
                if (flag) {
                    if (car->m_4C)
                        return car->m_49;
                } else {
                    if (!car->m_4C)
                        return car->m_49;
                }
            }
            if (car->ahead == TRAFFICCAR_NONE)
                break;
            car = &g_trafficCars[car->ahead];
            if (!car)
                break;
            p = (int)car->pathParam;
            if (p > hi)
                break;
        }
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

// FUNCTION: 0x0019c4a0 (NONMATCHING same shape but lane/junction arrive in ECX/EDX (orig lane=EAX, this=ECX copied to ESI, m_1C spilled to the stack, g_laneCars in EBP); tried: member vs free fn, helper reading m_lanes each time vs cached, self copy, n/path-first loop forms)
bool JunctionAllClear(int lane, CTrafficJunction *j)
{
    if (lane == 0) {
        if (!LaneIsClear(j, 0))
            return false;
        if (j->m_1C && !LaneIsClear(j, 1))
            return false;
    } else if (lane == 2) {
        if (!LaneIsClear(j, 2))
            return false;
    } else if (lane == 3) {
        if (!LaneIsClear(j, 3))
            return false;
    }
    bool open = j->m_1C;
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)j->m_lanes;
    int n = l->count;
    if (!open)
        n++;
    for (int i = 0; i < n; i++) {
        if (i == 1 && !open)
            continue;
        int base = (i > 3) ? 0 : l->maxParam[i] + 1;
        unsigned char c = g_laneCars[g_trafficPaths[l->path[i]].laneBase + base];
        if (c != TRAFFICCAR_NONE && (int)g_trafficCars[c].pathParam <= l->limit[i])
            return false;
    }
    return true;
}
