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

// FUNCTION: 0x0019c250 (NONMATCHING score 7; esc265 (ddc's body): path as m_lanes->path[lane] + g_trafficPaths, maxParam read inside the g_laneCars index, GetTrafficCar(next) repeated in the nested ifs: 41 -> 7; left: the last GetTrafficCar's `add eax,g_trafficCars` is a lea here (and the jcc offsets it shifts). Older notes: score 41;LaneClear 0x19C1F0 is the open cause: it must clobber ECX so lane moves to ESI across the call (not yet reproduced: best LaneClear 61); tried in FirstCar: ifelse next, direct car ptr (no change). Older note: p478: root cause is LaneClear 0x19C1F0's body, not this function's boundary; the game's LaneClear clobbers ECX (cvttss2si ecx; setg al) so lane must live in ESI across the call, ours uses EDX/EBX and leaves ECX intact so LTCG keeps lane in ECX; 3 LaneClear variants (maxP first, early return) did not get closer. caller of the unmatched LaneClear: the game keeps this in EDI and lane in ESI and loads minParam before maxParam; mine takes this in ESI/lane ECX; tried: minP/maxP local order, GetTrafficCar form; esc135: the lane car's `ahead` read through GetTrafficCar(c)->ahead gives the game's `add eax,g_trafficCars; mov al,[eax+0x45]` (51 -> 41); the final GetTrafficCar's `test eax,eax` is the open 0x1A8EE0 cause)
CTrafficCar *CTrafficJunction::FirstCar(int lane)
{
    if (LaneClear(lane)) {
        return 0;
    }
    CTrafficPath *path = (m_lanes->path[lane] + g_trafficPaths);
    int minP = m_lanes->minParam[lane];
    unsigned char c = g_laneCars[path->laneBase + (m_lanes->maxParam[lane])];
    unsigned char next = (c != TRAFFICCAR_NONE) ? GetTrafficCar(c)->ahead : path->firstCar;
    if (GetTrafficCar(next)) {
        if ((int) GetTrafficCar(next)->pathParam >= minP) {
            return GetTrafficCar(next);
        }
    }
    return 0;
}

// FUNCTION: 0x0019c2d0 (NONMATCHING score 29; esc265 (ddc's body + driver): lo before hi, `while (p <= hi) { if (p < lo) break; ...}`, the flags read into a local after UpdateLaneLink, and the UpdateLaneLink stand-in reading through path (the real 0x1A0B00 loads [path+0x49]) so path stays EAX and i goes to EDX as in the game: 78 -> 33 -> 29; left: the flag byte reloaded as a test-with-memory (game loads al once and tests bl,al twice) and an [esp+0x10] reload placement. Older notes: score 78;the first row is the lane arg: the game keeps lane in ESI across the FirstCar call, ours EDX, which is the unmatched FirstCar/LaneClear chain (LaneClear must clobber ECX); then the game loads minParam (+0x18) first and keeps lo on the stack, ours loads maxParam first; tried: lo-first decl order (79), lo-first with p after hi (81), lo-first with no p local (80), for(;;) form, no locals, flag if/else; suspect: LaneClear 0x19C1F0 body; best score 78)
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
        if (!(car->m_flags & CARFLAG_PENDING_LINK) && lane == 3) {
            int i = 0;
            do {
                UpdateLaneLink((CPathLanes *)GetTrafficPath(car->path), i, car);
                unsigned char fl = car->m_flags;
                if (fl & CARFLAG_PENDING_LINK)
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
bool JunctionAllClear(int lane, CTrafficJunction *junction)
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
