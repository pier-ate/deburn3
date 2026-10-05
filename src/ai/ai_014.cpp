// AI avoidance (config/tu_split.csv tu 469, 0x16C370-0x1706A0). Placeholder names.
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "ai/aidriver.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/vehiclemodel.h"
#include "core/maths.h"
#include "ai/airoad.h"
#include "world/worldenv.h"

extern int g_ai3F72C4;                  // 0x003F72C4 (starts at -1)
extern int g_ai3F72C8;                  // 0x003F72C8
extern int g_ai3F72CC;                  // 0x003F72CC
extern int g_ai3F72D0;                  // 0x003F72D0
extern int g_ai3F72D4;                  // 0x003F72D4

// FUNCTION: 0x0016c3b0
// Caller 0x16AAA8 (the planner's InitSteering).
bool CB3AIAvoidance::Prepare()
{
    CB3AIAvoidanceMap::Prepare(m_owner);
    m_460.v = _mm_setzero_ps();
    m_470.v = _mm_setzero_ps();
    m_4ad = false;
    m_4ae = false;
    m_484 = 1.0f;
    m_480 = 0.0f;
    m_488 = 0.0f;
    m_490 = 0.0f;
    m_494 = 0.0f;
    m_498 = 0.0f;
    m_49c = 0.0f;
    m_48c = 0.0f;
    m_4ac = 0x10;
    m_tick = m_owner->m_slot % 3;
    return true;
}

// FUNCTION: 0x0016c450
// Caller 0x16AADD (the planner's UpdateSteering): every third frame.
void CB3AIAvoidance::Update()
{
    if (++m_tick >= 3) {
        m_tick = 0;
        CCarEntity *car = m_owner->m_car;
        CB3AIAvoidanceMap::Update(car ? car->m_1550 : false);
        GenerateTarget();
    }
}

// Clears the three per-channel tables (shared by Prepare and Update).
static __forceinline void ClearTables(CB3AIAvoidanceMap *map)
{
    for (int i = 0; i < 256; i++) {
        map->m_b[i] = 0xFF;
        float scaled = ClampF(500.0f, -500.0f, 500.0f) * 32767.0f;
        map->m_c[i] = (short)(scaled * 0.002f);
        map->m_a[i] = 0;
    }
}

// FUNCTION: 0x0016d200
bool CB3AIAvoidanceMap::Prepare(CAIAvoidRacer *racer)
{
    m_racer = racer;
    ClearTables(this);
    m_10.v = _mm_setzero_ps();
    m_00.v = _mm_setzero_ps();
    m_20.v = _mm_setzero_ps();
    m_444 = 0.0f;
    m_448 = 0.0f;
    m_44c = 0.0f;
    m_30.v = _mm_setzero_ps();
    m_440 = 0;
    m_441 = 0;
    m_442 = 0;
    m_450 = 0.0f;
    return true;
}

// FUNCTION: 0x0016d2f0
// Callers 0x16C487 and 0x16C498.
void CB3AIAvoidanceMap::Update(bool crashing)
{
    bool blind = false;
    ClearTables(this);
    CalculateCarPositionInMap();
    CAIAvoidProgress *progress = (CAIAvoidProgress *)((char *)m_racer + 0x10D0);
    if (!(progress->m_racer->m_1598 < 0.0f)) {
        if (!(progress->m_racer->m_time > progress->m_racer->m_1598 + 2.0f))
            blind = true;
    }
    if (!(m_racer->m_1654 + g_aiTuning.m_longRubbedAICarGoesBlind > m_racer->m_time)) {
        if (!blind) {
            CheckNoGoZones();
            CheckTraffic();
            if (crashing) {
                AddTrafficCars();
                CheckCrashingTraffic();
            }
        }
    }
    CalculateCarCoverage();
}

// FUNCTION: 0x0016ea40
// Adds the racers close enough to matter as boxes (kind 5 for a human-controlled one, else 6).
void CB3AIAvoidanceMap::CheckTraffic()
{
    if (m_racer->m_state == 0)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CAIAvoidRacer *o = (CAIAvoidRacer *)g_raceState.racers[i];
        if (o == m_racer)
            continue;
        if (m_racer->m_time > 10.0f) {
            if (o == m_racer->m_1bb8)
                continue;
            if (!o->m_18fa && o->m_kind == 0 && !o->m_out)
                continue;
        }
        if (o->m_18fa && o->m_15dc == m_racer)
            continue;
        if (Abs(m_racer->m_matrix.row[3].y - o->m_matrix.row[3].y) > g_aiTuning.m_vertDistDiscardTrafficRacecars)
            continue;
        AddBox(&o->m_matrix, CVec4(g_slotCars[o->m_slot].car->velocity.v), o->m_18fa, 1, o->m_18fa ? 5 : 6, &o->m_body->boxMin);
    }
}

// FUNCTION: 0x0016eb60 (NONMATCHING the original reloads the slot from m_racer for the loop condition and reuses it in the body (this build hoists &m_racer->m_slot and reloads it per use), and reloads lead->m_route where this build keeps it in EDX; tried: id/slot locals, while loop, null-first/nested/&& forms of the route choice)
// Adds the near traffic cars as boxes (kind 4) unless they tow a trailer.
void CB3AIAvoidanceMap::AddTrafficCars()
{
    for (int i = 0; i < g_aiNearCarCount[m_racer->m_slot]; i++) {
        CTrafficDriver *d = &g_trafficDrivers[g_aiNearCarIds[m_racer->m_slot][i]];
        CVec4 vel;
        CTrafficDriver *lead = (CTrafficDriver *)d->m_10c;
        if (!d->m_route) {
            if (!lead || !lead->m_route)
                continue;
            vel = g_trafficFrames[lead->m_route->m_49].m.row[1] * lead->m_route->m_speed;
        } else
            vel = g_trafficFrames[d->m_route->m_49].m.row[1] * d->m_route->m_speed;
        if (d->m_174 & 2)
            continue;
        AddBox(&d->m_matrix, vel, false, 0, 4, &d->m_body->boxMin);
    }
}

// FUNCTION: 0x00170100 (NONMATCHING the multiply chains are scheduled interleaved (and the scale reloaded instead of kept in XMM2), so register use differs from `push edi` on; tried: row/array fixes, five sum forms with and without a local copy of the scale)
// Sets how much of the car's width is covered, per side, from how far the car is tilted.
void CB3AIAvoidanceMap::CalculateCarCoverage()
{
    float a = Abs(m_racer->m_1af0.Dot(m_racer->m_car->m_matrix->row[2]));
    float b = Abs(m_racer->m_1b00.Dot(m_racer->m_car->m_matrix->row[2]));
    float sa = a * 0.5f;
    sa *= m_racer->m_2444;
    float sb = b * 0.3f;
    sb *= m_racer->m_2448;
    float sum = sb + sa;
    float s = g_aiRiskScale * sum;
    int t = (int)s;
    int l, r;
    if (t + 0x81 >= 0x100) {
        l = 0xFF;
        r = 0xFF - 2 * t;
    } else {
        r = (int)(-sum * g_aiRiskScale) + 0x7F;
        l = t + 0x81;
        if (r < 0) {
            r = 0;
            l = 2 * t;
        }
    }
    m_441 = (unsigned char)l;
    m_442 = (unsigned char)r;
    unsigned char c = (unsigned char)s;
    m_440 = (unsigned char)((c + 1) * 2);
}

// FUNCTION: 0x0016f400
// Marks the channels the car's path covers between two road points: the two edges of the strip from the road
// point `node` to the next are interpolated by how far along the racer is (+0x18CC), each turned into a signed
// channel by its distance across the map; every channel from one edge to the other whose stored risk is below
// `cover` gets `cover` (risk byte, in 1/8 steps) and `risk`, and whose stored value (+0x240) is above `c` gets `c`.
void CB3AIAvoidanceMap::AddSpan(CRoadSeg *seg, unsigned short node, signed char risk, float cover, float c)
{
    const CAILaneLink *pts = (const CAILaneLink *)seg->m_track->m_points;
    unsigned a0 = pts[node].m_a, b0 = pts[node].m_b, a1 = pts[node + 1].m_a, b1 = pts[node + 1].m_b;
    float t = MaxF(MinF(*(float *)((char *)m_racer + 0x18CC), 1.0f), 0.0f);
    const CVec4 *T = (const CVec4 *)g_pickupState[4];
    CVec4 q0 = Lerp(T[a0], T[a1], t);
    float d0 = Vec4Sub(q0, m_10).Dot(m_30) - m_44c;
    T = (const CVec4 *)g_pickupState[4];
    CVec4 q1 = Lerp(T[b0], T[b1], t);
    float d1 = Vec4Sub(q1, m_10).Dot(m_30) - m_44c;
    int hi = (int)(g_aiRiskScale * d0) + 0x80;
    int lo = (int)(d1 * g_aiRiskScale) + 0x80;
    if (hi < 0 || lo >= 0x100)
        return;
    if (lo < 0)
        lo = 0;
    if (hi >= 0x100)
        hi = 0xFF;
    for (; lo <= hi; lo++) {
        if (m_b[lo] * (8.0f / 255.0f) > cover) {
            float bytes = cover * 255.0f;
            m_b[lo] = (unsigned char)(bytes * 0.125f);
            m_a[lo] = risk;
        }
        if (m_c[lo] * (500.0f / 32767.0f) > c) {
            float scaled = ClampF(c, -500.0f, 500.0f) * 32767.0f;
            m_c[lo] = (short)(scaled * 0.002f);
        }
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x0016fb50 (NONMATCHING the game receives seg directly in EDI and never saves EDI/EBX; this build receives seg in EAX and copies it into EDI (push edi; mov edi,eax) so the whole body shifts; tried: param order lane/seg swapped, seg as unsigned int, Clamp vs Min(Max()), hand-expanded Abs/Dot under inline_depth(0), XMM-clobbering stand-ins)
// Risk (and its two side components) of a position in lane `lane` at segment `seg`; the result
// is the map's risk byte for that channel. The game inlines Abs and Dot here but calls
// Normalise, Min and Max out of line, so those two are expanded by hand inside inline_depth(0).
int CB3AIAvoidanceMap::CalcRiskOfPosition(CAISegHolder *lane, unsigned short seg, const CVec4 *pos,
                                          float *a, float *b, float *c)
{
    *a = 0.0f;
    *b = 0.0f;
    *c = 0.0f;
    if (m_444 == 0.0f)
        return 0;
    float len = AILaneLength(seg, lane, seg);
    float alen = len;                   // Abs, expanded by hand (see below)
#if defined(_M_IX86)
    // HAND-ASM: core/maths.h Abs expanded (0x16FB91: movss [esp+4],xmm0; fld [esp+4]; fabs;
    // fstp [esp+4]; comiss from the slot); inline_depth(0) would call Abs out of line.
    __asm fld alen
    __asm fabs
    __asm fstp alen
#else
    alen = Abs(alen);
#endif
    if (!(alen > 1.5258789e-05f))
        return 0;
    if (seg != m_racer->m_seg || lane != m_racer->m_lane)
        len = AILaneLength(m_racer->m_seg, m_racer->m_lane, m_racer->m_seg);
    CVec4 p;
    AILanePoint(seg, lane, 1, &p);
    CVec4 dir;
    AILaneRight(lane, seg, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, p.v), dir.v);       // Dot(pos - p, dir)
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float d;
    _mm_store_ss(&d, sum3);
    float v = (d / len - (m_444 - m_44c) / m_444) * alen * g_aiRiskScale;
    int idx = Min(Max((int)(-v - -128.0f), 0), 255);
    GetChannelRisk(idx, a, b, c);
    return m_a[idx];
}
#pragma inline_depth()

// FUNCTION: 0x001705f0 (NONMATCHING one instruction scheduled differently: the game sets up `mov eax,esi` (ResetModelState's argument) before the nine pointer stores, this build after the fourth; tried: planner local before/after the compares and after AIResetShared, local copy of self, copy before the first store)
// Callers 0x1A9EC0 / 0x1A9F00 (CB3World::Construct): resets one AI driver (this=ESI).
void ResetAIDriver(C_vt_003B1204 *self)
{
    if (g_ai3F72C4 == -1)
        g_ai3F72C4 = 0;
    if (g_ai3F72D0 == -1)
        g_ai3F72D0 = 0;
    if (g_ai3F72C8 == -1)
        g_ai3F72C8 = 0;
    if (g_ai3F72CC == -1)
        g_ai3F72CC = 0;
    self->m_2464 = 0;
    if (g_ai3F72D4 == -1)
        g_ai3F72D4 = 0;
    CAIPlanner *planner = &self->m_planner;
    AIResetShared();
    void **raw = (void **)self;
    raw[0x21A0 / 4] = self;
    raw[0x2160 / 4] = self;
    raw[0x2164 / 4] = planner;
    *(void **)planner = planner;
    raw[0x1A04 / 4] = self;
    raw[0x1A08 / 4] = planner;
    raw[0x2150 / 4] = planner;
    raw[0x2154 / 4] = self;
    raw[0x2158 / 4] = planner;
    ResetModelState(self);
    self->m_1920 = 1;
    self->m_2464 = 1;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_aiRiskScale;                                     // 0x005a96ec
// ==== end datadefs ====
