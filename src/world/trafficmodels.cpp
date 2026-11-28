// Traffic manager (config/tu_split.csv tu 513, 0x19EBA0-0x1A6B40): lane records (CTrafficCar),
// the CB3TrafficSystem queues and bitmaps, and the spawn/route logic. Headers H1-H5 as world_013.
#include "core/hconst/h1.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>



// ---------------------------------------------------------------------------------------------
// Route frame spline (0x19EBA0 / 0x19FFA0)

// 0x00417390: the two 4x4 coefficient tables of the cubic spline used by GetFrame (rows: t^3, t^2, t, 1 weights
// for position; then the same for the derivative). Row r, column c weights point c. 16-aligned like the original:
// esc62: NOT the same object as include/ai/aispline.h's g_splineBasis (0x00415BA0, read by AISplineEval 0x1792F0):
// the game has two identical copies, and SplineBasis reads this one (it was named g_splineBasis here, so the
// harness, which masks addresses, matched while all 32 operands addressed 0x415BA0's name).
__declspec(align(16)) float g_splineBasisFrame[8][4] = {
    { -1.0f / 6.0f, 0.5f, -0.5f, 1.0f / 6.0f },
    { 0.5f, -1.0f, 0.5f, 0.0f },
    { -0.5f, 0.0f, 0.5f, 0.0f },
    { 1.0f / 6.0f, 2.0f / 3.0f, 1.0f / 6.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { -0.5f, 1.5f, -1.5f, 0.5f },
    { 1.0f, -2.0f, 1.0f, 0.0f },
    { -0.5f, 0.0f, 0.5f, 0.0f },
};

// FUNCTION: 0x0019eba0
// Blends four control points with the spline basis table: position matrix = rows 0-3, tangent matrix = rows 4-7 of g_splineBasisFrame.
void SplineBasis(const CVec4 *ctrl0, const CVec4 *ctrl1, const CVec4 *ctrl2, const CVec4 *ctrl3, CMatrix *posOut, CMatrix *tangentOut)
{
    CONV_STACK(ctrl3);
    CONV_STACK(posOut);
#define SPLINE_ROW(dst, r) {     CVec4 w3 = *ctrl3 * g_splineBasisFrame[r][3];     CVec4 w2 = *ctrl2 * g_splineBasisFrame[r][2];     CVec4 w1 = *ctrl1 * g_splineBasisFrame[r][1];     CVec4 w0 = *ctrl0 * g_splineBasisFrame[r][0];    (dst).v = _mm_add_ps(_mm_add_ps(_mm_add_ps(w0.v, w1.v), w2.v), w3.v); }
    SPLINE_ROW(posOut->row[0], 0);
    SPLINE_ROW(posOut->row[1], 1);
    SPLINE_ROW(posOut->row[2], 2);
    SPLINE_ROW(posOut->row[3], 3);
    SPLINE_ROW(tangentOut->row[0], 4);
    SPLINE_ROW(tangentOut->row[1], 5);
    SPLINE_ROW(tangentOut->row[2], 6);
    SPLINE_ROW(tangentOut->row[3], 7);
#undef SPLINE_ROW
}

// ---------------------------------------------------------------------------------------------
// CTrafficCar (lane record)

#pragma inline_depth(0)             // UpdateFrame: GetFrame stays out of line (esc550: GetFrame itself is outside the region)
// FUNCTION: 0x0019ff80
void CTrafficCar::UpdateFrame()
{
    GetFrame(pathParam, &g_trafficFrames[m_49]);
}

void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref);

// R11/esc44: GetFrame's CVec4 locals would limit BuildRouteFrame to two scratch register params; the
// game's call comes through a helper with no aligned object (w=EAX, b=ECX, a=EDX, out=ESI, ref pushed).
static __forceinline void BuildRouteFrameAt(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out,
                                            const CVec4 *ref)
{
    BuildRouteFrame(w, a, b, out, ref);
}

// esc458: core/maths.h's MMX Min/Max as forced inlines for GetFrame: the plain-inline header copies stay out-of-line
// calls even inside its `#pragma inline_depth(1)` island (the harness map has ?Min@@/?Max@@ and GetFrame calls them),
// the game expands them; these __forceinline copies expand in the island (362 -> 244) but not without it (363).
static __forceinline int MinForced(int a, int b)
{
#if defined(_M_IX86)
    int r;
    __asm {
        movd    mm0, a
        movd    mm1, b
        pcmpgtd mm0, mm1
        pand    mm1, mm0
        pandn   mm0, a
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
#else
    return a < b ? a : b;
#endif
}

static __forceinline int MaxForced(int a, int b)
{
#if defined(_M_IX86)
    int r;
    __asm {
        movd    mm0, b
        movd    mm1, b
        pcmpgtd mm0, a
        pand    mm1, mm0
        pandn   mm0, a
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
#else
    return a > b ? a : b;
#endif
}

// esc456: a + (b - a) * t in hand SSE asm, the operands through their own slots (GetFrame's
// `mov [a],ecx; mov esi,[a]; mov edi,[b]; movaps xmm0,[edi]; subps xmm0,[esi]; movss xmm1,t; shufps`).
static __forceinline CVec4 LerpVecAsm(const CVec4 *a, const CVec4 *b, float t)
{
    CVec4 r;
#if defined(_M_IX86)
    __asm {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
#else
    r.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b->v, a->v), _mm_set1_ps(t)), a->v);
#endif
    return r;
}

// esc550: GetFrame out of the depth-0 region; the game calls only GetX/GetZ (0x11540/0x116D0), SplineBasis and
// BuildRouteFrame out of line, through these wrappers.
static __forceinline float TmGetX(const CVec4 &v) { return v.GetX(); }
static __forceinline float TmGetZ(const CVec4 &v) { return v.GetZ(); }
static __forceinline void TmSplineBasis(const CVec4 *a, const CVec4 *b, const CVec4 *c, const CVec4 *d, CMatrix *p,
                                        CMatrix *q)
{
    SplineBasis(a, b, c, d, p, q);
}
#pragma inline_depth()

// FUNCTION: 0x0019ffa0 (NONMATCHING w51l 239 unchanged: the index clamp is now `MinForced(MaxForced(i + k - 1, 0), last)`, the game's operand roles (the hoisted constant 0 is Max's b at [esp+0x4c], the clamped value Max's a at [esp+0xa0]; last is Min's b, hoisted at [esp+0x1c]) with the same score; slotrefs.py: the game's vector/scalar slot ranks match ours, but ours puts tv (CVec4, 4 stores + 2 leas) at the lowest slots (+0x14..+0x20) where the game has it at +0x54 and the clamp param slots (zero, last, Max/Min results) at +0x14..+0x20 (ours +0x1c/+0x14/+0x18/+0x5c and Min's `a` +0x30 vs +0x20); w49o: re-measured 239, 254 insns vs the game's 258, no change made (the vector slot table of slotrefs.py has the same shape in both: lerp/ed slots at the same ranks, the game has 4 more scalar-slot rows around the Min/Max param slots); structure/callees right (GetX/GetZ out of line, Max/Min/Lerp expanded by hand, SplineBasis 0x19EBA0 MATCHES, UpdateFrame MATCHES) but frame is 0x1a4 vs 0x1b4 and the orig keeps lat at +0x30, i at +0x48 (reloaded each iteration), zero at +0x4c, Max/Min param slots at +0xa0/+0x20/+0x1c, tv at +0x50; ours allocates those slots elsewhere; tried: header Min/Max/Lerp inline (Min/Max stay out of line, GetX/GetZ inlined), forceinline wrappers under inline_depth(0), spelled-out asm with plain locals, spelled-out asm with by-value param slots;
// esc550 244 -> 239: out of the function-wide inline_depth(0) and its depth(1) islands: GetX/GetZ/SplineBasis
// through forwarding wrappers (244, same), CVec4 ed[8] and dir.Normalise() instead of the __m128 array and the hand
// copy (239); maths.h Min/Max instead of MinForced/MaxForced 290; left: the game keeps i in a stack slot
// ([esp+0x48], reloaded per loop pass) and the 121 stack-slot rows that follow (frame 0x1a4 vs 0x1b4).
// esc458 362 -> 244: the index clamp through TU-local __forceinline MinForced/MaxForced (maths.h's plain-inline asm
// Min/Max were still out-of-line calls in the island); left: 94 stack-slot rows (frame 0x1a4 vs 0x1b4); vec4.h's
// Lerp(ed[a], ed[b], t) for the six LerpVecAsm calls was 392 (worse, measured before the Min/Max change);
// esc456 602 -> 362: the core/maths.h MMX Min/Max and an asm LerpVecAsm (pointer params, `mov esi,a; mov edi,b`) as
// __forceinline calls inside `#pragma inline_depth(1)` islands of the depth-0 body (was __m128 intrinsics); __m128
// storage for ed[] (a CVec4 array calls the vector constructor iterator under depth 0: 376); GetX/GetZ stay
// out-of-line calls as in the game; left: frame 0x1a4 vs 0x1b4, the opening schedule and slot choices)
// Frame of the route at parameter t, shifted sideways by m_34: samples the lane-edge vertices of the four
// path points around t, blends them across the lane, fits the cubic spline and builds the frame from it.
__declspec(noinline) void CTrafficCar::GetFrame(float t, CTrafficFrame *out)
{
    CONV_STACK(t);
    CONV_STACK(out);
    CTrafficPath *p = (path == 0xFF) ? 0 : &g_trafficPaths[path];
    CDistanceTable *tab = p->curve.m_table;
    CVec4 lat;
    lat.x = m_34;
    int count = tab->count;
    int last = count - 1;
    int i = (int)t;
    if (i >= last) {
        i = count - 2;
        t = (float)last;
    }
    const CPathEdge *edges = tab->edges;
    const CVec4 *points = tab->points;
    float f = t - (float)i;
    CVec4 tv;
    tv.w = 1.0f;
    tv.y = f * f;
    tv.z = f;
    tv.x = tv.y * f;

    CVec4 ed[8];                        // (calls the vector constructor iterator under depth 0)
    for (int k = 0; k < 4; k++) {
        int idx = MinForced(MaxForced(i + k - 1, 0), last);
        ed[2 * k].v = points[edges[idx].left].v;
        ed[2 * k + 1].v = points[edges[idx].right].v;
    }

    CVec4 ahead = LerpVecAsm(&ed[2], &ed[4], TmGetZ(tv));
    CVec4 behind = LerpVecAsm(&ed[3], &ed[5], TmGetZ(tv));
    CVec4 pt0 = LerpVecAsm(&ed[0], &ed[1], TmGetX(lat));
    CVec4 pt1 = LerpVecAsm(&ed[2], &ed[3], TmGetX(lat));
    CVec4 pt2 = LerpVecAsm(&ed[4], &ed[5], TmGetX(lat));
    CVec4 pt3 = LerpVecAsm(&ed[6], &ed[7], TmGetX(lat));

    CVec4 dir = Vec4Sub(ahead, behind);
    dir.Normalise();

    CMatrix posM, tanM;
    TmSplineBasis(&pt0, &pt1, &pt2, &pt3, &posM, &tanM);
    BuildRouteFrameAt(&tv, &posM, &tanM, &out->m, &dir);
}

// The body of CTrafficCar::Reset, also expanded inline by CB3TrafficSystem::ResetAll (0x1A10E0).
static __forceinline void ResetCarFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->m_38 = 0;
    c->m_47 = 0xFF;
    c->path = 0xFF;
    c->behind = 0xFF;
    c->ahead = 0xFF;
    c->m_2C = 0.0f;
    c->m_00 = 0.0f;
    c->m_04 = 0.0f;
    c->pathParam = 0.0f;
    c->m_34 = 0.0f;
    c->m_20 = 0.0f;
    c->m_1C = 0.0f;
    c->m_08 = 5.0f;
    c->m_0C = -5.0f;
    c->m_flags = flags;
    c->m_4A = 0xFF;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->m_14 = 5.0f;
    c->m_4D = 0;
    c->m_18 = 0.0f;
    c->m_owner = 0xFF;
    c->m_24 = 0.0f;
    c->m_4C = 0;
    c->m_48 = 0;
    c->m_42 = 0xFF;
    c->m_43 = 0xFF;
    c->m_3C = 0xFFFF;
    c->m_3E = 0xFFFF;
}

// FUNCTION: 0x001a0940
void CTrafficCar::Reset()
{
    ResetCarFields(this);
}

// FUNCTION: 0x001a0600 (matched: lane slots indexed directly as laneCars[path->laneBase + i], no slot pointer locals; pointer locals rotated this to ECX)
// Removes the car from its lane: the neighbours' links, the path's nearest-car slot and every
// g_laneCars entry it occupies.
bool CTrafficRoute::Clear()
{
    CTrafficCar *self = (CTrafficCar *)this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = GetTrafficPath(m_path);
    if (self->ahead != 0xFF)
        GetTrafficCar(self->ahead)->behind = self->behind;
    if (self->behind != 0xFF)
        GetTrafficCar(self->behind)->ahead = self->ahead;
    else
        path->firstCar = self->ahead;
    int count = path->curve.m_table->count;
    int start = (int)m_30;
    if (start >= count)
        start = count - 1;
    for (int i = start; i >= 0; i--) {
        if (laneCars[path->laneBase + i] != self->m_49)
            break;
        if (self->behind != 0xFF)
            laneCars[path->laneBase + i] = self->behind;
        else
            laneCars[path->laneBase + i] = 0xFF;
    }
    int j = path->curve.m_table->count - 1;
    if (laneCars[path->laneBase + j] == self->m_49)
        laneCars[path->laneBase + j] = 0xFF;
    for (j--; j >= 0; j--) {
        if (laneCars[path->laneBase + j] == self->m_49)
            laneCars[path->laneBase + j] = laneCars[path->laneBase + j + 1];
    }
    self->behind = 0xFF;
    self->ahead = 0xFF;
    self->m_1C = 0.0f;
    return true;
}

// FUNCTION: 0x001a06f0
void CTrafficCar::Unlink()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficSystem.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficSystem.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == m_49) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CB3TrafficSystem

// FUNCTION: 0x001a3ea0
// Resets the traffic system: reseeds its random generator, links the 254 driver and car pool entries into free lists, and clears the per-racer tables, removed ring, lane mask and edge bits.
// Codegen notes: the seeds go through their own pointer (as an inline Seed would write them), stored before the zero register is set up; the removed ring is cleared one byte at a time (the compiler widens it to dword stores of a fresh EDX zero).
void CB3TrafficSystem::Init()
{
    {
        int *seedState = &m_seedA;               // {a, b}
        seedState[1] = 0x02B9D6F8;
        seedState[0] = (int)0xFD462907;
    }
    m_363A0 = 0.0f;
    m_363A4 = 0;
    m_363A6 = 0;
    for (int i = 0; i < 2; i++) {
        m_363A9[i] = 0;
        m_363A7[i] = 0;
    }
    m_pendingHead = (CB3TrafficVehicle *)m_drivers[0];
    m_363AB = 0;
    m_numPending = 0;
    m_numNodes = 0;
    m_363AE = 0;
    m_numLights = 0;
    m_363B0 = 0;
    m_363B1 = 0;
    m_363BC = 1;
    for (int driverIdx = 0; driverIdx < 254; driverIdx++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)m_drivers[driverIdx];
        if (driverIdx < 253) {
            driver->m_108 = (int)(driver + 1);
        } else {
            driver->m_108 = 0;
            m_pendingTail = driver;
        }
    }
    m_removedHead = 0;
    m_removedTail = 0;
    for (int ringIdx = 0; ringIdx < 0x20; ringIdx++)
        m_removedRing[ringIdx] = 0;
    m_routeCursor = (CTrafficCar *)m_cars[0];
    m_pad36398 = 0;
    m_removedRingPos = 0;
    for (int carIdx = 0; carIdx < 254; carIdx++) {
        if (carIdx < 253)
            ((CTrafficCar *)m_cars[carIdx])->behind = (unsigned char)(carIdx + 1);
    }
    for (int i = 0; i < 8; i++)
        m_freeDrivers[i] = 0;
    for (int i = 0; i < 8; i++)
        m_freeRoutes[i] = 0;
    for (int i = 0; i < 8; i++)
        m_36320[i] = 0;
    for (int racer = 0; racer < 6; racer++) {
        m_36350[racer] = 0;
        m_36356[racer] = 0;
        m_3635C[racer] = 0;
        for (int carIdx = 0; carIdx < 254; carIdx++) {
            m_racerDist[racer][carIdx] = 0.0f;
            m_racerFlag[racer][carIdx] = 0;
        }
        memset(m_36218[racer], 0, sizeof(m_36218[racer]));
        memset(m_362AE[racer], 0, sizeof(m_362AE[racer]));
    }
    m_laneMask = g_trafficLaneMask;
    m_36340 = 0;
    for (int remaining = 0x3E80, byteIdx = 0; remaining; remaining--, byteIdx++)
        m_laneMask[byteIdx] = 0xFF;
    memset(g_edgeBits, 0, 4000);
}

// FUNCTION: 0x001a30b0
unsigned char CB3TrafficSystem::RandomLane()
{
    m_seedA = (m_seedA << 16) + (m_seedA >> 16);
    m_seedA += m_seedB;
    m_seedB += m_seedA;
    unsigned char r = (unsigned)m_seedA % 3;
    switch (r) {
    case 0:
        return m_laneChoice[0];
    case 1:
        return m_laneChoice[1];
    }
    return m_laneChoice[2];
}

// FUNCTION: 0x001a38f0
// esc82: `if (!d) return 0;` puts the null exit's `ret` before the pushes (game: test/jne/ret); a
// wrapping `if (d) {..} return d;` jumps to the shared epilogue.
CB3TrafficVehicle *CB3TrafficSystem::PopPending()
{
    CB3TrafficVehicle *d = m_pendingHead;
    if (!d)
        return 0;
    m_pendingHead = (CB3TrafficVehicle *)d->m_108;
    d->m_108 = 0;
    SetSlotBit(m_freeDrivers, d->m_index);
    m_numPending++;
    d->m_174 |= 1;
    if (m_pendingHead == 0)
        m_pendingTail = 0;
    return d;
}

// FUNCTION: 0x001a3a10
CTrafficCar *CB3TrafficSystem::AdvanceRouteCursor()
{
    CTrafficCar *c = m_routeCursor;
    if (!c)
        return 0;
    m_routeCursor = GetTrafficCar(c->behind);
    c->Reset();
    SetSlotBit(m_freeRoutes, c->m_49);
    c->m_flags |= CARFLAG_FREE;
    return c;
}

// FUNCTION: 0x001a4150 ?TestEdgeBit@CB3TrafficSystem@@QAE_NHG@Z
// f38m 19 -> MATCH: the side bit is a byte variable set by an if/else (`sete dl` right after the byte load, before
// the `% 4`), and the shift is a byte variable built in two statements (`shl cl,1; add cl,dl`). A `side == 0`
// expression (bool local, ternary, inside the sum: 30) is scheduled after the modulo; an int sum gives dword ops
// (19). With the if/else the plain byte read is loaded first (f10a's one-member struct copy is not needed) and
// both parameters stay on the stack without CONV_STACK. The result must stay if/return true/return false (`!= 0`: 18).
bool CB3TrafficSystem::TestEdgeBit(int side, unsigned short index)
{
    if (m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    if (bits & mask)
        return true;
    return false;
}

// FUNCTION: 0x001a3970
void CB3TrafficSystem::ReleaseCar(CB3TrafficVehicle *car, bool restart)
{
    if (g_trafficFrozen2)
        QueueRemoved(car);
    else
        QueuePending(car);
    if ((!(car->m_174 & 4) || car->m_type == 8) && !(car->m_174 & 2) && restart)
        RestartDriver(&g_driverMgr, car);
    car->m_10c = 0;
    car->m_trailer = 0;
    ClearSlotBit(m_freeDrivers, car->m_index);
    car->m_174 &= ~1;
}

// FUNCTION: 0x001a3a80
// (esc217: the 2026-10-04 drift note is stale; the harness scores it MATCH again.)
void CB3TrafficSystem::FreeRoute(CTrafficCar *route)
{
    route->Reset();
    route->behind = m_routeCursor->m_49;
    m_routeCursor = route;
    ClearSlotBit(m_freeRoutes, route->m_49);
    route->m_flags &= ~CARFLAG_FREE;
}

// ---------------------------------------------------------------------------------------------
// Staged loading of one road section (p246_world; 0x1A3AE0). The state machine runs one stage per call.

// One 6-byte lane point of a section's list (read by 0x1A3470).
struct CLaneSpan
{
    short a, b;                         // +0x00, +0x02
    unsigned char path;                 // +0x04
    unsigned char kind;                 // +0x05
};
// One 0x58-byte record of the level's section table (CTrafficDataEx +0x4C/+0x50): per stage, the arrays it hangs
// onto the world's nodes, lights and lane table.
struct CLoadSection
{
    CLaneSpan     *spans;               // +0x00 stage 1: lane spans stepped one per call
    float         *nodeValues;          // +0x04 stage 2: 4 bytes each
    unsigned char *valueNode;           // +0x08 stage 2
    unsigned char *valueLink;           // +0x0C stage 2
    char          *times;               // +0x10 stage 3: 0x1C bytes each
    unsigned char *timesNode;           // +0x14
    unsigned char *timesGroup;          // +0x18
    CDistanceTable *tables;             // +0x1C stage 4
    unsigned char *tableNode;           // +0x20
    unsigned char *tableGroup;          // +0x24
    char          *laneInfos;           // +0x28 stage 5: 0x48 bytes each
    unsigned char *laneIndex;           // +0x2C
    CLightTiming  *lightTimings;        // +0x30 stage 0: 0x10 bytes each
    unsigned char *lightIndex;          // +0x34
    char          *events;              // +0x38 stage 6: 0xC bytes each (+0xA node, +0xB link)
    int            numEvents;           // +0x3C
    int            numValues;           // +0x40
    int            numTimes;            // +0x44
    int            numTables;           // +0x48
    float          carTime;             // +0x4C
    unsigned short m_50;                // +0x50
    unsigned char  m_52;                // +0x52
    unsigned char  numSpans;            // +0x53
    unsigned char  numLaneInfos;        // +0x54
    unsigned char  numLights;           // +0x55
    char           m_pad56[2];
};
struct CLoadSectionTable
{
    char          m_pad00[0x4C];
    CLoadSection *sections;             // +0x4C
    int           numSections;          // +0x50
};
// The world as the section loader reads it.
struct CLoadWorld
{
    CLoadSectionTable *m_data;          // +0x000000
    CRoadNode          m_nodes[1];      // +0x000004 (0x118 each)
    char               m_pad11C[0x117CC - 0x11C];
    CTrafficLight      m_lights[1];     // +0x0117CC
    char               m_pad117E4[0x123CC - 0x117E4];
    CLaneEntry         m_laneEntries[1];// +0x0123CC
    char               m_pad123D4[0x363A0 - 0x123D4];
    float              m_363A0;
    unsigned short     m_363A4;         // +0x363A4
    unsigned char      m_363A6;         // +0x363A6
    char               m_pad363A7[0x363B1 - 0x363A7];
    unsigned char      m_section;       // +0x363B1 section being loaded
    unsigned char      m_stage;         // +0x363B2
    unsigned char      m_sub;           // +0x363B3
    char               m_pad363B4[3];
    unsigned char      m_363B7;         // +0x363B7
    unsigned char      m_363B8;         // +0x363B8
    unsigned char      m_hasEdgeBits;   // +0x363B9
    char               m_pad363BA[3];
    unsigned char      m_363BD;         // +0x363BD
};
struct CTrafficWorldView;
void __stdcall StepLaneSpan(CTrafficWorldView *world, const CLaneSpan *span, int a, int b, int racer);
extern bool g_752D80;                   // 0x00752D80

// FUNCTION: 0x001a3ae0 (NONMATCHING near-miss: stage/section bytes swap EDX/ECX (orig section=DL, stage=CL), StepLaneSpan arg lea is scheduled after push ebp, and stages 3/4/6 differ only through the NONMATCHING callees RefreshTimes/AssignLinkCars/FlushLink (this=EDI vs stack); case 1 span arrives in ECX not EAX = StepLaneSpan 0x1A3470's convention in our build; case 7 cmp folds [eax+0x50] in the game; tried: stage/section byte locals, section++ cached in a local (worse), cached data=world->m_data local in case 7 (93: data goes to ESI), stage declared before section (78), no section local (60), int section / stage after rec / unsigned section (all 58 tie), CLoadData local (build error); suspect: StepLaneSpan convention (its src body puts span in ECX, game EAX; StepLaneSpan itself 670) + regalloc tie of the section/stage bytes; best score 58)
// f39c (44 today, conventions of all four callees agree; 8 more forms, none better): the compare operands swapped
// 48, stage read before rec 66, `int stage` 100; a `sections` local, `switch (world->m_stage)`, `sections + n`,
// `++stage` in case 1, pre-increment in case 7: all the same 44.
// f9a (50 holds): the rows left are the section/stage byte homes (game section=DL, sections=ECX, stage=CL; ours
// CL/EDX/DL) and case 7's `cmp ecx,[data+0x50]`, which ours loads into EDX first. Tried: a section byte local used
// in case 0 only 51, in case 7 (`++section` stored back) 88, in both 116, with a data local 116, no stage local
// (`world->m_stage++` in case 1) 52, the case 7 tests negated 50.
// f39f (44 holds, 8 more forms): a section byte / int local used for rec only, rec in two statements
// (`rec = sections; rec += m_section`), declarations split from their assignments, stage declared first,
// `m_section = m_section + 1` in case 7, `++stage` in case 1: all 44; `int stage` 100. The game's homes are
// data EAX, section EDX, stage ECX (ours section ECX, stage EDX): one mirrored choice, the other rows follow.
void __stdcall StepSectionLoad(CLoadWorld *world, float t)
{
    CLoadSection *rec = &world->m_data->sections[world->m_section];
    unsigned char stage = world->m_stage;
    switch (stage) {
    case 0 :
        if (world->m_section != 0) {
            if (world->m_hasEdgeBits) {
                world->m_stage = 2;
                return;
            }
        }
        for (int i = 0; i < rec->numLights; i++) {
            CTrafficLight *light;
            light = &world->m_lights[rec->lightIndex[i]];
            light->m_timing = &rec->lightTimings[i];
            light->m_phaseLength = *(float *) light->m_timing;
            light->m_phaseStart = t;
            light->m_phase = 2;
        }
        world->m_stage = (world->m_hasEdgeBits != 0) + 1;
        return;
    case 1 :
        if (world->m_section != 0) {
            if (world->m_sub < rec->numSpans) {
                StepLaneSpan((CTrafficWorldView *) world, &rec->spans[world->m_sub], 0, 0, 0);
                world->m_sub++;
                return;
            }
            world->m_sub = 0;
        }
        world->m_stage = stage + 1;
    case 2 :
        for (int i = 0; i < rec->numValues; i++) {
            world->m_nodes[rec->valueNode[i]].m_00[rec->valueLink[i]] = (int) & rec->nodeValues[i];
        }
        ++world->m_stage;
        return;
    case 3 :
        for (int i = 0; i < rec->numTimes; i++) {
            CRoadNode *node = &world->m_nodes[rec->timesNode[i]];
            node->m_times[rec->timesGroup[i]] = (float *)(rec->times + i * 0x1C);
            if (world->m_section) {
                node->RefreshTimes(t, false);
            }
        }
        world->m_stage++;
        return;
    case 4 :
        for (int i = 0; i < rec->numTables; i++) {
            CRoadNode *node = &world->m_nodes[rec->tableNode[i]];
            node->m_tables[rec->tableGroup[i]] = &rec->tables[i];
            if (world->m_section) {
                node->AssignLinkCars(rec->tableGroup[i]);
            }
        }
        world->m_stage++;
        return;
    case 5 :
        for (int i = 0; i < rec->numLaneInfos; i++) {
            world->m_laneEntries[rec->laneIndex[i]].m_00 = (int)(rec->laneInfos + i * 0x48);
        }
        world->m_stage++;
        return;
    case 6 :
        if (world->m_363B8) {
            for (int i = 0; i < rec->numEvents; i++) {
                char *ev = rec->events + i * 12;
                CRoadNode *node = &world->m_nodes[(unsigned char) ev[0xA]];
                node->m_30[(unsigned char) ev[0xB]] = (int) ev;
                if (world->m_section > 0) {
                    node->FlushLink((unsigned char) ev[0xB]);
                }
            }
        }
        world->m_stage++;
        return;
    case 7 :
        world->m_section++;
        if (!world->m_363B7 && !world->m_363B8) {
            if ((int) world->m_section < world->m_data->numSections) {
                world->m_363A4 = world->m_data->sections[world->m_section].m_50;
                world->m_363A6 = world->m_data->sections[world->m_section].m_52;
            } else {
                world->m_363A6 = world->m_363A4 = 0;
            }
        } else {
            if ((int) world->m_section < world->m_data->numSections) {
                if (world->m_363B8 && g_752D80) {
                    world->m_363A0 = 0.1f;
                } else {
                    *(int *) & world->m_363A0 = *(int *) & world->m_data->sections[world->m_section].carTime;
                }
            } else {
                world->m_363A0 = -1.0f;
            }
        }
        world->m_stage = world->m_363BD = 0;
        return;
    }
}

// FUNCTION: 0x001a41a0
void CB3TrafficSystem::QueuePending(CB3TrafficVehicle *d)
{
    if (m_pendingHead == 0) {
        m_pendingHead = d;
        m_pendingTail = d;
        d->m_108 = 0;
    } else {
        m_pendingTail->m_108 = (int)d;
        d->m_108 = 0;
        m_pendingTail = d;
    }
    m_numPending--;
}

// FUNCTION: 0x001a41f0
void CB3TrafficSystem::QueueRemoved(CB3TrafficVehicle *d)
{
    if (m_removedHead == 0) {
        m_removedHead = d;
        m_removedTail = d;
        d->m_108 = 0;
    } else {
        m_removedTail->m_108 = (int)d;
        d->m_108 = 0;
        m_removedTail = d;
    }
    m_removedRing[m_removedRingPos] = 0x78;
    if (++m_removedRingPos >= 0x20)
        m_removedRingPos = 0;
}

// FUNCTION: 0x001a46b0
int CompareByFloat4(const void *a, const void *b)
{
    float x = ((const float *)a)[1];
    float y = ((const float *)b)[1];
    if (y > x)
        return -1;
    return 1;
}

// FUNCTION: 0x001a46d0
int CompareByKeyByte9(const void *a, const void *b)
{
    char x = ((const char *)a)[9];
    char y = ((const char *)b)[9];
    return (x >= y) ? 1 : -1;
}

// ---------------------------------------------------------------------------------------------
// r1_world additions

// 0x004D2408 (pairs) / 0x004D2A08: lookup of a lane value by a two-word key.
extern CRoadNetwork g_roadNet;               // 0x006137E0's network view (this is dropped by FindLinkAfter)
extern unsigned char g_trafficFrozenFlag;    // 0x00752D80
extern const float kTrafficFixedStep;        // 0x003B1770
extern int g_laneKeys[128][2];
extern int g_laneValues[128];
struct SLaneKey { int lo, hi; };             // fx/fxtypes.h

// FUNCTION: 0x001a2860
void CB3TrafficSystem::SetLaneByKey(SLaneKey key, int slot)
{
    CONV_STACK_THIS();
    CONV_STACK(slot);
    for (int i = 0; i < 128; i++) {
        if (key.lo == g_laneKeys[i][0] && key.hi == g_laneKeys[i][1]) {
            ((int *)this)[0x34420 / 4 + slot] = g_laneValues[i];
            return;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// p293_world: SpawnOnLink (0x1A2B20)
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"

#if 1   // p569: harness-visible. (old note) p293_worl NONMATCHING attempt: enabling it regresses ReleaseCar 0x1A3970 and AdvanceLink 0x1A5C70 (p557: re-measured 31/66 -> 29/66, the second caller of ReleaseCar re-homes its this/car; the three callee stand-ins it needs, Setup 0x1A7210 / CRandomGen::Next / AddCrashedCar, are saved in build/agent_p557_trafficmodels.spawn.cpp.txt); on in the MVP link (mvp_loop25: traffic spawning)
// p569 (esc58 group 2): ReleaseCar 0x1A3970 is a register-param callee (this=ESI, car=EBX); the draft's calls go through a
// no-aligned-object wrapper so the callee keeps its convention.
static __forceinline void SpawnRelease(CB3TrafficSystem *w, CB3TrafficVehicle *car, bool restart) { w->ReleaseCar(car, restart); }
#pragma inline_depth(1)
// FUNCTION: 0x001a2b20 (NONMATCHING w59c 454, unchanged: the game's `this` is ESI (ReleaseCar's this, no copy at its 7 sites) and route EDI (Place's this needs `mov esi,edi`, then `this` is reloaded from [ebp+8] after the call), push edi shrink-wrapped after the entry checks; ours the swap; tried: SpawnRelease as a macro (`w->ReleaseCar` direct: 545, this still EDI), d declared before route (454, same); w22a 516 -> 454: `a2` is passed to Setup as the game does, a raw dword push, which VC emits only when the callee's parameter is also unsigned char (probe build/agent_w22a/t1.cpp: `g(int, unsigned char)` pushes the dword, `g(int, int)` movzx's), so Setup 0x1A7210 is now `Setup(int type, unsigned char flags)` (include/traffic/trafficcar.h, traffic_003.cpp, still MATCH; decorated name ...QAE_NHE@Z); w22a leads: the game re-reads the key-loop bound `movsx edx,[esi+0x34450]` at the loop bottom (ours keeps it in a register; a volatile read gives 445 but is not plausible), `this` in ESI (ReleaseCar's this=ESI) and route in EDI where ours has them swapped (a `CTrafficRoute *placed` alias for Place folded: same 454); the game's three failure tails (`Release(d, flag); FreeRoute(route); return 0`) are tail-merged only where the registers agree, which follows from the this/route swap; older: structure/branches/callee order identical but `this` is homed in EDI and route in ESI (game: this reloaded from [ebp+8], route EDI, cur/t ESI), which also makes ReleaseCar 0x1A3970 take this=EDI/car=ESI instead of this=ESI/car=EAX and regresses it; kept under #if 0 so ReleaseCar keeps matching, the harness uses a stand-in; tried: BindLaneBody forceinline helper (not inlined under inline_depth(0)), open-coded loops, operand order of the pending checks, CONV_STACK_THIS/CONV_STACK pins (no change), this copy local (folded), volatile seed pointer (worse))
CB3TrafficVehicle *CB3TrafficSystem::SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, CTrafficPath *path, float pathParam,
                                           float nodeValue, float timeValue, unsigned char a0, unsigned char a1, unsigned char a2)
{
    CTrafficCar *route;
    CB3TrafficVehicle *d;
    if (((unsigned char *)this)[0x363BE] == 0 && type != 0 && m_pendingHead != 0 && m_pendingHead->m_108 != 0) {
        if (type == 7) {
            if (m_numPending + 3 > m_363AB)
                return 0;
        } else if (m_numPending + 2 > m_363AB) {
            return 0;
        }
        d = PopPending();
        route = AdvanceRouteCursor();
        if (route == 0) {
            if (d != 0) {
                SpawnRelease(this, d, false);
                return 0;
            }
            return 0;
        }
        if (d != 0) {
            for (int i = 0; i < *((signed char *)this + 0x34450); i++) {
                const int *keys = (const int *)((char *)this + 0x34390) + i * 2;
                if (key0 == keys[0] && key1 == keys[1]) {
                    d->m_body = *(CTrafficBody **)((char *)this + 0x343F0 + i * 4);
                    d->m_176 = (unsigned char)i;
                    break;
                }
            }
            if (!d->Setup(type, a2)) {
                SpawnRelease(this, d, false);
                FreeRoute(route);
                return 0;
            }
            unsigned r = ((CRandomGen *)&m_seedA)->Next();
            route->m_00 = nodeValue;
            if (!((CTrafficRoute *)route)->Place(path, pathParam, (float)((double)(int)(r % 1000 - 500) * 0.0001f + 0.5f), 1)) {
                SpawnRelease(this, d, false);
                FreeRoute(route);
                return 0;
            }
            d->m_route = (CTrafficRoute *)route;
            d->m_speed = route->m_2C;
            route->m_4A = d->m_index;
            route->m_4D = (unsigned char)type;
            route->m_24 = timeValue;
            if (d->m_body != 0) {
                route->m_08 = d->m_body->boxMin.z;
                route->m_0C = d->m_body->boxMax.z;
            }
            d->m_128 = (float)(unsigned char)((CRandomGen *)&m_seedA)->Next();
            d->m_17a |= 1;
            ((CTrafficCar *)d->m_route)->UpdateFrame();
            d->m_matrix = ((CTrafficFrame *)((char *)this + 0x2F430))[((CTrafficCar *)d->m_route)->m_49].m;
            d->m_matrix.row[3] += d->m_matrix.row[1] * d->m_120;
            if (!(d->m_174 & 4) || type == 8)
                ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)d);
            d->m_171 = 0;
            d->m_c9 = a0;
            if (type == 7 || type == 8 || type == 9) {
                CB3TrafficVehicle *cur = d;
                int n = (type == 7) + 1;
                for (int k = 0; k < n; k++) {
                    CB3TrafficVehicle *t = PopPending();
                    if (t == 0) {
                        SpawnRelease(this, d, false);
                        FreeRoute(route);
                        return 0;
                    }
                    t->m_body = cur->m_body;
                    t->m_176 = cur->m_176;
                    if (!t->Setup(type, a2)) {
                        SpawnRelease(this, d, false);
                        SpawnRelease(this, t, false);
                        FreeRoute(route);
                        return 0;
                    }
                    cur->m_trailer = t;
                    t->m_10c = (int)cur;
                    t->m_speed = cur->m_speed;
                    t->m_c9 = a0;
                    if (t->m_body != 0)
                        route->m_0C = t->m_body->boxMax.z + cur->m_134 + t->m_138;
                    t->m_128 = (float)(unsigned char)((CRandomGen *)&m_seedA)->Next();
                    t->m_17a |= 1;
                    t->m_matrix = cur->m_matrix;
                    if (type == 8 || type == 9)
                        t->m_138 = t->m_134;
                    if (type == 8)
                        ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
                    cur = t;
                }
            }
            if (mask == 0)
                return d;
            CB3TrafficVehicle *t = PopPending();
            if (t == 0) {
                SpawnRelease(this, d, true);
                FreeRoute(route);
                return 0;
            }
            for (int j = 0; j < *((signed char *)this + 0x34450); j++) {
                const int *keys = (const int *)((char *)this + 0x34390) + j * 2;
                if (e2 == keys[0] && e3 == keys[1]) {
                    t->m_body = *(CTrafficBody **)((char *)this + 0x343F0 + j * 4);
                    t->m_176 = (unsigned char)j;
                    break;
                }
            }
            if (!t->Setup(mask, a2)) {
                SpawnRelease(this, t, false);
                SpawnRelease(this, d, true);
                FreeRoute(route);
                return 0;
            }
            d->m_trailer = t;
            t->m_10c = (int)d;
            t->m_speed = d->m_speed;
            if (t->m_body != 0)
                route->m_0C = t->m_body->boxMax.z + t->m_138 + d->m_134;
            CRandom *rng = (CRandom *)&m_seedA;
            rng->a = (rng->a << 16) + (rng->a >> 16);
            rng->a += rng->b;
            rng->b += rng->a;
            t->m_128 = (float)(rng->a & 0xFF);
            t->m_17a |= 1;
            t->m_matrix.row[0].v = d->m_matrix.row[0].v;
            t->m_matrix.row[1].v = d->m_matrix.row[1].v;
            t->m_matrix.row[2].v = d->m_matrix.row[2].v;
            t->m_matrix.row[3].v = d->m_matrix.row[3].v;
            ((CEntityTable *)g_driverMgr)->AddCrashedCar((CCrashCar *)t);
            t->m_171 = RandomLane();
            t->m_c9 = a1;
            return d;
        }
        FreeRoute(route);
        return 0;
    }
    return 0;
}
#pragma inline_depth()
#endif


// FUNCTION: 0x001a5f40
unsigned __int64 CRoadNode::GetTypeInfo()
{
    const unsigned __int64 *t = (const unsigned __int64 *)g_trafficSystem.m_data;
    unsigned char f = m_links->m_flags;
    if (f & 1)
        return t[0];
    if (f & 2)
        return t[1];
    if (f & 4)
        return t[2];
    if (f & 8)
        return t[3];
    if (f & 0x10)
        return t[4];
    return 0;
}

// FUNCTION: 0x001a5f90
unsigned char CSpawnWeights::Pick()
{
    int sum = 0;
    unsigned r = g_trafficRandom.Int() % 100;
    unsigned char i = 0;
    do {
        sum += weight[i];
        if ((int)r <= sum)
            return i;
        i++;
    } while (i < 8);
    return i;
}

// FUNCTION: 0x001a5d70
void CRoadNode::Clear()
{
    for (int i = 0; i < 4; i++) {
        m_00[i] = 0;
        m_times[i] = 0;
        m_tables[i] = 0;
        m_110[i] = 0;
        m_30[i] = 0;
        for (int j = 0; j < 7; j++)
            m_9c[i][j] = 0;
    }
    m_links = 0;
}

// FUNCTION: 0x001a4420
// Found by tools/permuter.py: the dst->row alias (tmp2/tmp0) is what makes the row stores use the folded
// [ecx+eax+0x7D0] addressing before the dst lea, as the original does.
void AddDriverToBatch(CB3TrafficVehicle *driver, int id, CDriverBatch *batch)
{
    CVec4 t;
    t.v = driver->m_matrix.row[0].v;
    CMatrix3 *dst = &batch->matrices[batch->count];
    CMatrix3 *tmp2 = dst;
    CVec4 *tmp0 = tmp2->row;
    dst->row[0].v = t.v;
    t.v = driver->m_matrix.row[1].v;
    dst->row[1].v = t.v;
    t.v = driver->m_matrix.row[2].v;
    tmp0[2].v = t.v;
    batch->ids[batch->count] = id;
    batch->count++;
}

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
// FUNCTION: 0x001a6070 ?RunLink@@YGXHPAUCRoadNode@@HHHHH_N@Z
// f39f 17 -> MATCH, two steps: (1) 17 -> 2: the car behind is looked up with GetTrafficCar in EACH arm of the
// lane-car if/else (`sc = GetTrafficCar(path->firstCar)` / `sc = GetTrafficCar(car's +0x45)`) and null-tested after
// the join: the test block then has two predecessors, so the game's explicit `test ecx,ecx` after
// `add ecx,g_trafficCars` survives, and the two expansions are tail-merged; one lookup after the join (c assigned
// per arm) branched on the add's flags in every form. (2) 2 -> 0: (float)lo / (float)hi as loop-body locals
// declared lo first (`float flo = (float)lo; float fhi = (float)hi;`): the latch reloads XMM3 (lo) before XMM4
// (hi); the casts written at each use reload hi first, the locals declared hi first 23, declared before the
// loop 241.
// History (f39c 71 -> 17, two steps:(1) 71 -> 48: the travel time as its own local (`minutes = span / speed * K; n = minutes * sum`): as one expression VC reassociates it to sum / speed * span * K so it can start in sum's register, which also swapped the homes of sum and the zero (now XMM3 / XMM0 as the game); `n *= K; n *= sum` steps or `sum * (..)` give the same code; (2) 48 -> 17: harness/world/trafficmodels.standins.cpp links ParamAt 0x19E160's real body (a read-only leaf), so the random state stays in ESI across the call as in the game (the old stand-in stored to two sink globals); left: the game's explicit `test ecx,ecx` after `add ecx,g_trafficCars` (ours branches on the add's flags in every form: GetTrafficCar(c) alone 17, `c == 0xFF || !(sc = GetTrafficCar(c))` 25, `start = 0; if (c != 0xFF) ..` 34, an explicit 0xFF test around the pointer test 303), the 2-byte loop pad that follows from it, and the reload order of (float)lo / (float)hi at the `continue` join (game XMM3 then XMM4);w23c 198 -> 71:`*2.0f` kept as its own statement (`signedRand`) so the compiler does not fold it into the 0.3f / 0.15f (it turned `(r-0.5)*2*p*0.3 + p` into `(r*0.6+1)*p`: 198 -> 154), `mask = 11` before PickSpawnEntry(mask) with an if/else for 0 (the game keeps the 11 in a stack slot: 112), `r` as if/else, `count <= 0`, `start` as if (!sc) / else (71); left: the game re-tests the computed sc pointer (`test ecx,ecx`; ours drops it whatever the form: char-arithmetic base, `sc = &cars[c]; if (c == 0xFF) sc = 0` 127), sum/zero take xmm3/xmm0 in the game and xmm0/xmm3 in ours (so n = sum/speed*span*K reassociated), ours reloads the random state after ParamAt (the harness stand-in writes g_s2/g_sf2; a read-only stand-in loses AdvanceLink 0x1A5C70 and FlushLink 0x1A6A30); esc553 246 -> 198: the key pairs as `struct { int a, b; }` locals as in StepLink (216; key slots +0x40/+0x48 now the game's) and then lo/hi as one if/else (no longer moves pos to the stack once the zero key2 is a struct: StepLinks still MATCH); left: every slot below +0x30 4 higher than the game's, the game keeps `mask` in a stack slot (+0x34, shared with the fild temp) where ours propagates 11, the sc re-test; tried esc553: GetTrafficCar(c) for sc (same), `int start = 0; if (sc) ..` (258); esc427 256 -> 246: the next-car lookup through a `CTrafficCar *car` pointer (the game adds the table base once and reads +0x30/+0x45 from it) and `sc` as a ternary; left: the game re-tests the computed sc pointer (`test ecx,ecx`) where ours threads the c == 0xFF branch, lo/hi as one if/else, and the frame slots; convention right (StepLinks 0x1A5FE0 MATCHES against this body) and prologue/zero stores/path ternary identical; differs: the game stores lo/hi from one if/else (cmp; jge; two stores per arm) where the two ternaries give a store-then-jl shape, and the locals sit in other frame slots (key2/key3 +0x30/+0x34 vs +0x40/+0x44); tried (esc43): if/else lo/hi (pos goes to the stack: the zero constant takes ESI and StepLinks breaks), flo/fhi locals vs (float)lo in the loop, unrolled vs countdown rate sum)
// esc43: the convention of this body is fragile. pos is a register param (EAX, copied to ESI) only while its uses
// outrank the entry zero constant (key2/key3/weight2 = 0 and the null path): the ternary pair gives pos four uses;
// the if/else form gives three and the zero takes ESI, pos goes to the stack and StepLinks stops matching. The two
// in-loop CRandom steps are the inline Int() * scale (the game calls Float 0x48760 only for the route jitter), the
// rate sum is a countdown pointer walk (not unrolled) and node->GetTypeInfo() supplies the keys when m_links->m_pad0C
// has bit 2: without them link went to the stack (p471_mix).
// link=EBX, node=EDI, pos=EAX, point=EDX, stack (side, racers, count, mode), ret 0x10. Spawns the traffic of
// one node link over the point span [min(pos, point), max(pos, point)]: the number of cars is
// span / (speed mph * 0.44704) / 60 * the sum of the link's six rates; each one is placed at a (randomly
// spaced, +-30% jittered) parameter, checked with CanUse, typed with PickSlot / PickSpawnEntry and spawned
// with SpawnOnLink; a car within 160 m of a racer is removed.
void __stdcall RunLink(int link, CRoadNode *node, int pos, int point, int side, int racers, int count, bool mode)
{
    struct { int a, b; } key2;
    key2.a = 0;
    key2.b = 0;
    unsigned char weight2 = 0;
    int index = node->m_links->path[link];
    CTrafficPath *path = index == 0xFF ? 0 : &g_trafficPaths[index];
    if (node->m_links->m_pad0C & 2)
        return;
    int lo, hi;
    if (pos < point) {
        lo = pos;
        hi = point;
    } else {
        lo = point;
        hi = pos;
    }
    float span;
    if (mode) {
        unsigned char c = g_laneCars[path->laneBase + lo];
        int end;
        CTrafficCar *sc;                // f39f: looked up in each arm; the two expansions are tail-merged
        if (c == 0xFF) {
            end = path->curve.m_table->count - 1;
            sc = GetTrafficCar(path->firstCar);
        } else {
            CTrafficCar *car = &g_trafficCars[c];
            end = (int)*(float *)((char *)car + 0x30);
            sc = GetTrafficCar(*((unsigned char *)car + 0x45));
        }
        int start;
        if (!sc)
            start = 0;
        else
            start = (int)*(float *)((char *)sc + 0x30);
        if (end < hi)
            span = path->curve.m_table->entries[hi].distance - path->curve.m_table->entries[lo].distance;
        else if (end - hi < lo - start)
            span = path->curve.m_table->entries[end].distance - path->curve.m_table->entries[lo].distance;
        else
            span = path->curve.m_table->entries[hi].distance - path->curve.m_table->entries[start].distance;
    } else {
        span = path->curve.m_table->entries[hi].distance - path->curve.m_table->entries[lo].distance;
    }
    float sum = 0.0f;
    const float *rate = node->m_times[link];
    for (int k = 6; k; k--)
        sum += *rate++;
    if (sum <= 0.0f)
        return;
    float speed = *(float *)node->m_00[link] * 0.44704f;
    if (speed <= 0.0f)
        return;
    float minutes = span / speed * 0.016666668f;
    float n = minutes * sum;
    if (n < 0.5f)
        return;
    float spacing = span / n;
    int total = (int)(n + 0.5f);
    for (int i = 0; i < total; i++) {
        float r;
        if (!g_trafficFrozen && !g_trafficNoBlink)
            r = (float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale * spacing;
        else
            r = spacing;
        float flo = (float)lo;          // f39f: loop-body locals, lo first (the latch reloads lo, then hi)
        float fhi = (float)hi;
        float p = path->curve.ParamAt((float)i * r) + flo;
        float signedRand = ((float)(unsigned)g_trafficRandom.Int() * g_breakerRandScale - 0.5f) * 2.0f;
        float jitter = signedRand * p * 0.3f;
        p += jitter;
        if (flo > p) p = flo;
        if (p > fhi) p = fhi;
        if (!node->CanUse(link, side, (int)p))
            continue;
        int slot = node->PickSlot(link, sum);
        struct { int a, b; } key;       // esc553: one 8-byte local, as StepLink 0x1A5910
        unsigned char weight;
        if (node->m_links->m_pad0C & 2) {
            *(unsigned __int64 *)&key = node->GetTypeInfo();
            weight = 0;
        } else {
            CSpawnEntry *se = PickSpawnEntry(slot);
            key.a = se->keyA;
            key.b = se->keyB;
            weight = ((CSpawnWeights *)se)->Pick();
        }
        int mask;
        if (slot == 4) {
            mask = 11;
            CSpawnEntry *s2 = PickSpawnEntry(mask);
            key2.a = s2->keyA;
            key2.b = s2->keyB;
            weight2 = ((CSpawnWeights *)s2)->Pick();
        } else {
            mask = 0;
        }
        CB3TrafficVehicle *d = g_trafficSystem.SpawnOnLink(slot, key.a, key.b, mask, key2.a, key2.b, path, p,
                                                       *(float *)node->m_00[link], node->m_times[link][slot],
                                                       weight, weight2, 0);
        if (!d)
            return;
        char *cursor = (char *)d->m_route + 0x47;
        CDistanceTable *t;
        if (node->m_tables[link]->count <= 0) {
            *cursor = (char)0xFF;
            t = 0;
        } else {
            *cursor = node->m_cursor[link];
            node->m_cursor[link]++;
            node->m_cursor[link] = node->m_cursor[link] % node->m_tables[link]->count;
            if (!node->m_tables[link])
                *cursor = (char)0xFF;
            t = node->m_tables[link];
        }
        *(CDistanceTable **)((char *)d->m_route + 0x38) = t;
        *(float *)d->m_route = *(float *)node->m_00[link];
        float *speedp = (float *)d->m_route;
        if (!*(CDistanceTable **)((char *)speedp + 0x38) && !g_trafficFrozen && !g_trafficNoBlink) {
            float signedRand = (g_trafficRandom.Float() - 0.5f) * 2.0f;
            float jitter = signedRand * *speedp * 0.15f;
            *speedp += jitter;
        }
        for (int k = 0; k < count; k++) {
            CVec4 diff;
            diff.v = _mm_sub_ps((*(const CVec4 **)(racers + k * 0x10))->v, ((const CVec4 *)((char *)d + 0xA0))->v);
            diff.y = 0.0f;
            if (diff.Length() < 160.0f) {
                d->Remove();
                break;
            }
        }
    }
}

// FUNCTION: 0x001a6610
bool CRoadNode::CanUse(int link, int side, int point)
{
    int index = m_links->path[link];        // an int table: the 0xFF test is a full-width compare
    CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
    if (point >= path->curve.m_table->count)
        return false;
    if (point == 0 && m_scripted)
        return true;
    if (g_trafficSystem.TestEdgeBit(side, (unsigned short)(path->laneBase + point)))
        return false;
    return true;
}

// FUNCTION: 0x001a6860
CDistanceTable *CRoadNode::NextTable(bool minus, int base, unsigned char offset, unsigned char *outCursor)
{
    int i = minus ? base - offset : base + offset;
    if (m_tables[i]->count <= 0) {
        *outCursor = 0xFF;
        return 0;
    }
    *outCursor = m_cursor[i];
    m_cursor[i]++;
    m_cursor[i] = m_cursor[i] % m_tables[i]->count;
    if (m_tables[i] == 0)
        *outCursor = 0xFF;
    return m_tables[i];
}

// FUNCTION: 0x001a0b00
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car)
{
    if (car->m_flags & CARFLAG_PENDING_LINK)
        return;
    for (int i = 0; i < path->numLanes; i++) {
        const CLaneEntry *entry = &g_laneEntries[path->lane[i]];
        if (entry->info->key == (int)car->pathParam + 4 + offset) {
            if (CarCheckLane(car, car->m_4D, &car->m_4C, &car->m_48, entry))
                car->m_flags |= CARFLAG_PENDING_LINK;
            else
                car->m_flags &= ~CARFLAG_PENDING_LINK;
            return;
        }
    }
}

// FUNCTION: 0x001a5dc0
float CRoadNode::RandomTime(int group, int slot, float add)
{
    unsigned u = g_trafficRandom.Int();
    float base = 60.0f / m_times[group][slot];
    float r = (float)u * kRandScale - 0.5f;
    float jitter = (r + r) * base;          // a separate statement stops the compiler factoring base out
    return jitter * 0.3f + base + add;
}

// FUNCTION: 0x001a6590
int CRoadNode::PickSlot(int group, float scale)
{
    unsigned r = g_trafficRandom.Int();
    float limit = (float)r * kRandScale * scale;
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        if (i == 11)
            continue;
        sum += m_times[group][i];
        if (sum > limit)
            return i;
    }
    return 1;
}

// FUNCTION: 0x001a5fe0
void CRoadNode::StepLinks(int a, int b)
{
    CONV_STACK_THIS();
    for (int k = 0; k < m_links->numLinks; k++) {
        int index = m_links->path[k];
        CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
        int pos = m_links->point[k];
        int outPoint, outPos;
        if (!g_roadNet.FindLinkAfter((const CJunction *)path, pos, &outPoint, &outPos))
            outPos = path->curve.m_table->count - 1;
        RunLink(k, this, pos, outPos, 0, a, b, 0);
    }
}

// FUNCTION: 0x001a5880
// Found by tools/permuter.py: the frozen-flag step is an if/else that repeats the whole AdvanceLink call. A
// ternary argument evaluates the branch first and pushes `this` after the join; the original pushes it before.
void CRoadNode::UpdateLinks(bool all, int a, unsigned short b, float c, bool flag)
{
    if (all) {
        for (int i = 0; i < m_links->numLinks; i++) {
            if (g_trafficFrozenFlag) {
                AdvanceLink(this, i, kTrafficFixedStep);
            } else {
                AdvanceLink(this, i, c);
            }
        }
    } else if (m_scripted || !flag) {
        for (int i = 0; i < m_links->numLinks; i++) {
            StepLink(i, a, b, c);
        }
    }
}

// The node's four rings seen from the node base (the game indexes node + link * 20 and adds the field offsets).
struct CLinkRingView
{
    char           m_pad00[0x44];
    unsigned char *data;                // +0x44
    int            count;               // +0x48
    int            capacity;            // +0x4C
    int            head;                // +0x50
    int            tail;                // +0x54
};

// Per-link step of an unscripted node: queues the link's due slots, then pops one queued slot and spawns it.
// esc553: TestEdgeBit 0x1A4150's body as StepLink expands it (the game materialises the bool: setne; test al,al).
static inline bool EdgeBitSet(int side, unsigned short index)
{
    if (g_trafficSystem.m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];        // f38m: TestEdgeBit's matching body (StepLink 124 -> 106)
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    if (bits & mask)
        return true;
    return false;
}

// FUNCTION: 0x001a5910 (NONMATCHING esc553 212 -> 124: key0/key1 and key2/key3 as two `struct { int a, b; }` locals (one 8-byte unit each: the game's slots, no stack-slot rows left; GetTypeInfo's __int64 stored into the first), the path ternaries re-read m_links->path[link] (`cmp [..],0xff` then a second load), TestEdgeBit's body as a bool-returning inline (setne; test al,al), the ring pop takes `slot = data + head` and reads it after the head update, and the count test goes through m_ring[link] (the game reloads count); left: the pos movzx placement / edge add order, the five `weight = 0` arm stores the game keeps per arm (ours hoists one; weight-first order: same), regalloc; tried esc553: `unsigned short pos` (150); esc537: b is `unsigned short` (its only use is the ushort lane sum; needed for the UpdateLinks 0x1A5880 MATCH once UpdateLinks's b became ushort for the game's `xor edx,edx; mov dx` caller push), 210 -> 212; esc427 217 -> 210: the ring push stores data[ring->tail] first and re-reads tail/count after the byte store (the game reloads [ring+0x54]); left: frame 4 bytes smaller, key2/key3 and the cell-pointer slots, the pos/path block's registers; near-miss: frame 4 bytes smaller (orig spills one more local: nodeValue/mask slot), ring push loads tail,data / count,tail in a different order than ours; ring view struct + inline edge-bit test + inline NextTable are right and UpdateLinks 0x1A5880 MATCHES with it; tried: CONV_STACK on args (this goes to stack), NextTable call vs open-coded, ring field order variants)
__declspec(noinline) void CRoadNode::StepLink(int link, int a, unsigned short b, float c)
{
    struct { int a, b; } key;           // esc553: one 8-byte local (GetTypeInfo's unsigned __int64 lands in it)
    unsigned char weight;
    struct { int a, b; } key2;
    key2.a = 0;
    key2.b = 0;
    unsigned char weight2 = 0;
    unsigned char first, last;
    if (m_links->m_pad0C & 2) {
        first = 6;
        last = 7;
    } else {
        first = 0;
        last = 6;
    }
    for (unsigned char g = first; g < last; g++) {
        if (m_times[link][g] > 0.0f) {
            float *cell = (float *)&m_9c[link][g];
            if (c > *cell) {
                CLinkRingView *ring = (CLinkRingView *)((int *)this + link * 5);
                if (ring->count < 2) {
                    *(ring->data + ring->tail) = g;   // esc427: tail re-read after the byte store (the game reloads it)
                    int tail = ring->tail;
                    int count = ring->count;
                    tail++;
                    count++;
                    ring->count = count;
                    ring->tail = tail;
                    if (tail >= ring->capacity)
                        ring->tail = 0;
                    *cell = RandomTime(link, g, c);
                }
            }
        }
    }
    int pos = (unsigned short)((unsigned short)m_links->point[link] + (unsigned short)b);
    CTrafficPath *path = (m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[m_links->path[link]];
    if (pos >= path->curve.m_table->count)
        return;
    if (!(pos == 0 && m_scripted)) {
        if (EdgeBitSet(a, (unsigned short)(path->laneBase + pos)))
            return;
    }
    if (m_ring[link].count <= 0)    // esc553: another access path than ring-> (the game reloads count below)
        return;
    CLinkRingView *ring = (CLinkRingView *)((int *)this + link * 5);
    unsigned char *slot = ring->data + ring->head;
    ring->count--;
    ring->head = (ring->head + 1 >= ring->capacity) ? 0 : ring->head + 1;
    int type = *slot;
    if (m_links->m_pad0C & 2) {
        *(unsigned __int64 *)&key = GetTypeInfo();
        unsigned char f = m_links->m_flags;
        if (f & 1) {
            type = 6;
            weight = 0;
        } else if (f & 2) {
            type = 7;
            weight = 0;
        } else if (f & 4) {
            type = 8;
            weight = 0;
        } else if (f & 8) {
            type = 9;
            weight = 0;
        } else {
            type = (f & 0x10) ? 0xA : 0;
            weight = 0;
        }
    } else {
        CSpawnEntry *e = PickSpawnEntry(type);
        key.a = e->keyA;
        key.b = e->keyB;
        weight = ((CSpawnWeights *)e)->Pick();
    }
    int mask = 0;
    if (type == 4) {
        mask = 11;
        CSpawnEntry *e = PickSpawnEntry(11);
        key2.a = e->keyA;
        key2.b = e->keyB;
        weight2 = ((CSpawnWeights *)e)->Pick();
    }
    float nodeValue = *(float *)m_00[link];
    path = (m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[m_links->path[link]];
    CB3TrafficVehicle *d = g_trafficSystem.SpawnOnLink(type, key.a, key.b, mask, key2.a, key2.b, path, (float)pos, nodeValue,
                                                   *(float *)&m_times[link][type], weight, weight2, 0);
    if (d && !(d->m_174 & 4)) {
        CTrafficCar *route = (CTrafficCar *)d->m_route;
        unsigned char *out = &route->m_47;
        CDistanceTable *t;
        if (m_tables[link]->count <= 0) {
            *out = 0xFF;
            t = 0;
        } else {
            *out = m_cursor[link];
            m_cursor[link]++;
            m_cursor[link] = m_cursor[link] % m_tables[link]->count;
            if (m_tables[link] == 0)
                *out = 0xFF;
            t = m_tables[link];
        }
        ((CTrafficCar *)d->m_route)->m_38 = (int)t;
    }
}

// ---------------------------------------------------------------------------------------------
// p84_world

#include "physics/corona.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

extern SFxGlowOwner g_fxGlowOwner;                      // 0x005A9A00 (the corona effects object)

// FUNCTION: 0x001a4490
int FindDriverInBatch(const float *pos, CDriverBatch *batch)
{
    int i = 0;
    if (batch->count > 0) {
        float x = pos[0];
        float z = pos[2];
        do {
            const CMatrix3 *m = &batch->matrices[i];
            CVec4 r;
            r.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(m->row[0].v, _mm_load1_ps(&x)),
                                        _mm_mul_ps(m->row[1].v, _mm_load1_ps(&z))), m->row[2].v);
            if (!(r.x < 0.0f) && !(r.y < 0.0f) && !(r.z < 0.0f) && !(r.w < 0.0f))
                return batch->ids[i];
            i++;
        } while (i < batch->count);
    }
    return -1;
}

// f38m, Streak 0x1A55D0 (25 holds): CONV_STACK on origin / vel / racer in all 7 combinations, each with both add
// orders: 25-35 (only vel alone keeps 25). The origin load is hoisted in front of the t store with or without the
// pin. FxGlowStreak's parameter order (include/physics/corona.h) is the untested lead for the call set-up, after
// the StepLaneSpan / NextTable result (docs/research/batches/f38m.md).
// f38o: that lead is closed. The call set-up already has the game's instruction order (size, vel, &pos, owner
// pushed, then b in ECX and a in EAX = the declaration right to left); only the scratch registers differ (game vel
// ECX / size EAX / &pos EDX), which follows from the first half: the game loads `racer` into EDX before the multiply
// while pt is still live in EAX. Also 25-55: pos-first add 29, origin / racer->pos pointer locals 29, the vector
// locals declared first 29, the size expression in the argument list 32, pos computed before up 55.
extern char g_corona[];  // 0x005A9A00
// FUNCTION: 0x001a55d0 (NONMATCHING 25; f39c (11 more forms, none kept): the one root is that ours loads `origin` ([ebp+8]) into EDX right after the model load, before t is stored, where the game loads it into ECX after pt is formed and racer right after the load1 of t; every other register follows. Insensitive to: pointer locals for origin / racer, pt->pos first (29), operator* for up (29), a size local (29), named pointers to pt->pos / racer->pos (29), the whole body or its pos / diff part in a local forceinline helper with the arguments in either order (24, the same rows with pt->pos first; not kept: a helper only for one row); same instructions;GPR homes differ: the game loads pt->pos into XMM0 and origin into XMM1, ours the reverse after the add-operand swap, and the game sets up the call with vel=ECX/t=EAX; tried: t reuse for size, Vec4Add/Sub helpers, operator*, pos-first order, separate size local, add(origin,pt->pos) = best; suspect: stack-arg load scheduling, possibly the harness caller; esc217 also tried CVec4::operator*(-1.0f) for up (29 with add(pos,origin), 25 with add(origin,pos)), no pt local (45), pt before t (29); best score 25; f7b: every pos-first form scores the same 29 (copy then `+=` / `-=`, `.v` copies, reference locals for *origin and racer->pos, __m128 locals, one helper for pos and diff): the game creates its scratch values in the order &t (EDX), origin (ECX), racer (EDX) and loads both parameters before the multiply, ours origin first)
// f39f (25 holds, 8 more forms): `model->points[i].up` in the product with pt declared after up 45-46, the pos
// sum before up 50-55, diff before up 52, __m128 copies or pointers of origin / racer taken where the game loads
// the two parameters 29-41.
// f42a (25 holds): the game's add is pos-first (`movaps xmm0,[pt]; movaps xmm1,[origin]; addps xmm0,xmm1`), but
// every pos-first form still scores 29: _mm_add_ps(pt->pos.v, origin->v), a `.v` copy then add, `pos += *origin`,
// an `__m128 o = origin->v` local, the add nested in the sub's argument (build/agent_f42a/gen_1a55d0.py).
void CGlowModelRef::Streak(int i, const CVec4 *origin, const CVec4 *vel, const CTrafficRacer *racer)
{
    float t = (-1.0f);
    const CGlowPoint *pt = &model->points[i];
    CVec4 up;
    up.v = _mm_mul_ps(pt->up.v, _mm_load1_ps(&t));
    CVec4 pos;
    pos.v = _mm_add_ps(origin->v, pt->pos.v);
    CVec4 diff;
    diff.v = _mm_sub_ps(pos.v, racer->pos.v);
    t = diff.NormaliseLength() * 0.004f + 1.5f;
    FxGlowStreak(&diff, &up, (struct SFxGlowOwner *)g_corona, (const RwV3d *)&pos, vel, t);
}

// The per-lane tables a car's m_38 points to (p246_world): limits indexed by the car's m_47.
struct CLaneLimits
{
    float *limit;                       // +0x00 gap limit
    float *behind;                      // +0x04 limit toward the car behind
    float *ahead;                       // +0x08 limit toward the car ahead
    float  tolerance;                   // +0x0C
};

static __forceinline float UnitSignOf(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}

// FUNCTION: 0x001a0b70 (NONMATCHING 23; f29a (23 holds, 29 more forms, specs build/agent_f29a/tm1.py..tm4.py, docs/research/batches/f29a.md; the w41 whole-program link also scores 23): reading of the rows: VC hoists the load of the Abs result as early as its register is free; the game's sits in XMM2 right after the fstp because d2 is still live in XMM0, ours waits for XMM0 (after the sign's first store), and the game then loads the sign into XMM0 and multiplies sign * difference without destroying XMM2, as VC does for a register VARIABLE (block 1's `over`) but never for an expression temporary. Same code (23): the difference kept in `result`, `lim2`, `param` or a function-wide `over` shared with block 1 (one statement or `= Abs(d2); -= m2`), `(a2 -= m2)` inside the product, `(Abs(d2) - m2) * UnitSignOf(d2) * 0.15f`, `0.15f * (..)`, a by-value `SignedF(sign, v)` helper, a `LaneSteer(d, m)` helper with an `over` local, the same helper with a constant dead-zone flag shared by both blocks, a pointer-cast sign that writes its parameter in one statement. Other: `(Abs(d2) - m2) * (UnitSignOf(d2) * 0.15f)` 20 but the wrong product (the constant times the sign first: not kept), `result = (..) * 0.15f; result *= sign` 31, `d2 = sign * (..)` 40, a pointer-cast sign with a `u` local 52-56, a named sign local 52, an inline-asm sign helper (mov eax / and / or) 195-220 (EAX is saved around it; the game's sign is plain C). f18b (23 holds, 16 more forms of the last product, specs build/agent_f18b/tm1.py / tm2.py): VC always computes `Abs(d2) - m2` into a fresh register and multiplies by the sign from memory (`subss xmm0,xmm1; mulss xmm0,[sign]`); the game has the difference in a register VARIABLE (XMM2, loaded while d2 is still in XMM0), loads the sign into XMM0 and multiplies sign * difference, exactly the shape of the first block, where `over` is a two-use variable. Same code (23): `a2 -= m2` as its own statement, `0.15f * (sign * a2)`, a `const float &` sign helper, a `SignedOver(d, over)` helper, `m2 = Abs(d2) - m2`. Worse: `ad` + named sign local 52 (the sign gets a second slot, frame +4), sign helpers that write through `*(unsigned *)&x` 52, `sign * 0.15f * (Abs(d2) - m2)` or a helper taking (d, m) 40 (sign body before the fabs), `d2 = UnitSignOf(d2)` 52, an in-place `ToUnitSign(d2)` by reference 38 (d2 homed in memory), `result = sign; result *= a2; result *= 0.15f` 79. What keeps a single-use difference a variable in the game is open. f16b 29 -> 23:the neighbour loop reads `((CLaneLimits *) car->m_38)->behind[car->m_47]` / `->ahead[..]` in each arm with no `t` / `idx` locals: VC hoists the two common loads itself, m_38 into ECX and m_47 into EAX as the game ((1) below is done; a `t` local alone or an `idx` local alone: 29). Left: only (2), the last product. f16b tried for it without change (same code): `float ad = Abs(d2); result = UnitSignOf(d2) * (ad - m2) * 0.15f`, `(ad - m2) * UnitSignOf(d2) * 0.15f`, the product then `result *= 0.15f` as two statements, `ad -= m2`, function-scope `over` and `m` shared with the first block; a named `sign` local 52-58. The first block's product matches because `over` is already in XMM2 for its compare. Older notes: near-miss, structure/branches/callees/x87 helpers right:orig keeps the 0.0f constant in XMM6 (hoisted) and spills result at S+8 with the Abs temp at S+4, ours result at S+4/Abs temp S+8 and zero reloaded from XMM0/memory; tried: own = *limit local, count/result declaration order, result=0 in both else arms; esc310: datacheck says the game reads 0.44704/0.12/0.15 from const objects outside the float pool (0x3A5958, 0x3A5A44, 0x384A80), but opaque nogl externs score 55-64 against the literals' 29, so keep the literals; f5b (29, no change): what is left today is (1) the neighbour loop's hoisted loads, game t = m_38 in ECX then idx = m_47 in EAX, ours EAX / ECX (`idx` declared before `t` gives the registers but loads idx first: 48 together with (2)'s one-expression form), (2) the last product: the game loads Abs(d2) into XMM2 right after the fstp, builds the sign, then `subss xmm2,m2; mulss sign,xmm2`; ours loads it after the sign's first store and multiplies by the sign from memory. `UnitSignOf(d2) * a2 * 0.15f` = same code (29), `UnitSignOf(d2) * (Abs(d2) - m2) * 0.15f` evaluates the sign first (48), an `ad` local 29, a named `sign` local 58)
// Steering offset toward the closest slower car on this car's lane (and, unless one was found on the lane itself,
// on its two neighbouring lanes), averaged over the cars found and clamped to +-12% of the car's m_00.
float TrafficCarLaneOffset(CTrafficCar *car)
{
    CTrafficPath *path = GetTrafficPath(car->path);
    CLaneLimits *lim = (CLaneLimits *) car->m_38;
    float *limit = &lim->limit[car->m_47];
    if (0.0f > *limit) {
        return 0.0f;
    }
    int count = 0;
    float result = 0.0f;
    unsigned char done = false;
    CTraffic traffic;
    CTrafficCar *n = traffic.NearestNeighbour(path, car);
    if (n) {
        float dist = path->curve.DistanceBetween(n->pathParam, car->pathParam);
        float own = *limit;
        if (own > Abs(dist)) {
            float va = Abs(car->m_2C - car->m_00 * 0.447039992f);
            if (va > Abs(n->m_2C - n->m_00 * 0.447039992f)) {
                count = 1;
                float m;
                CLaneLimits *nl = (CLaneLimits *) n->m_38;
                if (!nl || (0xFF == n->m_47)) {
                    m = own;
                } else {
                    m = (nl->limit[n->m_47] + own) * 0.5f;
                }
                float over = Abs(dist) - m;
                if (Abs(over) > m * 0.119999997f) {
                    result = UnitSignOf(dist) * over * 0.150000006f;
                    done = true;
                } else {
                    result = 0.0f;
                }
            } else {
                result = 0.0f;
            }
        }
    }
    if (car->m_flags & 1) {
        int i = (int) car->pathParam;
        const char *row = (const char *) path->curve.m_table->m_08 + i * 18;
        car->m_42 = row[0xE];
        car->m_43 = row[0xF];
        car->m_3C = *(const unsigned short *)(row + 4);
        car->m_3E = *(const unsigned short *)(row + 6);
    }
    if (!done) {
        {
            int k = 0;
            while (k < 2) {
                float lim2;
                int other;
                unsigned char lane;
                if (k == 0) {
                    lim2 = ((CLaneLimits *) car->m_38)->behind[car->m_47];
                    other = car->m_3C;
                    lane = car->m_42;
                } else {
                    lim2 = ((CLaneLimits *) car->m_38)->ahead[car->m_47];
                    other = car->m_3E;
                    lane = car->m_43;
                }
                CTrafficPath *p2 = GetTrafficPath(lane);
                if (lim2 >= 0.0f) {
                    if (p2) {
                        if (other != 0xFFFF) {
                            float param = car->pathParam - Floor(car->pathParam) + other;
                            CTrafficCar *n2 = p2->CarNear(param);
                            if (n2) {
                                float d2 = path->curve.DistanceBetween(n2->pathParam, param);
                                if (((CLaneLimits *) car->m_38)->tolerance > Abs(d2)) {
                                    count++;
                                    float m2;
                                    CLaneLimits *nl = (CLaneLimits *) n2->m_38;
                                    if (nl && (0xFF != n2->m_47)) {
                                        if (!k) {
                                            m2 = ((nl->ahead)[n2->m_47] + lim2) * 0.5f;
                                        } else {
                                            m2 = ((nl->behind)[n2->m_47] + lim2) * 0.5f;
                                        }
                                    } else {
                                        m2 = lim2;
                                    }
                                    float a2 = Abs(d2) - m2;
                                    result = a2 * 0.150000006f * UnitSignOf(d2);
                                }
                            }
                        }
                    }
                }
                k++;
            }
        }
    }
    if (count == 0) {
        return 0.0f;
    }
    float hi = car->m_00 * 0.119999997f;
    float lo = 0.0f - hi;
    return ClampF(result / count, lo, hi);
}

// FUNCTION: 0x001a0f50
extern inline __declspec(noinline) float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other)
{
    CVec4 d;
    d.v = _mm_sub_ps(g_trafficFrames[self->m_49].m.row[3].v, g_trafficFrames[other->m_49].m.row[3].v);
    float gap = self->m_0C - other->m_08 + d.Length();
    if (gap < 0.0f)
        gap = 0.0f;
    unsigned char type = self->m_4D;
    if (type == 3 || type == 5)
        gap -= 1.5f;
    else if (type == 4)
        gap -= 3.5f;
    return gap;
}

// FUNCTION: 0x001a33b0
bool CB3TrafficSystem::StepLaneChoice(int value, int idx)
{
    struct SSeg { int m_00, lo, hi, m_0C, m_10, m_14; };
    struct SSegData { char m_pad[0xA4]; SSeg *segs; int numSegs; };
    unsigned char &cur = ((unsigned char *)this)[0x363A7 + idx];
    SSegData *d = (SSegData *)m_data;
    unsigned char b = cur;
    SSeg *s = &d->segs[b];
    if (b == d->numSegs - 1 && value == 0) {
        cur = 0;
        return true;
    }
    if (b == 0 && value == d->segs[d->numSegs - 1].hi) {
        cur = (unsigned char)(d->numSegs - 1);
        return true;
    }
    if (value > s->hi) {
        cur = b + 1;
        return true;
    }
    if (value < s->lo) {
        cur = b - 1;
        return true;
    }
    return false;
}

// FUNCTION: 0x0019f3b0 ?SettleOnLane@CTrafficCar@@QAE_NXZ
// f39b 34 -> MATCH: Place 0x1A03F0 takes `mode` as its LAST parameter (path, param, offset, mode) and the mode
// byte is passed directly at both sites: evaluated first (right to left), it holds EAX while m_34 / pathParam load
// into ECX / EDX before the pushes, and at the occ site its load stays below the path select. History:
// (NONMATCHING near-miss, best 34: esc332 wrote the found loop's test `lane[..] != occ->m_49` (the game's cmp cl,dl has the lane byte as the left operand and loads lane from its stack copy first: 43 -> 34); left: the occ->Place set-up hoists the mode load above the path select (game loads it right before the pushes; mode passed directly in the call, a route pointer local, a path local: 55; the else-site form makes no difference) and the else-site Place pushes m_34/pathParam from eax/ecx instead of ecx/edx; esc258 declared i before lane (48 -> 43, now g_laneCars ESI / i EDI as the game); left: the occ->Place set-up loads mode before the path select (game after; passing occ->mode directly or a path local first: 48) and the last loop folds [esp+0x14]; older note: CTrafficRoute::Clear (0x1A0600) is this=EAX in the game but ECX in our build, so both Clear sites differ; the regalloc diff is in the lane loops (game: g_laneCars in ESI, i in EDI; ours swapped); g_laneCars index order (lane+laneBase)[i] kept; tried: lane local vs global, i declared first vs lane first (both 64), dec-before-store, do-while ancestor walk, row local, (laneBase+lane)[i], lane[i+laneBase] (all 64: the add order is canonicalised), CTrafficRoute local for Clear/Place (no change); suspect: the callee Clear's convention (fix 0x1A0600 first); best score 64)
// f9a (34 holds): the game loads m_34, pathParam and mode into registers before the first push at both Place sites
// (ECX/EDX/EAX at the else site), ours interleaves loads and pushes. Tried: a __forceinline PlaceCar(car, path,
// param, m34) helper that reads car->mode itself at both sites 55 (else site only: 34, same code), one taking only
// the path 55, float locals for m_34/pathParam at the else site in either order 34 (same code), at the occ site 55,
// mode passed directly 55.
bool CTrafficCar::SettleOnLane()
{
    int i = pathParam;
    unsigned char *lane = g_laneCars;
    CTrafficPath *p = GetTrafficPath(path);
    int count = p->curve.m_table->count;
    if (i >= count) {
        i = count - 1;
    }
    unsigned char c = lane[i + p->laneBase];
    if (c == m_49) {
        return true;
    }
    if (TRAFFICCAR_NONE == c) {
        for (; i >= 0; i--) {
            if (lane[i + p->laneBase] != TRAFFICCAR_NONE) {
                break;
            }
            lane[i + p->laneBase] = m_49;
        }
        return true;
    }
    CTrafficCar *occ = &g_trafficCars[c];
    bool found = false;
    unsigned char k = m_49;
    if (k != TRAFFICCAR_NONE) {
        do {
            CTrafficCar *x = &g_trafficCars[k];
            if (k == c) {
                found = true;
            }
            k = x->behind;
        } while (TRAFFICCAR_NONE != k);
    }
    if (found) {
        if (pathParam > occ->pathParam) {
            float speed = occ->m_2C;
            ((CTrafficRoute *) occ)->Clear();
            SettleOnLane();
            ((CTrafficRoute *) occ)->Place(GetTrafficPath(occ->path), occ->pathParam, occ->m_34, occ->mode);
            occ->m_2C = speed;
            return true;
        }
        for (; i >= 0; --i) {
            if (lane[i + p->laneBase] != occ->m_49) {
                break;
            }
            lane[i + p->laneBase] = m_49;
        }
    } else if (pathParam < occ->pathParam) {
        float speed = m_2C;
        ((CTrafficRoute *) this)->Clear();
        ((CTrafficRoute *) this)->Place(p, pathParam, m_34, mode);
        m_2C = speed;
    }
    return true;
}

// ---- p305_worl: per-car speed controller (0x19F560) ----
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
CSlotCar *__stdcall Func_111750(CRacer *racer, CCarMgr *mgr, CRacer *other, int zero);   // 0x111750 (gamemodes/modes007.h)

namespace {
struct SCarBodyView { char m_pad0[0xE88]; float halfLength; };                              // body +0xE88
struct SFlowCarView { char m_pad0[0x1390]; CVec4 pos; SCarBodyView *body; };                    // racer +0x1390 / +0x13A0
struct SRacerView   { char m_pad0[0x40]; CVec4 pos; SCarBodyView *body; char m_pad54[0x18FA - 0x54]; unsigned char active; };
}

// FUNCTION: 0x0019f560 (NONMATCHING w49y: wrapping BOTH Func_111750 calls in `static __forceinline void BrakeForRacer(CRacer *, CB3TrafficVehicle *)` (esc568) gives the stand-in the game's convention (racer=EBX, mgr=ESI, ret 8; one wrapped site alone changes nothing), but the score goes 505 -> 599: c then coalesces with the precoloured EBX (game: c in ESI + `mov ebx,esi`, drv kept in EBX through the loop, i and fr in stack slots, frame 0x58 vs 0x48). `inline __declspec(noinline) float LengthOf(const CVec4 &)` on the racer loop's d.Length() (the game calls 0x13C10 out of line there, expands it in the flow loop) takes the wrapped form 599 -> 531 (557 insns, game 531) but is still 26 worse than this 505 (LengthOf alone on the direct calls: 518); tsweep -inlT 40..64: only T40 moves it (521) and loses 3 MATCHes. Reverted to the direct calls; variants in build/agent_w49y/tm_wrap_lenof.cpp. esc435: 0.153846160f (2/13, pool 0x3B1E38; was the rounded 0.153846f) and `mps = m_00 * 0.44704f` named before the * 0.55 / * 1.45 (ours folded the two constants into one): 524 -> 510; instruction stream, branches and constants follow the original, but registers differ: game keeps this=EDI, driver=EBX, loop car=ESI and the frame pointer in a stack slot reloaded at each use (mine this=EBX, frame=ESI, driver spilled), has a 0x58 frame (two CVec4 temporaries) vs mine 0x48, and inlines CVec4::Length only in the flow-car loop and the behind-car block (out of line 0x13C10 in the racer loop and the owner block) while inlining Dot(forward) in both loops; tried: plain, volatile frame pointer (stack layout closer, registers still differ), fixed racer view offset)
void CTrafficCar::UpdateSpeed(int numFlow, bool skipA, bool skipB)
{
    if (mode == 0)
        return;
    CB3TrafficVehicle *drv = &g_trafficDrivers[m_4A];
    if ((drv->m_174 & 4) && drv->m_type != 8) {
        m_18 = m_00 * 0.44704f - m_2C;
        m_2C = m_18 + m_2C;
        m_2C = MaxF(m_2C, 0.0f);
        return;
    }
    CTrafficFrame *fr = &g_trafficFrames[m_49];
    if (mode != 2 && mode != 6 && mode != 7) {
        mode = 1;
        stopDistance = -1.0f;
    }
    float reach, latLimit;
    if (g_trafficNoBlink) {
        reach = 30.0f;
        latLimit = 4.0f;
    } else {
        reach = 35.0f;
        latLimit = 10.0f;
    }
    if (!(drv->m_174 & 6)) {
        for (int i = 0; i < numFlow; i++) {
            SFlowCarView *c = (SFlowCarView *)g_flowCars[i];
            CVec4 d;
            d.v = _mm_sub_ps(c->pos.v, fr->m.row[3].v);
            float dist = d.Length();
            float along = d.Dot(fr->m.row[2]);
            if (dist < reach && along > 0.0f) {
                float gap = dist - (c->body->halfLength + m_08 + 2.0f);
                gap = MaxF(gap, 0.0f);
                if (m_2C > gap * 0.5f && (mode == 1 || stopDistance < 0.5f)) {
                    if (!skipA && !skipB) {
                        mode = 4;
                        m_1C = TrafficCarJitter(this);
                    }
                    float lat = d.Dot(fr->m.row[0]);
                    if (-latLimit < lat && lat < latLimit && Abs(d.y) < 2.0f && m_2C > 10.0f) {
                        Func_111750((CRacer *)c, &g_carMgr, (CRacer *)drv, 1);
                        break;
                    }
                }
            }
        }
        if (!(drv->m_174 & 2)) {
            int n = g_raceState.numRacers;
            for (int i = 0; i < n; i++) {
                SRacerView *r = (SRacerView *)g_raceState.racers[i];
                if (r && r->active) {
                    CVec4 d;
                    d.v = _mm_sub_ps(r->pos.v, fr->m.row[3].v);
                    float dist = d.Length();
                    float along = d.Dot(fr->m.row[2]);
                    if (dist < reach && along > 0.0f) {
                        float gap = dist - (r->body->halfLength + m_08 + 2.0f);
                        gap = MaxF(gap, 0.0f);
                        if (m_2C > gap * 0.5f && (mode == 1 || stopDistance < 0.5f)) {
                            if (!skipA && !skipB) {
                                mode = 4;
                                m_1C = TrafficCarJitter(this);
                            }
                            float lat = d.Dot(fr->m.row[0]);
                            if (-latLimit < lat && lat < latLimit && Abs(d.y) < 2.0f && m_2C > 10.0f) {
                                Func_111750((CRacer *)g_slotCars[i].car, &g_carMgr, (CRacer *)drv, 1);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    if (behind != TRAFFICCAR_NONE && !(drv->m_174 & 4)) {
        CTrafficCar *b = &g_trafficCars[behind];
        CVec4 d;
        d.v = _mm_sub_ps(g_trafficFrames[b->m_49].m.row[3].v, fr->m.row[3].v);
        float gap = b->m_0C - m_08 + d.Length() - 2.5f;
        m_04 = gap;
        gap = MaxF(gap, 0.0f);
        m_04 = gap;
        if (gap < m_14) {
            float want = MaxF(MaxF(gap / m_14 * b->m_2C, gap * 0.8f), 0.0f);
            if (m_2C > want && (stopDistance < 0.0f || m_04 < stopDistance)) {
                stopDistance = m_04;
                mode = 3;
                m_18 = (want - m_2C) * 0.153846160f;
            }
        }
    }
    if (m_owner != TRAFFICCAR_NONE && !(drv->m_174 & 4)) {
        drv = &g_trafficDrivers[m_owner];
        if (g_trafficFrozen) {
            if (!drv->m_route || TrafficCarGap((const CTrafficCar *)drv->m_route, this) > 15.0f)
                m_owner = TRAFFICCAR_NONE;
        } else {
            if (((unsigned char *)drv)[0x5E] != path) {
                CVec4 d;
                d.v = _mm_sub_ps(((CVec4 *)((char *)drv + 0x30))->v, fr->m.row[3].v);
                float lat = d.Dot(fr->m.row[0]);
                if (lat < -3.5f || lat > 3.5f)
                    m_owner = TRAFFICCAR_NONE;
            }
            if (drv->m_17a & 1)
                m_owner = 0;
        }
    }
    if (m_owner != TRAFFICCAR_NONE && !(drv->m_174 & 4)) {
        float gap;
        if (g_trafficFrozen) {
            gap = TrafficCarGap((const CTrafficCar *)drv->m_route, this);
        } else {
            CVec4 d;
            d.v = _mm_sub_ps(((CVec4 *)((char *)drv + 0x30))->v, fr->m.row[3].v);
            gap = d.Length() - 2.5f;
        }
        gap = MaxF(gap, 0.0f);
        if (gap < m_14) {
            float want = MaxF(MaxF(gap / m_14 * drv->m_speed, gap * 0.8f), 0.0f);
            if (m_2C > want && (stopDistance < 0.0f || stopDistance > gap)) {
                stopDistance = gap;
                mode = 5;
                m_18 = (want - m_2C) * 0.153846160f;
            }
        }
    }
    switch (mode) {
    case 2:
        m_18 = stopDistance * 0.8f - m_2C;
        m_18 = MinF(m_18, 0.0f);
        break;
    case 3:
    case 5:
        break;
    case 4:
        m_18 = m_1C;
        break;
    case 6: {
        float mps = m_00 * 0.44704f;
        m_18 = (mps * 0.55f - m_2C) * 0.153846160f;
        break;
    }
    case 7: {
        float mps = m_00 * 0.44704f;
        float f = mps * 1.45f - m_2C;
        if (!(m_flags & CARFLAG_PENDING_LINK))
            m_18 = f * 0.153846160f;
        else
            m_18 = f * 0.285714298f;   // 2/7: game 0x3B1E30 (esc308)
        break;
    }
    default:
        m_18 = m_00 * 0.44704f - m_2C;
        if (!g_trafficFrozen && m_47 != 0xFF && m_38 != 0)
            m_18 = TrafficCarLaneOffset(this) + m_18;
        m_18 = ClampF(m_18, -0.1f, 0.08f);
        break;
    }
    m_2C = m_18 + m_2C;
    m_2C = MaxF(m_2C, 0.0f);
}

// FUNCTION: 0x0019fec0
float TrafficCarJitter(const CTrafficCar *car)
{
    if (car->m_1C < -0.1f || car->m_1C > g_k3A69C4)
        return car->m_1C;
    unsigned u = g_trafficRandom.Int();
    float r = (float)u * g_breakerRandScale * 5.0f - 2.0f;
    return ClampF(r, -0.15f, 0.12f);
}

// FUNCTION: 0x001a1000 ?CarCheckLane@@YG_NPAUCTrafficCar@@HPAE1PBUCLaneEntry@@@Z
// f39c 28 -> MATCH, three parts: (1) one `p` reused for the three percentages (XMM0) and a running `sum` that
// starts at 0.0f and takes the first with `sum += p` (the game's `movaps xmm2,xmm0` before the branch; a plain
// copy `sum = p` gives 12: the copy gets XMM1 ahead of the 0.01 constant and the second sum destroys it);
// (2) the speed written through a pointer local declared AFTER the first percentage, as `*speed = *speed * p` in
// the first two arms (a register load of m_24 times p; `car->m_24 = car->m_24 * p` folds the load: 29, and the
// pointer declared before p: 28); (3) the last arm as `p * *speed` (the folded `mulss xmm0,[ecx+0x24]`).
// Older forms (28-33): three p0/p1/p2 variables, `*=`, a speed local, CSE'd expressions without variables (33),
// a `float pct` local, helpers, a loop over the columns (133).
// The caller 0x1A0B00 passes p4c = &car->m_4c and p48 = &car->m_48 (EBX/EDI, car in ECX).
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry)
{
    float r = (float)g_trafficRandom.Int() * g_breakerRandScale;
    const int *tbl = *(const int **)entry;
    float sum = 0.0f;
    float p = (float)tbl[v - 1] * 0.01f;
    sum += p;
    float *speed = &car->m_24;
    if (r < sum) {
        *speed = *speed * p;
        *p48 = 0;
        return false;
    }
    p = (float)tbl[v + 5] * 0.01f;
    if (r < p + sum) {
        *speed = *speed * p;
        *p48 = 1;
        *p4c = 1;
        return true;
    }
    p = (float)tbl[v + 11] * 0.01f;
    *speed = p * *speed;
    *p48 = 1;
    *p4c = 0;
    return true;
}

// Points a link ring at its 2-byte buffer (ResetAll expands it for the four rings of every node).
static __forceinline void InitLinkRing(CLinkRing *r, unsigned char *buf)
{
    r->data = buf;
    r->capacity = 2;
}

// FUNCTION: 0x001a10e0 (matched: a 255-node memset, the rings set through InitLinkRing in a k loop (the game's
// node+0x60 base and data/data/cap/cap order), and the tail scalars stored through the weights pointer)
// Clears the traffic world (called once from CB3World::Construct, 0x1A9CF9): drivers, lane records, road nodes with
// their four 2-byte slot rings, the lane key tables and the lane-choice weights.
// Clears the whole traffic system: drivers, cars, road nodes (with their link rings), the 12
// key/value slots and the lane weight tables, back to their start-of-level state.
void CB3TrafficSystem::ResetAll()
{
    memset(m_drivers, 0, sizeof(m_drivers));
    for (int driver = 0; 254 > driver; driver += 1) {
        ((CB3TrafficVehicle *) m_drivers[driver])->Reset();
    }
    memset(m_cars, 0, sizeof(m_cars));
    for (int car = 0; car < 254; ++car) {
        ResetCarFields((CTrafficCar *) m_cars[car]);
    }
    memset((char *) this + 4, 0, 255 * sizeof(CRoadNode));
    for (int nodeIndex = 0; nodeIndex < 255; nodeIndex++) {
        CRoadNode *node = &((CRoadNode *)((char *) this + 4))[nodeIndex];
        memset(node->m_pad94, 0, 8);
        for (int link = 0; link < 4; link++)
            InitLinkRing(&node->m_ring[link], &node->m_pad94[link * 2]);
    }
    int *values = (int *)((char *) this + 0x343F0);
    int *keys = (int *)((char *) this + 0x34390);
    for (int slot = 0; 12 > slot; slot++) {
        keys[0] = 0;
        keys[1] = 0;
        *values = 0;
        keys += 2;
        values++;
    }
    ((unsigned char *) this)[0x34450] = 0;
    *(int *)((char *) this + 0x374F8) = 1;
    *(int *)((char *) this + 0x374FC) = 1;
    float *weights = (float *)((char *) this + 0x37408);
    weights[24] = 0.225f;
    weights[25] = 0.925f;
    ((int *) weights)[-2] = 0;
    ((int *) weights)[-1] = 0;
    for (int lane = 0; lane < 8; lane++) {
        weights[lane] = 0.1f;
        weights[8 + lane] = 0.35f;
        weights[16 + lane] = 0.7f;
    }
}

// ---------------------------------------------------------------------------------------------
// p136_world

static __forceinline CTrafficPath *LinkPath(int index)
{
    return (index == 0xFF) ? 0 : &g_trafficPaths[index];
}

// FUNCTION: 0x001a2770
// esc90: an `entries` local per iteration drops the dead `add eax,ebx`; `numFixed > 0` gives the game's `jbe`.
// esc185: SetLaneByKey takes the key BY VALUE (SLaneKey {lo,hi}, g_laneKeys' real type): the by-value copy gives the
// game's SIB order [entries+offset] (int pair arguments gave [offset+entries] in every form tried, best score 2).
void CB3TrafficSystem::SetLanesFromData()
{
#define DATA ((CTrafficDataEx *)m_data)
    int slot = 0;
    for (; slot < ((signed char *)this)[0x34450] - DATA->numFixed; slot++) {
        CSpawnEntry *e = DATA->tables[0].entries;
        SetLaneByKey(*(SLaneKey *)&e[slot].keyA, slot);
    }
    if (DATA->numFixed > 0) {
        if (DATA->fixedMask & 1) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[0], slot);
            slot++;
        }
        if (DATA->fixedMask & 2) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[1], slot);
            slot++;
        }
        if (DATA->fixedMask & 4) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[2], slot);
            slot++;
        }
        if (DATA->fixedMask & 8) {
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[3], slot);
            slot++;
        }
        if (DATA->fixedMask & 0x10)
            SetLaneByKey(*(SLaneKey *)DATA->fixedKeys[4], slot);
    }
#undef DATA
}

// FUNCTION: 0x001a5790
// (esc45: the cell pointer is a local of the onlyDue arm only; one `cell` for all three arms is a fifth value
// live across RandomTime, which sent `this` to the stack (ret 0xC) and with it the conventions of
// CRoadNode::Init 0x1A5680 and CB3TrafficSystem::UpdateLoad 0x1A13F0.)
void CRoadNode::RefreshTimes(float t, bool onlyDue)
{
    if (m_scripted || !g_trafficFrozen) {
        for (int g = 0; g < m_links->numLinks; g++) {
            for (int slot = 1; slot < 7; slot++) {
                if (m_times[g][slot] > 0.0f) {
                    if (slot < 6) {
                        if (onlyDue) {
                            float *cell = &((float *)this)[0x27 + g * 7 + slot];
                            if (t >= *cell)
                                *cell = RandomTime(g, slot, t);
                        } else {
                            ((float *)this)[0x27 + g * 7 + slot] = RandomTime(g, slot, t);
                        }
                    } else {
                        ((float *)this)[0x27 + g * 7 + slot] = t;
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x001a5c70
void __stdcall AdvanceLink(CRoadNode *node, int link, float t)
{
    CLinkSchedule *sch = (CLinkSchedule *)node->m_30[link];
    if (sch && node->m_110[link] < sch->numReady) {
        CLinkEvent *ev = &sch->events[node->m_110[link]];
        if (ev->time <= t) {
            int mask = (ev->type != 4) - 1 & 0xB;
            float nodeValue = *(float *)node->m_00[link];
            int index = node->m_links->path[link];
            float p = LinkPath(index)->curve.ParamAt(sch->t);
            g_trafficSystem.SpawnOnLink(ev->type, ev->key[0], ev->key[1], mask, ev->m_08, ev->m_0C, LinkPath(index), p,
                                       nodeValue, node->m_times[link][ev->type], ev->arg[0], ev->arg[1], ev->arg[2]);
            node->m_110[link]++;
        }
    }
}

// FUNCTION: 0x001a6a30 (NONMATCHING 6; f39c: the harness now links ParamAt 0x19E160's real read-only body (RunLink 0x1A6070 48 -> 17), and with it the old `((type != 4) - 1) & 0xB` mask expression is forwarded past the call (73: the game computes the mask before the pushes and keeps it in a slot), so the mask is an if/else on the second access path `sch->events[i].type` (6 again, the same events/off tie); with the real callee: ternary on ev->type 91, on c0 96, if/else on ev->type 97, on c0 40 (`cmp edi,4`, sch/i homes swapped), `mask = 0; if (..) mask = 11` 139, mask declared outside the loop 73; esc658 (all 6, identical code):`ev = sch->events; ev += i;`, `ev = ev + i`, the same through a `char *e` with `e += i * 32` / `i * sizeof(CLinkEvent)`, a `CLinkEvent *events = sch->events` local inside the loop, `sch->events - (-i)`, an `idx` copy of i: whichever way the sum is written the off IV is the add's destination (ESI) and events the EDX temp; the game keeps the off IV in EDX at both its reloads (here and at the loop bottom) and adds it into the events load. esc565 7 -> 6: a CRoadNode member with this on the stack (was a free (node, link) function) gives the m_110 store's `[eax+ecx+0x110]`; left only `mov edx,[off]; mov esi,[events]; add esi,edx` (ours loads events into EDX, off into ESI): `(char *)events + off` / `off + ..` / `i * 32` / `i << 5` / int-address forms, an explicit off IV, `CLinkEvent &`, unsigned i, `&& this` (31), a 600 s permuter: all 6, a canonical operand order no source form moves. Older: esc505 101 -> 7: the mask reads the type through a SECOND access path (`sch->events[i].type`, so VC does not CSE it with c0's load: the game's `cmp byte [esi+0x18],4` + `movzx edi,byte [esi+0x18]`), c0 = ev->type first, and the ParamAt stand-in clobbers EAX like the game's body; left: `events + off` operand order in the add (game edx=off, esi=events) and `[eax+ecx+0x110]` vs ours `[ecx+eax+0x110]`; tried esc505: `sch->events + i`, swapped access paths, mask statement first, for loop, a `done` pointer and a raw-address store for m_110 (all 7); esc515: `(link + node->m_110)[0]`, `link[node->m_110]`, an explicit byte-offset induction variable, a for loop, `i[sch->events]`: identical code, a compiler tie)
// f3a (8 forms, none kept): the function is very sensitive to how the type is read. No c0 local (`ev->type` at
// each use, mask as a ternary or the expression) 124, mask before c0 97, an `unsigned char` type local 92, a bool
// local for the test 118, `ev = sch->events` indexed `ev[i]` 103, no ev local 120-136.
void __stdcall CRoadNode::FlushLink(int link)
{
    CRoadNode *node = this;
    CLinkSchedule *sch = (CLinkSchedule *) node->m_30[link];
    if (sch) {
        CTrafficPath *path = LinkPath(node->m_links->path[link]);
        float nodeValue = *(float *) node->m_00[link];
        if (sch->numAll > 0) {
            int i = 0;
            do {
                CLinkEvent *ev = &sch->events[i];
                int c0 = ev->type;
                int mask;
                if (sch->events[i].type == 4)
                    mask = 11;
                else
                    mask = 0;
                g_trafficSystem.SpawnOnLink(c0, ev->key[0], ev->key[1], mask, ev->m_08, ev->m_0C, path,
                                            path->curve.ParamAt(ev->param), nodeValue, node->m_times[link][c0],
                                            ev->arg[0], ev->arg[1], ev->arg[2]);
                i++;
            } while (i < sch->numAll);
        }
        node->m_110[link] = sch->numAll;
    }
}

// FUNCTION: 0x001a5e30
// Picks a weighted-random traffic spawn entry from the table for the given vehicle kind.
CSpawnEntry *PickSpawnEntry(int kind)
{
    CTrafficDataEx *data = (CTrafficDataEx *)g_trafficSystem.m_data;
    CSpawnEntry *entries;
    int count;
    int totalWeight;
    MATCH_VOLATILE int unset;                 // read uninitialised by the default case, as in the game
    switch (kind) {
    case 1:
        entries = data->tables[0].entries; count = data->tables[0].count; totalWeight = data->tables[0].modulus;
        break;
    case 2:
        entries = data->tables[1].entries; count = data->tables[1].count; totalWeight = data->tables[1].modulus;
        break;
    case 5:
        entries = data->tables[2].entries; count = data->tables[2].count; totalWeight = data->tables[2].modulus;
        break;
    case 3:
        entries = data->tables[3].entries; count = data->tables[3].count; totalWeight = data->tables[3].modulus;
        break;
    case 4:
        entries = data->tables[4].entries; count = data->tables[4].count; totalWeight = data->tables[4].modulus;
        break;
    case 11:
        entries = data->tables[5].entries; count = data->tables[5].count; totalWeight = data->tables[5].modulus;
        break;
    default:
        entries = (CSpawnEntry *)unset; count = unset; totalWeight = unset;
        break;
    }
    if (count == 1)
        return entries;
    int roll = (int)(g_trafficRandom.Int() % (unsigned)totalWeight);
    int cumulative = 0;
    for (int i = 0; i < count; i++) {
        cumulative += entries[i].weight;
        if (roll <= cumulative)
            return &entries[i];
    }
    return 0;
}

// One point of a traffic path's lane table (0x12 bytes, CDistanceTable::m_08): per side (0..3) the
// offset into the next path and which path it leads to.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};
typedef char CheckSize_CLanePoint[sizeof(CLanePoint) == 0x12 ? 1 : -1];

// FUNCTION: 0x001a0750 (NONMATCHING f13a 230 -> 93: `w` is read in each arm after its own 0xFF test (the game has two `mov si,[esi+edi*2]`), the isLast arm comes first with `w > back`, and p is `&points[i]` inside the loop (VC's own strength reduction gives the `sub esi,0x12` walk and frees a register: frame is now the game's `push ecx`). Left: the game moves cur EAX -> EBP after _ftol2 and loads keep into AL after the call; ours keeps cur in EAX and loads keep into BL before the call (so count EBP / points EBX+spill instead of EBX / EBP), and `mov cx,bx; dec cx` is still `lea`. Tried f13a: `unsigned short last = keep ? ..` without `end` (keep in AL, count/points right, but cur coalesces with last in ECX: `inc ecx`, frame 8: 109), `int cur` (cvttss2si, 243), table->m_08 read inside the loop (149), `last = count; last--` (same lea). Older note, esc427 230: the game clamps `last` with a 16-bit `mov cx,bx; dec cx` where ours has `lea ecx,[edi-1]`; `last = (unsigned short)count; last--;` folds to the same lea (no change, reverted); instruction stream equivalent, same shape (walking pointer p, separate points[idx] check), but register homes/spills differ: orig count=EBX, points=EBP, p=ESI, side=EDI, isLast kept in AL, frame is push ecx; mine spills count/isLast/cur (sub esp,8) and keeps side in EBP; tried: ptr-walk vs indexed, HasLaneLink helper (setne materialised), inline check, cur as ushort)
// Finds the first point (searching down from the car's position) of the lane table where this lane joins
// another path; *link receives that path, *dist and *pos the offset into it and the point's position.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CTrafficPath *path = GetTrafficPath(m_path);
    unsigned cur = (unsigned) m_30;
    unsigned end = keep ? cur + 1 : (m_48 > 1 ? cur + 1 : cur + 3);
    CDistanceTable *table = path->curve.m_table;
    int count = table->count;
    unsigned short last = (unsigned short) end;
    if (last >= count) {
        last = (count - 1);
    }
    int side;
    if (lane) {
        side = keep ? 0 : 2;
    } else {
        side = keep ? 1 : 3;
    }
    CLanePoint *points = (CLanePoint *) table->m_08;
    for (int i = last; i >= (unsigned short) cur; i--) {
        CLanePoint *p = &points[i];
        bool isLast = i >= count - 1;
        int idx = (unsigned short) i;
        if (idx >= count) {
            continue;
        } else if (idx < 0 || 0xFF == points[idx].link[side]) {
            continue;
        }
        unsigned char l = p->link[side];
        if (keep) {
            if (l == 0xFF) {
                continue;
            }
            unsigned short w = p->offset[side];
            *link = &g_trafficPaths[l];
            if (w == 0) {
                *dist = 0.0f;
                *pos = (float) i + 1.0f;
            } else {
                *dist = (float) w - 1.0f;
                *pos = (float) i;
            }
            return true;
        }
        if (l == 0xFF) {
            continue;
        }
        unsigned short w = p->offset[side];
        *link = &g_trafficPaths[l];
        if (isLast) {
            unsigned short back = (i - cur - 1);
            if (back > 4) {
                back = 4;
            }
            *pos = (i - back);
            *dist = (w > back) ? (float)(w - back) : 0.0f;
            return true;
        }
        *pos = (float) i;
        *dist = (float) w;
        return true;
    }
    return false;
}

// FUNCTION: 0x001a03f0 ?Place@CTrafficRoute@@QAE_NPAUCTrafficPath@@MMH@Z
// f39b/f39c: `mode` is the LAST parameter (SettleOnLane 0x19F3B0 34 -> MATCH; this body stays MATCH).
// esc395 123 -> MATCH: each neighbour link store goes through trafficlight.h's GetTrafficCar after the
// explicit 0xFF test (its redundant null check keeps the `add reg,0x63DCB0` pointer unfolded; in the
// second/third arms the pointer is taken before the self->ahead store), the distance pair through an
// element pointer (the game's dead `lea`), `j` declared before the firstCar test, and the last loop indexed.
// Puts the car on the lane of `path` at path parameter `param` (lateral offset `offset`) and links it into
// the lane's car list, ordered by path parameter.
bool CTrafficRoute::Place(CTrafficPath *path, float param, float offset, int mode)
{
    CONV_STACK(path);
    unsigned char *laneCars = g_laneCars;
    CTrafficCar *self = (CTrafficCar *)this;
    int idx = (int)param;
    self->mode = (unsigned char)Min(mode, 2);
    self->pathParam = param;
    self->m_34 = ClampF(offset, 0.2f, 0.8f);
    self->path = path->m_47;
    self->m_flags |= 0x10;
    if (idx > 0) {
        CDistanceEntry *e = &path->curve.m_table->entries[idx];
        self->m_20 = e->distance - e[-1].distance;
    } else {
        self->m_20 = path->curve.m_table->entries[idx].distance;
    }
    self->m_2C = self->m_00 * 0.44704f;
    unsigned char c = laneCars[path->laneBase + idx];
    if (c != 0xFF) {
        CTrafficCar *other = &g_trafficCars[c];
        if (other->pathParam >= self->pathParam) {
            unsigned char next = other->ahead;
            self->ahead = next;
            if (next != 0xFF)
                GetTrafficCar(next)->behind = self->m_49;
            self->behind = other->m_49;
            other->ahead = self->m_49;
            for (int j = idx; j >= 0; j--) {
                unsigned char *slot = &laneCars[path->laneBase + j];
                if (*slot != other->m_49)
                    break;
                *slot = self->m_49;
            }
            return true;
        }
        while (self->pathParam > other->pathParam) {
            if (other->behind == 0xFF)
                goto noCar;
            other = &g_trafficCars[other->behind];
        }
        unsigned char next = other->ahead;
        if (next != 0xFF) {
            CTrafficCar *n = GetTrafficCar(next);
            self->ahead = next;
            n->behind = self->m_49;
        } else {
            self->ahead = 0xFF;
        }
        self->behind = other->m_49;
        other->ahead = self->m_49;
        return true;
    }
noCar:
    unsigned char first = path->firstCar;
    int j = idx;
    if (first != 0xFF) {
        CTrafficCar *f = GetTrafficCar(first);
        self->ahead = first;
        f->behind = self->m_49;
    }
    path->firstCar = self->m_49;
    for (; j >= 0; j--) {
        if (laneCars[path->laneBase + j] != 0xFF)
            break;
        laneCars[path->laneBase + j] = self->m_49;
    }
    return true;
}


// ---------------------------------------------------------------------------------------------
// Per-frame update of the traffic world's road sections (called from CB3World::Prepare, 0x1AA5C1).

// What the world's m_data (+0x00) points to for the section table (the level's traffic description).
struct CTrafficSection                  // 0x18 bytes
{
    int            m_00;
    int            lo;                  // +0x04 first value (a racer's section key) in the section
    int            hi;                  // +0x08 last value in the section
    char           m_pad0C[4];
    unsigned char *nodes;               // +0x10 indices into the world's nodes
    unsigned char  numLinks;            // +0x14
    unsigned char  numNodes;            // +0x15
    char           m_pad16[2];
};
struct CTrafficSections
{
    char              m_pad00[0xA4];
    CTrafficSection  *sections;         // +0xA4
    int               numSections;      // +0xA8 (read as a dword by the loop, as a byte by the neighbours)
};

// The world as 0x1A28B0 reads it: the node array at +0x04 (0x118 bytes each) and the per-racer section state.
struct CTrafficWorldView
{
    CTrafficSections *m_data;           // +0x00
    CRoadNode         m_nodes[1];       // +0x04
    char              m_pad11C[0x363A7 - 0x11C];
    unsigned char     m_section[2];     // +0x363A7 per local racer: the section it is in
    unsigned char     m_spansLeft[2];   // +0x363A9 per local racer: spans still to step
    char              m_pad363AB[2];
    unsigned char     m_numNodes;       // +0x363AD
    char              m_pad363AE[0x363B7 - 0x363AE];
    unsigned char     m_stepMode;       // +0x363B7
    unsigned char     m_flushMode;      // +0x363B8
    char              m_pad363B9[0x363BB - 0x363B9];
    unsigned char     m_active;         // +0x363BB
};

// 0x1A3470: span in EAX, four stack arguments (ret 0x10). f38m: `span` is declared after `world`: every call site
// finishes the span address (`lea eax,..`) before it pushes `world`, which is right-to-left evaluation of
// (world, span, a, b, racer); with span declared first `push world` came one row early at all three sites.
void __stdcall StepLaneSpan(CTrafficWorldView *world, const CLaneSpan *span, int a, int b, int racer);

// A local racer's object: slot 6 gives the key matched against the sections' [lo, hi].
struct CRacerSlot6
{
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual int GetSectionKey();
};
extern int g_numLocalRacers;            // 0x0073A1C0
extern char g_racers[];                 // 0x0073A1D0 (0x27E0 bytes each)

// FUNCTION: 0x001a28b0 (NONMATCHING f13a 182 -> 126: the section search stores `list[0] = &sections[k]` inside the loop (the game's `mov [esp+0x18],ecx` after the first cmp), the three sections are walked by index (`mov ebx,[esp+ecx*4+0x18]`), numLinks is read once, `prev = cur - 1` is shared by the cur == 1 and general arms (written inside the `cur == 1` arm VC folds it to 0; a switch keeps `dec cl` but changes the dispatch: 199). Left: the game keeps j in a stack slot and r (= state pointer - base) in EDI across the inner loop, re-reads m_spansLeft[r] through `[edi+ebp+0x363a9]` for the span index and decrements through `[esi+2]` (`mov cl,[m]; dec cl; mov al,cl; test al,al; mov [m],cl`); ours forwards the stored count. `--m_spansLeft[r] > 0` and `m--; while (m > 0)` give `dec byte ptr` (145); an explicit `unsigned char *state` walk with r = state - m_section changes the convention (264). Older note: (NONMATCHING; tried: racer loop as for vs do-while with g_numLocalRacers guard, bound on secp - m_section (matches the game's cmp), char* racer pointer-walk vs index r*0x27E0 (worse, 289), m_section pointer walk vs &m_section[r] (worse), hoisted m loop counter (no change); suspect: the game keeps the racer pointer in a stack slot [esp+0x28] reloaded at the loop head and iVar7 = -base in [esp+0x14] (ours spills it to [esp+0x10]), so the racer-loop register/slot homes differ; best score 190)
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b)
{
    if (world->m_active) {
        if (world->m_flushMode) {
            for (int i = 0; i < world->m_numNodes; i++) {
                CRoadNode *node = &world->m_nodes[i];
                {
                    int link = 0;
                    while (link < node->m_links->numLinks) {
                        node->FlushLink(link);
                        link++;
                    }
                }
            }
            return;
        }
        if (world->m_stepMode) {
            for (int i = 0; i < world->m_numNodes; i++) {
                world->m_nodes[i].StepLinks(a, b);
            }
            return;
        }
        {
            int r = 0;
            if (g_numLocalRacers > 0) {
                char *racer = g_racers;
                do {
                    int key = ((CRacerSlot6 *) racer)->GetSectionKey();
                    CONV_EXPOSE(key);
                    CTrafficSection *list[3];
                    int count = world->m_data->numSections;
                    for (int k = 0; k < count; k++) {
                        list[0] = &world->m_data->sections[k];
                        if (key > list[0]->hi) {
                            continue;
                        } else if (key < list[0]->lo) {
                            continue;
                        }
                        world->m_section[r] = k;
                        break;
                    }
                    CTrafficSection *sec = list[0];
                    for (unsigned char n = 0; n < sec->numNodes; n++) {
                        world->m_nodes[sec->nodes[n]].RefreshTimes(0.0f, false);
                    }
                    unsigned char cur = world->m_section[r];
                    unsigned char prev, prev2;
                    if (0 == cur) {
                        CTrafficSections *c0 = world->m_data;
                        prev = (unsigned char) c0->numSections - 1;
                        prev2 = c0->numSections - 2;
                    } else {
                        prev = cur - 1;
                        if (cur == 1) {
                            prev2 = world->m_data->numSections - 1;
                        } else {
                            prev2 = cur - 2;
                        }
                    }
                    list[1] = &world->m_data->sections[prev];
                    list[2] = &world->m_data->sections[prev2];
                    for (int j = 0; j < 3; j++) {
                        CTrafficSection *s = list[j];
                        unsigned char spans = s->numLinks;
                        world->m_spansLeft[r] = spans;
                        if (spans > 0) {
                            do {
                                StepLaneSpan(world, &((CLaneSpan *) s->m_00)[world->m_spansLeft[r] - 1], a, b, r);
                                spans = world->m_spansLeft[r] - 1;
                                world->m_spansLeft[r] = spans;
                            } while (spans > 0);
                        }
                    }
                    r++, racer += 0x27E0;
                } while (r < g_numLocalRacers);
            }
        }
    }
}

// The inlined copy of TestEdgeBit (0x1A4150) in UpdateRacerSection.
static __forceinline bool EdgeBitSet(const CB3TrafficSystem *tw, int side, unsigned short index)
{
    if (tw->m_hasEdgeBits == 0)
        return false;
    // f38m: TestEdgeBit's matching statements (36 -> 6); the result as one expression here (if/return: 22).
    unsigned char bits = g_edgeBits[index >> 2];
    unsigned char second;
    if (side == 0)
        second = 1;
    else
        second = 0;
    unsigned char shift = (index % 4) * 2;
    shift += second;
    unsigned char mask = 1 << shift;
    return (bits & mask) != 0;
}

// CB3TrafficVehicle::Remove (0x1A75A0) with ReleaseRoute (0x1A8C30), CB3TrafficSystem::FreeRoute (0x1A3A80) and
// CTrafficCar::Reset (0x1A0940) inside it, as LTCG expands them into StepLaneSpan.
static __forceinline void FreeRouteInline(CB3TrafficSystem *sys, CTrafficCar *route)
{
    ResetCarFields(route);
    route->behind = sys->m_routeCursor->m_49;
    sys->m_routeCursor = route;
    ClearSlotBit(sys->m_freeRoutes, route->m_49);
    route->m_flags &= ~CARFLAG_FREE;
}

static __forceinline void ReleaseRouteInline(CB3TrafficVehicle *d)
{
    if (d->m_route) {
        ((CTrafficCar *)d->m_route)->Unlink();
        d->m_route->Clear();
        FreeRouteInline(&g_trafficSystem, (CTrafficCar *)d->m_route);
        d->m_route = 0;
    }
    if (d->m_link) {
        d->m_link = 0;
        d->m_linkDist = -1.0f;
    }
}

static __forceinline void RemoveInline(CB3TrafficVehicle *d)
{
    d->m_17a |= 1;
    ReleaseRouteInline(d);
    if (g_trafficFrozen) {
        if (d->m_trailer)
            d->m_trailer->Remove();
    } else if (d->m_trailer && !(d->m_174 & 2)) {
        d->m_trailer->Remove();
    }
    g_trafficSystem.ReleaseCar(d, true);
    d->m_174 = 0;
}

// FUNCTION: 0x001a3470 (NONMATCHING w49ai 169 (older numbers below are stale: the span convention matches now): rows differ only in registers/slots from the FindLink calls on: the game keeps lo in ESI across both FindLink calls (`end` = lo coalesced, node EDI, next EBP) and so lets nextPoint share lo's slot [esp+0x14]; path at [esp+0x18], end spill [0x1C], pos [0x20]; ours reloads lo into EBP after the calls, nextPoint [0x18], pos [0x1C], path [0x20], end [0x24]; also the game loads node->m_links->point[point] into EBX for the loop test (`cmp ebx,esi`), ours folds the load into the cmp; w49ai tried: point/nextPoint/pos declaration order (169, slot order follows reference counts), lo as the carried variable (`RunLink(.., lo, end, ..); lo = end`, no `end` local: 276); span arrives in ECX instead of EAX (game: `mov cx,[eax]`, ours `mov ax,[ecx]`), so every span load and the lo/hi arms differ; the game's pushes are ebx,ebp,esi,edi with the span in EAX; FreeRoute/Reset expanded by hand; tried: FreeRoute call vs expanded (expanded matches the game inline); node->m_links check moved before the FindLinkAfter call (670 -> 660); `kind` read inline from span instead of a local (660 -> 549, kept); lo/hi ternaries (552, worse); start hoisted above the calls (679, worse); suspect: the span register param's home (ECX vs EAX) under LTCG, not the return-value reads; best score 549)
// Steps one lane span [a, b] of a path (CLaneSpan: lane-edge positions, path, kind). Depending on the kind and the world's
// mode flag it either marks the span's edge-bit pairs and runs the junction links inside it (RunLink), or clears the pairs
// and releases the traffic cars standing in it. `racer` selects the bit of each pair; `a`/`b` pass through to RunLink.
void __stdcall StepLaneSpan(CTrafficWorldView *view, const CLaneSpan *span, int a, int b, int racer)
{
    CONV_STACK(view);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(racer);
    CB3TrafficSystem *world = (CB3TrafficSystem *)view;
    CTrafficPath *path = &g_trafficPaths[span->path];
    CONV_EXPOSE(path);
    int lo, hi;
    if (span->a <= span->b) {
        lo = span->a;
        hi = span->b;
    } else {
        lo = span->b;
        hi = span->a;
    }
    unsigned short first = (unsigned short)(path->laneBase + lo);
    unsigned short last = (unsigned short)(path->laneBase + hi);
    if ((span->kind == 0 && world->m_363BC != 0) || ((span->kind == 1 || span->kind == 2) && world->m_363BC == 0)) {
        for (unsigned short k = first; k <= last; k++) {
            unsigned short idx = k >> 2;
            unsigned char bit = (unsigned char)((k % 4) * 2) + (unsigned char)racer;
            g_edgeBits[idx] |= (unsigned char)(1 << bit);
        }
        CRoadNetwork *net = 0;
        int point, nextPoint, pos;
        CRoadNode *node = net->FindLinkAtOrBefore((const CJunction *)path, lo, &point, &pos);
        CRoadNode *next = net->FindLinkAfter((const CJunction *)path, lo, &nextPoint, &pos);
        int end = lo;
        while (node->m_links->point[point] <= hi) {
            int start = end;
            end = hi;
            if (next && next->m_links->point[nextPoint] <= hi)
                end = next->m_links->point[nextPoint];
            RunLink(point, node, start, end, racer, a, b, 1);
            if (end >= hi)
                return;
            point = nextPoint;
            node = next;
            next = net->FindLinkAfter((const CJunction *)path, node->m_links->point[point], &nextPoint, &pos);
        }
        return;
    }

    for (unsigned short k = first; k <= last; k++) {
        unsigned short idx = k >> 2;
        unsigned char bit = (unsigned char)((k % 4) * 2) + (unsigned char)racer;
        g_edgeBits[idx] &= ~(unsigned char)(1 << bit);
    }
    while (lo <= hi) {
        unsigned char id = world->m_laneMask[path->laneBase + lo];
        if (id == 0xFF)
            return;
        CTrafficCar *car = (CTrafficCar *)&world->m_cars[id];
        if (car->pathParam > (float)hi)
            return;
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)&world->m_drivers[car->m_4A];
        lo = (int)car->pathParam;
        if ((driver->m_174 & 4) && driver->m_type != 8)
            return;
        if (driver->m_10c != 0)
            return;
        if (!EdgeBitSet(world, racer, (unsigned short)(path->laneBase + lo)))
            RemoveInline(driver);
        else
            lo++;
    }
}

// FUNCTION: 0x001a3110 ?UpdateRacerSection@@YGXHPAUCTrafficWorldView@@MH@Z
// 0x1A1... caller: CB3TrafficSystem::Update (0x1A26EC), per local racer idx: key = the racer's section key (ECX), t on the stack.
// Steps the racer's section when StepLaneChoice says it moved, otherwise works through the current section's lane spans.
// History of the match: UpdateLinks's / StepLink's key is an `unsigned short` (esc537), the span's path is a
// `const CTrafficPath *` local before the kind test (f10a), the inlined edge test uses TestEdgeBit's statements
// (f38m, 36 -> 6) and StepLaneSpan declares `span` after `world` (f38m, 6 -> 0: the game finishes `lea eax,span`
// before `push world`).
void __stdcall UpdateRacerSection(int key, CTrafficWorldView *world, float t, int idx)
{
    CONV_STACK(world);
    CB3TrafficSystem *tw = (CB3TrafficSystem *)world;
    unsigned char prev = world->m_section[idx];
    CTrafficSection *sec;
    if (tw->StepLaneChoice(key, idx)) {
        CTrafficSections *data = world->m_data;
        if (prev != data->numSections - 1 && prev != 0)
            tw->m_363BC = prev < world->m_section[idx];
        else if (world->m_section[idx] == 0 || world->m_section[idx] == 1)
            tw->m_363BC = 1;
        else
            tw->m_363BC = 0;
        sec = &data->sections[world->m_section[idx]];
        world->m_spansLeft[idx] = sec->numLinks;
        for (unsigned char n = 0; n < sec->numNodes; n++) {
            CRoadNode *node = &world->m_nodes[sec->nodes[n]];
            if (!(node->m_links->m_pad0C & 2))
                node->RefreshTimes(t, true);
        }
        return;
    }
    sec = &world->m_data->sections[world->m_section[idx]];
    if (world->m_spansLeft[idx] > 0) {
        StepLaneSpan(world, &((const CLaneSpan *)sec->m_00)[world->m_spansLeft[idx] - 1], 0, 0, idx);
        world->m_spansLeft[idx]--;
        return;
    }
    // The world's mode bytes are passed straight through as the bool arguments (no != 0 test in the game).
    for (unsigned char n = 0; n < sec->numNodes; n++) {
        CRoadNode *node = &world->m_nodes[sec->nodes[n]];
        node->UpdateLinks(*(bool *)&world->m_flushMode, idx, (*(unsigned short **)sec->m_pad0C)[n], t, *(bool *)&world->m_stepMode);
    }
    // Traffic cars that would be left ahead of the racer's span: remove them (unless scripted).
    for (int i = 0; i < sec->numLinks; i++) {
        const CLaneSpan *span = &((const CLaneSpan *)sec->m_00)[i];
        if (span->b < span->a)
            continue;
        const CTrafficPath *path = &g_trafficPaths[span->path];
        int p;
        if (!span->kind)
            p = span->b;
        else
            p = span->a;
        unsigned short laneBase = path->laneBase;
        unsigned char slot = tw->m_laneMask[laneBase + p];
        if (slot == 0xFF)
            continue;
        CTrafficCar *car = (CTrafficCar *)tw->m_cars[slot];
        if (EdgeBitSet(tw, idx, (unsigned short)((unsigned)car->pathParam + laneBase)))
            continue;
        if ((int)car->pathParam >= p + 4)
            continue;
        CB3TrafficVehicle *drv = (CB3TrafficVehicle *)tw->m_drivers[car->m_4A];
        if (!(drv->m_174 & 4))
            drv->Remove();
    }
}


// The lane record as 0x1A09F0 reads it (CTrafficRoute's declared view stops at +0x4C).
struct CRouteView
{
    float           m_00;               // +0x00
    char            m_pad04[0x24 - 4];
    float           m_24;               // +0x24
    char            m_pad28[0x30 - 0x28];
    float           m_30;               // +0x30 path parameter
    char            m_pad34[4];
    CDistanceTable *m_38;               // +0x38
    char            m_pad3C[0x47 - 0x3C];
    unsigned char   m_47;               // +0x47
    unsigned char   m_48;               // +0x48
    char            m_pad49[2];
    unsigned char   m_flags;            // +0x4B
    bool            m_4c;               // +0x4C direction (read as a byte, passed on as a bool)
    unsigned char   m_4d;               // +0x4D
};

// f38m/f38o: the last three rows (19) were NextTable's parameter order: declared `NextTable(bool minus, int base,
// unsigned char offset, unsigned char *outCursor)` the call is evaluated right to left as offset (ECX), base (path
// reload into EAX), minus last (EDX, pushed after the link is ready). Other orders: mcbo 0, cmbo 6, bocm 19
// (docs/research/batches/f38m.md, f38o.md). Earlier levers kept: minus/pt/off locals for the k select (esc332).
// `path` is really the junction the route attaches to (its links list nodes and the points along them).
// FUNCTION: 0x001a09f0
void CTrafficRoute::Attach(CTrafficPath *path, bool scripted, int flags)
{
    CONV_STACK(path);
    const CJunction *junction = (const CJunction *) path;
    CRouteView *r;
    r = (CRouteView *) this;
    if (r->m_flags & ROUTEFLAG_PENDING) {
        return;
    }
    for (int i = 0; i < junction->numLinks; ++i) {
        CRoadNode *node = &g_roadNodes[junction->links[LINK_NODE][i]];
        if (node->m_links->point[junction->links[LINK_POINT][i]] != (int) r->m_30) {
            continue;
        }
        if (!scripted && !(char) flags) {
            int offset = node->PickOffset((unsigned char *) & r->m_4c, r->m_4d, junction->links[LINK_POINT][i], &r->m_24);
            r->m_48 = offset;
            r->m_38 = node->NextTable(r->m_4c, junction->links[LINK_POINT][i], offset, &r->m_47);
        }
        bool minus = r->m_4c != 0;
        int pt = junction->links[LINK_POINT][i];
        int off = r->m_48;
        const int k = minus ? pt - off : pt + off;
        r->m_00 = *(float *) node->m_00[k];
        CDistanceTable *table = r->m_38;
        if (0 == table && !g_trafficFrozen) {
            if (!g_trafficNoBlink) {
                const float j = g_trafficRandom.Float() - 0.5f;
                float scaled = (j + j) * r->m_00;
                r->m_00 += scaled * 0.15f;
            }
        }
        return;
    }
}

static inline int LinksScripted(const CNodeLinks *l)
{
    return (l->m_pad0C & 1) || (l->m_pad0C & 2);
}

// FUNCTION: 0x001a5680
// Set up a traffic node for a link set: clear the per-group slot data, the per-link rings and cursors, then refresh the lane times.
// (esc154: the game's branchy `test al,3; jne; xor eax,eax; jmp; mov eax,1` is an int-valued `(f & 1) || (f & 2)`
// (LinksScripted); `(f & 3) != 0`, a switch or if/return forms all gave neg/sbb (34). Memset of m_pad94 gives the
// lea+ECX zero pair, the m_ring fields the loop base +0x50.)
bool CRoadNode::Init(const CNodeLinks *links)
{
    for (int group = 0; group < 4; group++)
        for (int slot = 0; slot < 7; slot++)
            m_9c[group][slot] = 0;
    m_links = (CNodeLinks *)links;
    m_scripted = LinksScripted(links);
    memset(m_pad94, 0, sizeof(m_pad94));
    for (int link = 0; link < links->numLinks; link++) {
        m_ring[link].count = 0;
        m_ring[link].head = 0;
        m_ring[link].tail = 0;
        m_cursor[link] = 0;
    }
    if (!g_trafficNoBlink)
        RefreshTimes(0.0f, false);
    return true;
}

static __forceinline CDistanceTable *TakeTable(CRoadNode *node, int link, CTrafficCar *car)
{
    if (node->m_tables[link]->count <= 0) {
        car->m_47 = 0xFF;
        return 0;
    }
    car->m_47 = node->m_cursor[link];
    node->m_cursor[link]++;
    node->m_cursor[link] = node->m_cursor[link] % node->m_tables[link]->count;
    if (node->m_tables[link] == 0)
        car->m_47 = 0xFF;
    return node->m_tables[link];
}

// FUNCTION: 0x001a68d0
// Assigns the node's link (and its distance table) to every car queued on the path of `linkIndex`, up to
// the node's position. Custom convention: this=EDI, linkIndex=ESI (every caller is visible). A CRoadNode
// member: as a free function (node, link) the m_cursor[link] SIB came out [node+link] (the game's is [link+node]).
void CRoadNode::AssignLinkCars(int linkIndex)
{
    CRoadNode *node = this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = LinkPath(m_links->path[linkIndex]);
    m_cursor[linkIndex] = 0;
    int startPos = m_links->point[linkIndex];
    int outPoint, outPos;
    if (!g_roadNet.FindLinkAfter((const CJunction *)path, startPos, &outPoint, &outPos))
        outPos = path->curve.m_table->count - 1;
    int endPos = outPos;
    unsigned char carId = laneCars[path->laneBase + startPos];
    CTrafficCar *car = GetTrafficCar(carId);
    if (car) {
        float endPosF = (float)endPos;
        do {
            if (endPosF < car->pathParam)
                break;
            if (car->m_48 == 0) {
                car->m_38 = (int)TakeTable(node, linkIndex, car);
            } else {
                car->m_47 = 0xFF;
                car->m_38 = 0;
            }
            unsigned short carPos = (unsigned short)(int)car->pathParam;
            unsigned char nextId = laneCars[carPos + path->laneBase + 1];
            if (nextId == 0xFF || nextId == carId)
                break;
            carId = nextId;
            car = &g_trafficCars[nextId];
        } while (car);
    }
}

#include "core/matrix.h"
#include "core/maths.h"

// FUNCTION: 0x001a4540 (matches with the ddc stand-ins (esc239); earlier notes: orig loads the 1.0 constant first (XMM1) and computes t=1-cos before the negation, then the scheduling/XMM homes of the later 1-diag terms follow; mine loads 1.0 into XMM0 after the negation; tried: -axis+1 in one expression, split neg/add/mul, t before/after the vector copy, += with set1, (-axis+1)*(1-v.y) one expression (92), `float one` local, t from sc, s local, 0.0f-ns, diag rows first; suspect: t/1.0 scheduled across the operator- asm block - orig keeps t live across it; best score 60)
// Rotation by `radians` about an axis-aligned unit axis (the cross terms of a general axis rotation are
// dropped, so `axis` must have a single non-zero component). Returned by value (hidden slot in EAX).
// Rotation matrix about a unit axis (axis components act as 0/1 selectors) by `radians`.
CMatrix AxisAlignedRotation(const CVec4 &axis, float radians)
{
    CVec4 sinCos;
    sinCos.x = Sin(radians);
    sinCos.y = Cos(radians);
    CVec4 angle = sinCos;
    float one = 1.0f;
    angle.y = one - angle.y;
    CVec4 diagonal = -axis;
    diagonal = diagonal + one;
    diagonal *= angle.y;
    CMatrix rotation;
    CVec4 axisSin = axis * angle.x;
    rotation.row[0].x = one - diagonal.x;
    rotation.row[0].y = axisSin.z;
    rotation.row[0].z = -axisSin.y;
    rotation.row[1].x = -axisSin.z;
    rotation.row[1].y = one - diagonal.y;
    rotation.row[1].z = axisSin.x;
    rotation.row[2].x = axisSin.y;
    rotation.row[2].y = -axisSin.x;
    rotation.row[2].z = one - diagonal.z;
    rotation.row[3].v = _mm_setzero_ps();
    return rotation;
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x0019f030
// Builds a route frame: the position row is the weighted sum of `a`'s rows, the forward row the weighted sum
// of `b`'s rows (normalised); then up = forward x ref and right = up x forward, each normalised.
// esc392: the header inlines (operator*(float), Vec4Add, Vec4Cross) expand at inline_depth() while each
// CVec4::Normalise call sits at inline_depth(0): the pragma switches per statement inside the body, so the
// game's out-of-line 0x11640 calls and its inlined vector maths come from one function. The convention
// (w=EAX, b=ECX, a=EDX, out=ESI, ref pushed) needs GetFrame's call to go through BuildRouteFrameAt (R11).
void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref)
{
#pragma inline_depth()
    out->row[3] = Vec4Add(Vec4Add(Vec4Add(a->row[0] * w->x, a->row[1] * w->y), a->row[2] * w->z), a->row[3] * w->w);
    out->row[2] = Vec4Add(Vec4Add(Vec4Add(b->row[0] * w->x, b->row[1] * w->y), b->row[2] * w->z), b->row[3] * w->w);
#pragma inline_depth(0)
    out->row[2].Normalise();
    CVec4 *up = &out->row[1];       // the game takes the row address before the cross product
#pragma inline_depth()
    *up = Vec4Cross(out->row[2], *ref);
#pragma inline_depth(0)
    up->Normalise();
#pragma inline_depth()
    out->row[0] = Vec4Cross(out->row[1], out->row[2]);
#pragma inline_depth(0)
    out->row[0].Normalise();
}
#pragma inline_depth()

// ---------------------------------------------------------------------------------------------
// p185_world: traffic model loading

#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"

extern int g_btvLoadMark;               // 0x003F7644 (-1 until the first load step)
extern int g_btvSizeA;                  // 0x003FA4EC buffer size used when g_localOwnerId == 2
extern int g_btvSizeB;                  // 0x003FA02C otherwise
bool FixupLoadedModel(void *buffer);    // 0x000310F0 (buffer=ESI)

// The load state kept in the tail of g_trafficSystem (the world object is 0x37xxx bytes).
struct CTrafficLoadView
{
    char          m_pad0000[0x34390];
    CgsID         vehicleIds[12];       // +0x34390 vehicles whose .btv model is loaded, one after the other
    void         *buffers[24];          // +0x343F0 destination per vehicle
    signed char   count;                // +0x34450
    char          m_pad34451[0x374F0 - 0x34451];
    bool          done;                 // +0x374F0 set by the load queue when the file is in
    signed char   cur;                  // +0x374F1 vehicle being loaded
    char          m_pad374F2[2];
    int           handle;               // +0x374F4 queue handle of the pending load
    int           m_374F8;
    int           state;                // +0x374FC 1/0x18 = restart, 2 = start next, 3 = wait, 0x17 = finished
};

// FUNCTION: 0x001a4260
// Steps the state machine that streams each traffic vehicle's .btv model through the load queue; returns true once idle/finished.
bool CB3TrafficSystem::UpdateModelLoad()
{
    CONV_STACK_THIS();
    CTrafficLoadView *load = (CTrafficLoadView *)this;
    if (g_btvLoadMark == -1)
        g_btvLoadMark = 0;
    switch (load->state) {
    case 1:
    case 0x18:
        load->cur = 0;
        load->done = false;
        load->handle = 0;
        load->state = 2;
    case 2:
        if (load->cur >= load->count) {
            load->state = 0x17;
            return true;
        } else {
            int laneIndex = g_vehicleList.IndexOf(load->vehicleIds[load->cur]);
            char path[0x28];
            g_vehicleList.GetVehiclePath(path, *(CgsID *)g_laneKeys[laneIndex]);
            strcat(path, ".btv");
            load->done = false;
            int bufferSize = (g_localOwnerId == 2) ? g_btvSizeA : g_btvSizeB;
            load->handle = g_loadQueue.Load(path, &load->done, load->buffers[load->cur], bufferSize);
            load->state = 3;
            return false;
        }
    case 3:
        if (load->done) {
            if (load->handle)
                FixupLoadedModel(load->buffers[load->cur]);
            load->handle = 0;
            load->cur++;
            if (load->cur == load->count) {
                load->state = 0x17;
                return true;
            }
            load->state = 2;
        }
        return false;
    }
    return true;
}

// FUNCTION: 0x001a6680 (NONMATCHING this arrives in EAX (copied to EDI) instead of EDI direct, so +0x26 bytes; the game lays the spread loop out after the `*pos = t` fall-through (jb to the loop) where ours puts `*pos = t` last, and keeps r/t/a/b in other stack slots; the x87 compares and loop body are otherwise the same; tried: rnd*r > t operand order, k != count return, OR-chain / spread flag / goto layouts; esc152: the EAX copy costs the extra `push edi` and so all 33 stack-slot rows (game saves only EBX/EBP/ESI); it is not the CRandom::Float stand-in (an opaque noinline function-pointer call in its place still copies), not the driver's second direct call (removed: same), not the tail form (ternary, ret local, `k = 0` reset, `<`/`>=` forms, n local: all copy or move this off EDI); OR-chain `numLinks == 1 || m_scripted || t >= *pos || rnd*r <= t` with *pos = t first is 201 (layout as the game's, kept); best score 201)
// Picks how many points away from `point` a car moves: with the chance given by the node's times it
// stays on the current point's time, otherwise it spreads the remainder over the neighbouring
// points (below and above) and picks one, giving back its direction in *dir and the time left in *pos.
int CRoadNode::PickOffset(unsigned char *dir, int v, int point, float *pos)
{
    float r = *pos;
    float t = m_times[point][v];
    int k = 0;
    if (m_links->numLinks == 1 || m_scripted || t >= *pos || g_trafficRandom.Float() * r <= t) {
        *pos = t;
    } else {
        r -= t;
        for (k = 1; k < m_links->numLinks; k++) {
            float a = (point - k >= 0) ? m_times[point - k][v] : 0.0f;
            float b;
            if (point + k < m_links->numLinks) {
                b = m_times[point + k][v];
            } else {
                b = 0.0f;
            }
            float s = b + a;
            if (s > 0.0f) {
                if (g_trafficRandom.Float() * r <= s) {
                    if (a <= 0.0f) {
                        *dir = 0;
                        *pos = b;
                    } else if (b <= 0.0f) {
                        *dir = 1;
                        *pos = a;
                    } else if (g_trafficRandom.Float() * s <= a) {
                        *dir = 1;
                        *pos = a;
                    } else {
                        *dir = 0;
                        *pos = b;
                    }
                    break;
                }
                r -= s;
            }
        }
    }
    if (k == m_links->numLinks)
        k = 0;
    return k;
}

// ---------------------------------------------------------------------------------------------
// 0x1A13F0: the traffic load step (a CB3World::Prepare step; traffic=EAX, returns al), written from the
// disassembly (0x1A13F0-0x1A1DE2). States (+0x374F8; ResetAll sets 1): 1/0x18 take the
// twelve model locks, 2 collects the vehicle ids of the level's spawn tables, 3 loads the traffic models
// (UpdateModelLoad) and registers their physics stats, 4 (re-run on every call, returns true) resets the
// drivers, lane records, nodes, junctions, lane entries and lights from the level's traffic data.
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

extern CLock g_trafficModelLocks[12];   // 0x003FA024 (stride 0x10; owner 2 uses the set 0x4C locks further on)
extern int   g_localOwnerId;            // 0x003FA644
extern int  *g_trackTable73A164;        // 0x0073A164 (track data table; [2] = its point count)
extern const unsigned char g_trackVariantLanes[][3];    // 0x0039EE90 (per g_trackVariants entry)
void __stdcall StepSectionLoad(CLoadWorld *world, float t);

#define TW_AT(T, off) (*(T *)((char *)tw + (off)))

static __forceinline void TrafficLoad_AddId(CB3TrafficSystem *tw, int lo, int hi)
{
    int n = TW_AT(signed char, 0x34450);
    TW_AT(int, 0x34390 + n * 8) = lo;
    TW_AT(int, 0x34394 + n * 8) = hi;
    TW_AT(signed char, 0x34450)++;
}

// One of the six (id, ..) lists of the traffic data (pointer at +off, count at +off+4, 0x18-byte entries).
static __forceinline void TrafficLoad_AddList(CB3TrafficSystem *tw, int off)
{
    for (int i = 0; i < *(int *)((char *)tw->m_data + off + 4); i++) {
        char *entries = *(char **)((char *)tw->m_data + off);
        // esc468: the game stores the low word before it loads the high one
        int lo = *(int *)(entries + i * 0x18);
        int n = TW_AT(signed char, 0x34450);
        TW_AT(int, 0x34390 + n * 8) = lo;
        TW_AT(int, 0x34394 + n * 8) = *(int *)(entries + i * 0x18 + 4);
        TW_AT(signed char, 0x34450)++;
    }
}

// An optional single id (mask bit at +0xB5, id at data+k*8).
static __forceinline void TrafficLoad_AddMasked(CB3TrafficSystem *tw, int bit, int off)
{
    char *data = (char *)tw->m_data;
    if (*(unsigned char *)(data + 0xB5) & bit) {
        unsigned lo = *(unsigned *)(data + off), hi = *(unsigned *)(data + off + 4);
        if (hi > 0 || lo > 0)
            TrafficLoad_AddId(tw, lo, hi);
    }
}

// The body keeps aligned locals (and esp), which would re-home the register parameters of the same-TU callees
// ReleaseCar/StepLinks...; the callees are therefore called through wrappers that hold no aligned object (esc43).
static __forceinline bool TrafficLoad_ModelLoad(CB3TrafficSystem *tw) { return tw->UpdateModelLoad(); }
static __forceinline void TrafficLoad_Init(CB3TrafficSystem *tw) { tw->Init(); }
static __forceinline void TrafficLoad_SetLanes(CB3TrafficSystem *tw) { tw->SetLanesFromData(); }
static __forceinline void TrafficLoad_Section(CB3TrafficSystem *tw) { StepSectionLoad((CLoadWorld *)tw, 0.0f); }
static __forceinline bool TrafficLoad_NodeInit(CRoadNode *node, const CNodeLinks *links) { return node->Init(links); }
// esc65: the same for CVehicleStats::Register 0x134AC0: called directly from this aligned body it took EBX away
// from CValueRegistry::Register 0x1AEDB0 (two levels down) and EDX from RegisterFloat 0x1AEE20 in the final link.
static __forceinline void TrafficLoad_RegisterStats(CVehicleStats *s, CgsID id) { s->Register(id); }

#define tw this
// FUNCTION: 0x001a13f0 (NONMATCHING)
// Structure, store sets and callee conventions agree. esc45: `this` now arrives in EAX and is copied to ESI as
// in the game (it is passed to SetLanesFromData 0x1A2770, which takes this=ESI; before, CRoadNode::Init's
// wrong links=ESI convention competed for ESI and `this` went to EDI direct). Left: frame `sub esp,0x14` vs
// the game's `push ecx` (one spilled counter [esp+0xc]), the lock pointer is EDI in both now but the
// held/lock set-up order and the owner==2 pick (game jne to `mov ecx,edi`, ours lea + je) differ, then the
// homes of the list/mask loops. tried: named `tw = this` copy vs `#define tw this`, six/five unrolled list
// and mask helpers, forceinline wrappers for the five same-TU callees (they keep ReleaseCar 0x1A3970 and
// StepLinks 0x1A5FE0 matching), driver caller shapes (dedicated entry, loop caller, aligned provider: no
// effect on the convention), if/else for the lock pick (identical output).
// p515: the lock loop now walks pointers (`lk`, `held`, signed-compare against the end) which fixes the
// `mov edi,locks / lea ebx,held` order and the `jl`; the lock pick still differs (game: cmp; jne ->
// `mov ecx,edi`, fall-through `lea ecx,[edi+0x4c0]; jmp`; ours lea first then `je`; tried ternary, if/else,
// delta int: worse). Frame still sub esp,0x14 vs push ecx.
// esc468 966 -> 739: the frame's fifth row is one zero-vector store (`frame[4].v = _mm_setzero_ps()`, the game's
// `movaps [eax+0x20], xmm4`); with four float stores the car loop was unrolled by 2 (add eax,0xa0) = 781; the
// list entries store the low word before loading the high one (739, only register homes left in those loops);
// the stats loop walks the id list by pointer (`*ids; ids++`, the game's ebx += 8): 716.
// The game also stores 0xFF to the car's m_49 just before `m_49 = i` (a kept dead store): plain, earlier, or
// via tw->m_cars[i][0x49] all get deleted in ours; a volatile store keeps it (795 before the zero-row fix) but
// was not kept. Left: frame (push ecx: the stats-loop counter lives in [esp+0xc]), the driver-loop axle stores use ebx=0xFF / eax=0xFFFF
// (ours ebx=0xFFFF), the lock pick, regalloc in the list loops.
bool CB3TrafficSystem::UpdateLoad()
{
    char *data;
    switch (TW_AT(int, 0x374F8)) {
    case 1:
    case 0x18: {
        CLock *lk = g_trafficModelLocks;
        int *held = &TW_AT(int, 0x343F0);
        for (; (int)lk < (int)(g_trafficModelLocks + 12); lk++, held++) {
            if (*held == 0) {
                CLock *lock = (g_localOwnerId != 2) ? lk : lk + 0x4C;
                *held = lock->TryAcquire(g_localOwnerId);
                if (*held == 0)
                    return false;
            }
        }
        TW_AT(int, 0x374F8) = 2;
    }
    // fall through
    case 2:
        if (tw->m_data) {
            TrafficLoad_AddList(tw, 0x54);
            TrafficLoad_AddList(tw, 0x60);
            TrafficLoad_AddList(tw, 0x6C);
            TrafficLoad_AddList(tw, 0x78);
            TrafficLoad_AddList(tw, 0x84);
            TrafficLoad_AddList(tw, 0x90);
            TrafficLoad_AddMasked(tw, 1, 0);
            TrafficLoad_AddMasked(tw, 2, 8);
            TrafficLoad_AddMasked(tw, 4, 0x10);
            TrafficLoad_AddMasked(tw, 8, 0x18);
            TrafficLoad_AddMasked(tw, 0x10, 0x20);
        }
        TW_AT(int, 0x374F8) = 3;
        // fall through
    case 3: {
        if (!TrafficLoad_ModelLoad(tw))
            return false;
        CgsID *ids = &TW_AT(CgsID, 0x34390);
        for (int i = 0; i < TW_AT(signed char, 0x34450); i++) {
            CVehicleStats *s = &g_vehicleStats[i];
            s->m_cfg[0] = 0;
            s->m_springs.SetDefaults();
            TrafficLoad_RegisterStats(s, *ids);
            ids++;              // esc468: the game walks the id list by pointer (ebx += 8)
        }
        TW_AT(int, 0x374F8) = 4;
    }
        // fall through
    case 4: {
        for (int i = 0; i < 254; i++) {
            char *d = (char *)tw->m_drivers[i];
            ((CB3TrafficVehicle *)d)->Reset();
            for (int a = 0; a < 2; a++) {
                CTrafficAxle *axle = (CTrafficAxle *)(d + a * 0x30);
                axle->m_path = 0xFF;
                axle->m_point = -1;
                axle->m_driver = 0xFF;
                float *f = (float *)axle;
                f[0] = f[1] = f[2] = f[3] = 0.0f;
                f[4] = 0.0f; f[5] = 1.0f; f[6] = 0.0f;
                axle->m_quad.v[0] = axle->m_quad.v[1] = axle->m_quad.v[2] = axle->m_quad.v[3] = 0xFFFF;
                axle->m_points = 0;
            }
            ((CB3TrafficVehicle *)d)->m_index = (unsigned char)i;
        }
        for (int i = 0; i < 254; i++) {
            CVec4 *frame = &TW_AT(CVec4, 0x2F430 + i * 0x50);
            frame[0] = g_vecX;
            frame[1] = g_vecY;
            frame[2] = g_vecZ;
            frame[3] = g_vecOrigin;
            frame[4].v = _mm_setzero_ps();
            CTrafficCar *c = (CTrafficCar *)tw->m_cars[i];
            c->m_flags &= 0xE2;
            c->mode = 0;
            c->m_38 = 0;
            c->m_47 = 0xFF;
            c->path = 0xFF;
            c->behind = 0xFF;
            c->ahead = 0xFF;
            c->m_2C = 0.0f;
            c->m_00 = 0.0f;
            c->m_04 = 0.0f;
            c->pathParam = 0.0f;
            c->m_34 = 0.0f;
            c->m_20 = 0.0f;
            c->m_1C = 0.0f;
            c->m_08 = 5.0f;
            c->m_0C = -5.0f;
            c->m_4A = 0xFF;
            c->m_lateral = 0.0f;
            c->stopDistance = -1.0f;
            c->m_14 = 5.0f;
            c->m_4D = 0;
            c->m_18 = 0.0f;
            c->m_owner = 0xFF;
            c->m_24 = 0.0f;
            c->m_4C = 0;
            c->m_48 = 0;
            c->m_42 = 0xFF;
            c->m_43 = 0xFF;
            c->m_3C = 0xFFFF;
            c->m_3E = 0xFFFF;
            c->m_49 = (unsigned char)i;
        }
        TrafficLoad_Init(tw);
        tw->m_36340 = g_trackTable73A164[2] / 2;
        tw->m_363AB = 0xFE;
        data = (char *)tw->m_data;
        if (!data) {
            tw->m_363B0 = 0;
            tw->m_numNodes = 0;
            tw->m_363AE = 0;
            tw->m_numLights = 0;
        } else {
            if (*(unsigned char *)(data + 0xB4) & 1) {
                CLink *cur = g_game.current;
                if (cur) {
                    CB3GameMode *mode = cur->mode;
                    if (mode && mode->V36() != 6 && mode->V37() != 3 && mode->V37() != 4)
                        mode->V37();
                }
                TW_AT(unsigned char, 0x363B7) = 1;
            } else {
                TW_AT(unsigned char, 0x363B7) = 0;
            }
            TW_AT(unsigned char, 0x363BA) = (*(unsigned char *)(data + 0xB4) >> 1) & 1;
            if (*(unsigned char *)(data + 0xB4) & 4) {
                TW_AT(unsigned char, 0x363B8) = 1;
                for (int n = 0; n < 255; n++) {
                    CRoadNode *node = (CRoadNode *)((char *)tw + 4 + n * 0x118);
                    for (int k = 0; k < 4; k++) {
                        node->m_110[k] = 0;
                        node->m_30[k] = 0;
                    }
                }
            } else {
                TW_AT(unsigned char, 0x363B8) = 0;
            }
            tw->m_hasEdgeBits = ((void *)g_game.current == (void *)&g_game.crashSetup2P);
            TW_AT(unsigned char, 0x363BE) = 0;
            TrafficLoad_SetLanes(tw);
            TW_AT(unsigned char, 0x363BD) = 1;
            TW_AT(unsigned char, 0x363B2) = 0;
            TW_AT(unsigned char, 0x363B3) = 0;
            do
                TrafficLoad_Section(tw);
            while (TW_AT(unsigned char, 0x363BD));

            // junctions (+0x116EC, 0x20 each) from the 0x58-byte records at data+0x2C
            tw->m_363B0 = *(unsigned char *)((char *)tw->m_data + 0x30);
            for (int i = 0; i < tw->m_363B0; i++) {
                char *j = (char *)tw + 0x116EC + i * 0x20;
                char *rec = *(char **)((char *)tw->m_data + 0x2C) + i * 0x58;
                *(char **)j = rec;
                j[0x14] = 0;
                *(int *)(j + 0x10) = -1;
                j[0x15] = j[0x16] = j[0x17] = j[0x18] = (char)0xFF;
                *(float *)(j + 4) = *(float *)(j + 8) = *(float *)(j + 0xC) = 0.0f;
                j[0x19] = j[0x1A] = j[0x1B] = 0;
                *(bool *)(j + 0x1C) = *(int *)(rec + 0x50) == 4;
            }
            // road nodes from the 0x10-byte link lists at data+0x3C
            tw->m_numNodes = *(unsigned char *)((char *)tw->m_data + 0x40);
            for (int i = 0; i < tw->m_numNodes; i++) {
                CRoadNode *node = (CRoadNode *)((char *)tw + 4 + i * 0x118);
                const CNodeLinks *links = (const CNodeLinks *)(*(char **)((char *)tw->m_data + 0x3C) + i * 0x10);
                if (!TrafficLoad_NodeInit(node, links))
                    return false;
                for (int k = 0; k < node->m_links->numLinks; k++) {
                    unsigned char *p = (unsigned char *)&g_trafficPaths[node->m_links->path[k]];
                    p[6 + p[0x48]] = (unsigned char)i;
                    p[0x1E + p[0x48]] = (unsigned char)k;
                    p[0x48]++;
                }
            }
            // lane entries (+0x123CC) from the 8-byte records at data+0x44
            tw->m_363AE = *(unsigned char *)((char *)tw->m_data + 0x48);
            for (int i = 0; i < tw->m_363AE; i++) {
                int *info = (int *)(*(char **)((char *)tw->m_data + 0x44) + i * 8);
                TW_AT(int *, 0x123D0 + i * 8) = info;
                unsigned char *p = (unsigned char *)&g_trafficPaths[info[0]];
                p[0x36 + p[0x49]] = (unsigned char)i;
                p[0x49]++;
            }
            // lights from the 0x18-byte lane sets at data+0x34
            tw->m_numLights = *(unsigned char *)((char *)tw->m_data + 0x38);
            for (int i = 0; i < tw->m_numLights; i++) {
                CTrafficLight *l = &tw->m_lights[i];
                l->m_phase = 2;
                l->m_phaseStart = 0.0f;
                *(int *)l->m_queued = -1;
                l->m_lanes = (CLightLanes *)(*(char **)((char *)tw->m_data + 0x34) + i * 0x18);
                l->m_phaseLength = *(float *)l->m_timing;
            }
            for (int i = 0; i < tw->m_numLights; i++) {
                const unsigned char *lanes = (const unsigned char *)tw->m_lights[i].m_lanes;
                for (int k = 0; k < lanes[0x14]; k++) {
                    int bit = lanes[0x10 + k];
                    tw->m_36320[bit / 32] |= 1 << (bit % 32);
                }
            }
        }
        int v = 0;
        for (; v < 0x24; v++) {
            if (g_trackVariants[v] == *(const CgsID *)&g_raceState.f0c)
                break;
        }
        if (v == 0x24)
            v = -1;
        tw->m_laneChoice[0] = g_trackVariantLanes[v][0];
        tw->m_laneChoice[1] = g_trackVariantLanes[v][1];
        tw->m_laneChoice[2] = g_trackVariantLanes[v][2];
        break;
    }
    }
    return true;
}
#undef tw
#undef TW_AT

#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
extern CLock g_trafficModelLocks[12];  // 0x003FA024 (stride 0x10; owner 2 uses the set 0x4C locks further on)
#define TW_AT(T, off) (*(T *)((char *)tw + (off)))

// An axle back off the lane (TrafficReset_1A1E10 expands it for both axles of every driver).
static __forceinline void ClearAxle(CTrafficAxle *a)
{
    a->m_path = 0xFF;
    a->m_point = -1;
    a->m_driver = 0xFF;
    a->m_quad.v[0] = 0xFFFF;
    a->m_quad.v[1] = 0xFFFF;
    a->m_quad.v[2] = 0xFFFF;
    a->m_quad.v[3] = 0xFFFF;
    a->m_pos.x = 0.0f;
    a->m_pos.y = 0.0f;
    a->m_pos.z = 0.0f;
    a->m_pos.w = 0.0f;
    a->m_dir.x = 0.0f;
    a->m_dir.y = 1.0f;
    a->m_dir.z = 0.0f;
    a->m_points = 0;
}

// FUNCTION: 0x001a1e10 (matched: the axle stores only schedule like the game's as two inlined ClearAxle calls;
// The traffic release (CB3World::Release; traffic on the stack, ret 4). Clears the road nodes, resets the
// drivers and lane records, unregisters the vehicle stats, frees the twelve model locks and parks the load
// state at 0x18. The lock loop compares the pointers as ints, as in UpdateModelLoad, for the game's signed jl.
void __stdcall TrafficReset_1A1E10(void *traffic)
{
    CONV_ALIGN16_OBJ();
    CB3TrafficSystem *tw = (CB3TrafficSystem *)traffic;
    for (int node = 0; node < tw->m_numNodes; node++)
        ((CRoadNode *)((char *)tw + 4))[node].Clear();
    for (int i = 0; i < 254; i++) {
        CB3TrafficVehicle *driver = (CB3TrafficVehicle *)tw->m_drivers[i];
        driver->Reset();
        CTrafficAxle *axle = (CTrafficAxle *)driver;
        ClearAxle(&axle[0]);
        ClearAxle(&axle[1]);
    }
    for (int i = 0; i < 254; i++)
        ResetCarFields((CTrafficCar *)tw->m_cars[i]);
    for (int i = 0; i < TW_AT(signed char, 0x34450); i++)
        g_vehicleStats[i].Unregister();
    CLock *lock = g_trafficModelLocks;
    int *modelValues = &TW_AT(int, 0x343F0);
    int *modelKeys = &TW_AT(int, 0x34390);
    for (; (int)lock < (int)(g_trafficModelLocks + 12); lock++) {
        if (g_localOwnerId == 2)
            lock[0x4C].busy = 2;
        else
            lock->busy = 2;
        modelKeys[0] = 0;
        modelKeys[1] = 0;
        *modelValues = 0;
        modelKeys += 2;
        modelValues++;
    }
    tw->m_data = 0;
    TW_AT(signed char, 0x34450) = 0;
    TW_AT(int, 0x374F8) = 0x18;
    TW_AT(int, 0x374FC) = 0x18;
}
#undef TW_AT

// ---------------------------------------------------------------------------------------------
// mvp_loop87: 0x1A4710 CB3TrafficSystem::Render (stdcall(traffic, view), ret 8), written from the disassembly.
// Draws the traffic of one view: (1) the stream-block visibility of the view's batch, (2) the racer's near
// list of traffic drivers (distance gate unless VIP bit 4 of +0x174, LOD, block visibility, frustum, "camera
// inside the car" flag +0x17A bit 1), (3) the FLOW cars (g_flowCars: cars with a physics body, which is what a
// traffic car turns into once it has been hit: they leave the near list), (4) sort / clamp (8 VIPs, 32 cars,
// 32 flow cars), light sampling, (5) the wheel matrices per car (spin about X, front wheels steered about Y)
// and DrawModelAtLod per car, then the flow cars from their own draw view (car+0x1360 / +0x13E0), (6) the
// car lights (0x187C70), (7) the traffic-light glows (0x1A5336-0x1A55C4, CGlowModelRef::Streak 0x1A55D0).
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include "render/water.h"
#include <stdlib.h>
class CViewCamera;
struct CModelBlurState;
struct SModelBlurLights;
extern CViewCamera *g_currentView;                       // 0x004D6520
extern CWorldStream g_worldStreams[];                    // 0x007397C8 (0x1CC each, by view)
extern char g_racePlayerRacer73BB8C[];                   // 0x0073BB8C (0x27E0 per view: the view's racer)
extern CModelBlurState g_modelBlurState;                 // 0x004D6C90
extern unsigned char g_trafficDrawOn;                    // 0x004D61CD
extern float g_trafficLodFar;                            // 0x004D61E4
extern float g_trafficLodNear;                           // 0x004D61E8
extern float g_trafficDrawDist2;                         // 0x0060E944
extern char g_viewFrustum[];                             // 0x004D67F0 (g_graphicsManager+0x680)
extern unsigned char g_flowFlagsC20[];                   // 0x004D0740 (g_playerFlows[n]+0xC20, stride 0xC50)
extern CVec4 g_axisX;                                    // 0x004175F0 (1, 0, 0, 0)
extern CVec4 g_axisY;                                    // 0x00417600 (0, 1, 0, 0)
extern CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
extern CVec4 g_glowVecs[];                               // 0x00417620 (glow colours red / amber / green, then origin offsets (0,0.5,0) (0,-0.5,0))
void SetupModelBlur(SModelBlurLights *s);                // 0x31690 (this=EDI)
void ResetBlurDeviceState();                             // 0x31800
void __stdcall DrawModelAtLod(int lod, CModelBlurState *state, CMatrix *placement, void *block);   // 0x303D0
#define TF(T, p, off) (*(T *)((char *)(p) + (off)))

// A drawn traffic car: sorted by distance (CompareByFloat4), then by model (CompareByKeyByte9).
struct STrafficDraw
{
    char          *d;                   // +0x00 the driver
    float          dist2;               // +0x04
    signed char    lod;                 // +0x08
    unsigned char  model;               // +0x09
    char           pad[2];
};
// A drawn flow car (16 bytes): sorted by distance, then by the dword at +0xC, which the game never writes.
struct SFlowDraw
{
    char          *car;                 // +0x00
    float          dist2;               // +0x04
    int            lod;                 // +0x08
    int            key;                 // +0x0C (uninitialised in the game)
};
// esc452: each draw list keeps its count right after its array (game frame: list +0x180 / count +0x480, VIPs
// +0x484 / +0x544, flow +0x548 / +0x948), so the count is re-read after every store through the array.
template <class T, int N> struct SDrawList
{
    T              e[N];
    int            n;
};
// The batch the stream's blocks fill (AddDriverToBatch) and the per-entry visibility bytes. The game keeps
// only the part from +0x7D0 on (CDriverBatch pads the front so the field offsets are the game's).
struct SViewBatch
{
    CMatrix3       matrices[9];         // +0x7D0
    int            ids[9];              // +0x980
    unsigned char  vis[12];             // +0x9A4
    int            count;               // +0x9B0
};

// The game's frame object: the draw lists sit in the 0x7D0 bytes in front of the batch, and the whole object is
// the CDriverBatch the stream's blocks fill (w8c: the lists + batch at one address, 0x9B4 bytes; the batch
// pointer is the frame's address, `lea edx,[esp+0x180]`, not a runtime `&sb - 0x7D0`).
struct SRenderFrame
{
    SDrawList<STrafficDraw, 64> list;       // +0x000 (count +0x300)
    SDrawList<STrafficDraw, 16> vip;        // +0x304 (count +0x3C4)
    SDrawList<SFlowDraw, 64>    flow;       // +0x3C8 (count +0x7C8)
    SViewBatch                  sb;         // +0x7D0
};

// Whether the batch entry for driver id `s` is visible: the game's exits leave a found id to the visibility test
// and an absent one to the caller's `continue` (no second i < count compare).
static __forceinline unsigned char BatchShows(const SViewBatch &sb, signed char s)
{
    for (int i = 0; i < sb.count; i++) {
        if (sb.ids[i] == s)
            return sb.vis[i];
    }
    return 0;
}

// Whether the stream block slot that holds entry `id` shows (flags & 3); an entry in no slot shows.
static __forceinline unsigned char StreamBlockShows(char *stream, int id)
{
    for (int j = 0; j < 0x11; j++) {
        if (TF(int, stream, 0xC4 + j * 4) == TF(int, stream, 0x17C + id * 4))
            return (TF(unsigned char, stream, 0x58 + j * 2) & 3) != 0;
    }
    return 1;
}

// FUNCTION: 0x001a46f0
int CompareByKeyDword12(const void *a, const void *b)
{
    return ((const unsigned *)a)[3] < ((const unsigned *)b)[3] ? -1 : 1;
}

// w52c: LengthSq's result slot is one function-level scratch `t` for both call sites (the game's two squared-length
// temporaries share a frame slot; per-expansion locals get one each).
static __forceinline float DistSq4(const CVec4 &a, const CVec4 &b, float &t)
{
    CVec4 d;
    d.v = _mm_sub_ps(a.v, b.v);
    __m128 sq = _mm_mul_ps(d.v, d.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    _mm_store_ss(&t, len);
    return t;
}

// 0x314F0 (EDI = the draw view at car+0x1360, the pushed flag block at car+0x13E0): the frustum test of the
// view's sphere (+0x30, radius = model+0x14) into view+0x5B, and whether any wheel of the flag block shows 3.
// esc568: RenderTraffic aligns; its direct FxSub187C70 calls took that function's EBX param away in ltcgfull
// (esc57/esc65). Called through a forceinline helper, which carries no aligned context (esc500).
static __forceinline void RenderTraffic_CarFx(char *car) { FxSub187C70(&g_effectsManager, car, 0); }

void __stdcall PrepareTrafficView(char *view, char *flags);   // 0x314F0 (view=EDI; src/render/radialblur.cpp)

// The address of a call's by-value result. The wheel switch below takes each arm's result by pointer and copies
// once after the arms join, as the game does (generic j in the store address; a store inside each arm gets the
// arm's constant j folded into its address). Each arm keeps its own frame temporary: the game's 9 matrix temps
// (3 AxisAlignedRotation results + 6 operator* results; w8c).
static __forceinline const CMatrix &TempRef(const CMatrix &m) { return m; }

// FUNCTION: 0x001a4710 (NONMATCHING w52c 591 -> 585: `dsq` (the LengthSq result slot of DistSq4, now a by-reference scratch) and `lod` are function-level locals shared by the near-list and flow loops (591 -> 589 -> 585); the game's d2 temp and lod share ONE frame slot ([esp+0x10], d2 reloaded into XMM6 before lod is stored), ours keeps them in two (0x14 / 0x1c); tried no gain: `float far2, near2` declared far-first (589); the low-scalar area still differs (game S0 = 24 refs: sb walker / k / loop pointers share [esp+0xc], ours spreads them over three slots); w47b 712 -> 591: (1) the three "find the entry, then test it" scans are loops that LEAVE on a hit (helpers BatchShows / StreamBlockShows: `for (..) if (ids[i] == s) return vis[i]; return 0;`), so the game's exits are a found-id test and a not-found `continue` with no second `i < count` compare (712 -> 664, instruction counts 913/913); (2) `nf = flow.n` is read after the first copy loop (-> 627), not together with `n`; (3) the model's box pair through one pointer `const CVec4 *box = (const CVec4 *)(model + 0xE80); box[0], box[1]` (the game's `add eax,0xE80` then `[eax+0x10]`: -> 591). Tried, no gain: `stream` formed first thing (717: the imul moves up, the game loads `view` into EDX at entry and forms the stream later), `CVec4 lp; lp = TransformPoint(..)` (704), sphere xyz read through a typed struct view (642: the `lea ebx,[edi+0xa0]` CSE stays), `fx = car + 0x70` before the flag test (no change), DistSq4 for the near list (same code as the open-coded sub + LengthSq, kept). Left: the CSE of &d->pos (`lea ebx,[edi+0xa0]` + pos vector held in XMM6 across the FindDriverInBatch call) takes EBX so lod spills to [esp+0xc] and d2 sits in XMM7 where the game has XMM6 (the game's lea is just the ecx argument and dies at the call); frame slot order (lods/flowLods at 0x54/0x98 where the game has 0x60/0x120); the second glow loop's head loads g_glowVecs[0] into a stack temp early; earlier: w38 712, no change (re-measured: 913 game / 916 ours insns, mnemonic skeleton diff 93; the only structural block is the draw-list frame copy after the flow loop; the rest is register homes: the game pushes ESI/EBX after the eye copy (ours before it), eye is copied through ESI where ours uses EDX, i = ESI / zero = EBX swapped, near2/far2 operand order); w29b 765 -> 712: the stream-block visibility byte is assigned per branch (no `v = 1` pre-initialisation: it cost `mov dl,1` up front where the game has `mov al,1` only on the not-found exit and a shared out-of-line `test byte [..+0x58],3; setne al`): `if (!stream[0x44]) v = 1; else if (id == -1) v = 0; else { j = first match (while loop); v = j < 0x11 ? (flags & 3) != 0 : 1; }`; left: i/zero registers swapped in the first loops (game i = ESI, zero = EBX, lod = EBX later; ours i = EBX, zero = ESI, lod on the stack), the flow loop's `i = 0` is `xor ebx,ebx; cmp [n],ebx; mov [esp+0xc],ebx` in the game (ours folds to `test eax,eax; mov [esp+0xc],0`); tried w29b: near2/far2 as `g * scale` or `scale * g` (VC loads [view+0x90] first either way, the game loads the global first: 772), `extern inline` on the SphereInFrustum stand-in (810, 45 worse); w11b 798 -> 765: cam scale read twice through g_currentView (no camScale local: the game's mulss takes [view+0x90] as a memory operand), no `pos` reference, the stream pointer formed just before ForEachB (the game stores it after the count stores), the wheel result rows loaded into four locals before the destination address is formed (game: 4 loads, then 4 stores). Open: (1) the game reloads [d+0xB0] for the radius after the SphereInFrustum call and the byte store, ours keeps the model pointer in EBX; a stand-in that writes memory (`g_sR = 0;` in harness/world/trafficmodels.render.cpp SphereInFrustum) reloads it like the game and scores 10 lower, but the real body is call-free and read-only, so it was not kept; (2) lod is spilled to [esp+0xc] because the lea of &d->pos takes EBX; (3) spinA/steer matrix slot order, scalar slot order (racer / near2 / far2 / d2 at the game's 0x14 / 0x24 / 0x20 / 0x10), the glow loop's word/maskp slots. w8c 1424 -> 798: frame object SRenderFrame (lists + batch, the game's 0xE74 frame with every slot at the game's offset), PrepareTrafficView 0x314F0 called not inlined, wheel arms with own temporaries, DistSq4 = LengthSq, field-wise list appends, no model/fl locals. Left: lod and the model pointer compete for EBX (game: lod in EBX, model re-read after the sphere test), visibility byte in DL, scheduling. esc452 (1897 -> 1424): draw lists as {array; count} structs (the vip append loop was a rep movsd memcpy), wheel matrix memcpy -> CMatrix assignment. Older: whole function written from the disassembly, callees at their game conventions, frame 0xE84 vs 0xE74; aligned LCS of the two instruction streams only 0.22 (stack slots and register homes of the three 12/16-byte lists and the batch differ throughout); tried: AxisAlignedRotation results copied (m = f()) instead of initialised, the batch as a CDriverBatch cast with the 0x7D0 pad removed)
void __stdcall RenderTraffic(CB3TrafficSystem *traffic, int view)
{
    char *tw = (char *)traffic;
    char *cam = TF(char *, g_currentView, 0x68);
    CVec4 eye = TF(CVec4, cam, 0x30);
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (!*(int *)tw || !g_trafficDrawOn)
        return;
    float near2 = g_trafficLodNear;
    near2 *= TF(float, g_currentView, 0x90);
    near2 *= near2;
    float far2 = g_trafficLodFar;
    far2 *= TF(float, g_currentView, 0x90);
    far2 *= far2;
    int racer = g_racePlayerRacer73BB8C[view * 0x27E0];
    float dsq;
    int lod;

    SRenderFrame frame;
    SViewBatch &sb = frame.sb;
    SDrawList<STrafficDraw, 64> &list = frame.list;
    SDrawList<STrafficDraw, 16> &vip = frame.vip;
    SDrawList<SFlowDraw, 64> &flow = frame.flow;
    CDriverBatch *batch = (CDriverBatch *)&frame;
    sb.count = 0;
    list.n = 0; vip.n = 0; flow.n = 0;
    CWorldStream *stream = &g_worldStreams[view];
    stream->ForEachB((CWorldStream::BlockFn)AddDriverToBatch, batch);
    for (int i = 0; i < sb.count; i++) {
        unsigned char v;
        int id = sb.ids[i];
        if (!TF(char, stream, 0x44)) {
            v = 1;
        } else if (id == -1) {
            v = 0;
        } else {
            v = StreamBlockShows((char *)stream, id);
        }
        sb.vis[i] = v;
    }

    for (int k = 0; k < *(unsigned char *)(tw + 0x36350 + racer); k++) {
        char *d = tw + 0x127D0 + *(unsigned char *)(tw + 0x35C24 + racer * 0xFE + k) * 0x180;
        unsigned char fl = TF(unsigned char, d, 0x174);
        if (!(fl & 1))
            continue;
        float d2 = DistSq4(TF(CVec4, d, 0xA0), eye, dsq);
        if (d2 > g_trafficDrawDist2 && !(fl & 4))
            continue;
        lod = d2 > near2 ? 0 : (d2 > far2 ? 1 : 2);
        if (fl & 4) {
            TF(signed char, d, 0xCA) = (signed char)FindDriverInBatch(&TF(float, d, 0xA0), batch);
        } else {
            signed char s = (signed char)FindDriverInBatch(&TF(float, d, 0xA0), batch);
            TF(signed char, d, 0xCA) = s;
            if (!BatchShows(sb, s))
                continue;
        }
        CVec4 sphere;
        sphere.x = TF(float, d, 0xA0);
        sphere.y = TF(float, d, 0xA4);
        sphere.z = TF(float, d, 0xA8);
        sphere.w = TF(float, TF(char *, d, 0xB0), 0x14);
        unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)g_viewFrustum);
        TF(unsigned char, d, 0xCB) = vis;
        if (!vis)
            continue;
        bool inside = false;
        if ((*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 4) && vis == 1) {
            float r = TF(float, TF(char *, d, 0xB0), 0x14);
            if (r * r > d2) {
                CMatrix m;
                m.row[0].v = TF(CVec4, d, 0x70).v;
                m.row[1].v = TF(CVec4, d, 0x80).v;
                m.row[2].v = TF(CVec4, d, 0x90).v;
                m.row[3].v = TF(CVec4, d, 0xA0).v;
                NormaliseLook(&m);
                CVec4 boxMax, boxMin;
                const CVec4 *box = (const CVec4 *)(TF(char *, d, 0xB0) + 0xE80);
                boxMax.v = box[0].v;
                boxMin.v = box[1].v;
                CVec4 lp = TransformPoint(m, eye);
                inside = lp.x >= boxMin.x && lp.y >= boxMin.y && lp.z >= boxMin.z
                    && boxMax.x >= lp.x && boxMax.y >= lp.y && boxMax.z >= lp.z;
            }
        }
        if (!inside) {
            if (TF(unsigned char, d, 0x174) & 4) {
                if (vip.n < 16) {
                    vip.e[vip.n].lod = lod;
                    vip.e[vip.n].d = d;
                    vip.e[vip.n].dist2 = d2;
                    vip.e[vip.n].model = TF(unsigned char, d, 0x176);
                    vip.n++;
                }
            } else {
                if (list.n < 64) {
                    list.e[list.n].lod = lod;
                    list.e[list.n].d = d;
                    list.e[list.n].dist2 = d2;
                    list.e[list.n].model = TF(unsigned char, d, 0x176);
                    list.n++;
                }
            }
            TF(unsigned char, d, 0x17A) &= 0xFD;
        } else {
            TF(unsigned char, d, 0x17A) |= 2;
        }
    }

    for (int i = 0; i < g_hudCarCount; i++) {
        char *car = (char *)g_flowCars[i];
        float d2 = DistSq4(TF(CVec4, TF(char *, car, 0x204), 0x30), eye, dsq);
        if (d2 > g_trafficDrawDist2)
            continue;
        lod = d2 > near2 ? 0 : (d2 > far2 ? 1 : 2);
        signed char s = (signed char)FindDriverInBatch(&TF(float, car, 0x1390), batch);
        TF(signed char, car, 0x13BA) = s;
        if (!BatchShows(sb, s))
            continue;
        PrepareTrafficView(car + 0x1360, car + 0x13E0);
        if (TF(char, car, 0x13BB) || TF(char, car, 0x2402)) {
            if (flow.n < 64) {
                flow.e[flow.n].lod = lod;
                flow.e[flow.n].car = car;
                flow.e[flow.n].dist2 = d2;
                flow.n++;
            }
        }
    }

    qsort(vip.e, vip.n, sizeof(STrafficDraw), CompareByFloat4);
    qsort(list.e, list.n, sizeof(STrafficDraw), CompareByFloat4);
    qsort(flow.e, flow.n, sizeof(SFlowDraw), CompareByFloat4);
    if (vip.n > 8)
        vip.n = 8;
    if (list.n > 32 - vip.n)
        list.n = 32 - vip.n;
    if (flow.n > 32)
        flow.n = 32;
    for (int k = 0; k < vip.n; k++)
        list.e[list.n + k] = vip.e[k];
    list.n += vip.n;
    qsort(list.e, list.n, sizeof(STrafficDraw), CompareByKeyByte9);
    qsort(flow.e, flow.n, sizeof(SFlowDraw), CompareByKeyDword12);
    int n = list.n;

    char *cars[32];
    signed char lods[32];
    char *flowCars[32];
    signed char flowLods[32];
    for (int i = 0; i < n; i++) {
        char *d = list.e[i].d;
        lods[i] = list.e[i].lod;
        cars[i] = d;
        stream->SampleLight(TF(signed char, d, 0xCA), &TF(CVec4, d, 0xA0), (SLight *)(d + 0xCC),
                            TF(float, TF(char *, d, 0xB0), 0x14));
    }
    int nf = flow.n;
    for (int i = 0; i < nf; i++) {
        flowCars[i] = flow.e[i].car;
        flowLods[i] = (signed char)flow.e[i].lod;
    }

    SetupModelBlur((SModelBlurLights *)&g_modelBlurState);
    char *block = tw + 0x363C0;
    memset(block, 0, 0x410 * 4);
    for (int i = n - 1; i >= 0; i--) {
        char *d = cars[i];
        char *model = TF(char *, tw, 0x343F0 + TF(unsigned char, d, 0x176) * 4);
        float inv = 1.0f / TF(float, model, 0x18);
        for (int j = 0; j < TF(signed char, model, 0xD); j++)
            TF(float, tw, 0x36890 + j * 4) = TF(float, model, 0x18);
        for (int j = 0; j < TF(signed char, model, 0xC); j++)
            TF(CMatrix, tw, 0x36540 + j * 0x40) = TF(CMatrix, model, 0xD00 + j * 0x40);   // 4 movaps (esc452)
        CMatrix spinA, spinB, steer;
        spinA = AxisAlignedRotation(g_axisX, TF(float, d, 0x128));
        spinB = AxisAlignedRotation(g_axisX, 0.0f - TF(float, d, 0x128));
        steer = AxisAlignedRotation(g_axisY, 0.0f - TF(float, d, 0x130));
        for (int j = 0; j < TF(signed char, model, 0xD); j++) {
            TF(float, tw, 0x368A8 + j * 4) = TF(float, d, 0xC4) * inv;
            const CMatrix *wheel;
            switch (j) {
            case 0:
                wheel = &TempRef((spinA * steer) * TF(CMatrix, model, 0xB80));
                break;
            case 1:
                wheel = &TempRef((spinB * steer) * TF(CMatrix, model, 0xBC0));
                break;
            default:
                if (j % 2 == 0)
                    wheel = &TempRef(spinA * TF(CMatrix, model, 0xB80 + j * 0x40));
                else
                    wheel = &TempRef(spinB * TF(CMatrix, model, 0xB80 + j * 0x40));
                break;
            }
            // The game loads the four rows of the arm's result before it forms the destination address.
            __m128 r0 = wheel->row[0].v, r1 = wheel->row[1].v, r2 = wheel->row[2].v, r3 = wheel->row[3].v;
            CMatrix &dst = TF(CMatrix, tw, 0x363C0 + j * 0x40);
            dst.row[0].v = r0;
            dst.row[1].v = r1;
            dst.row[2].v = r2;
            dst.row[3].v = r3;
        }
        TF(char, tw, 0x373E3) = 0;
        TF(char *, tw, 0x373E4) = TF(signed char, model, 0x16C8) > 0
            ? TF(char *, model, 0x16C0) + TF(unsigned char, d, 0x171) * 0xC : 0;
        DrawModelAtLod(lods[i], &g_modelBlurState, (CMatrix *)(d + 0x70), block);
    }
    for (int i = nf - 1; i >= 0; i--)
        DrawModelAtLod(flowLods[i], &g_modelBlurState, (CMatrix *)(flowCars[i] + 0x1360), flowCars[i] + 0x13E0);
    ResetBlurDeviceState();

    for (int i = 0; i < n; i++) {
        char *car = cars[i];
        if (TF(char, car, 0xC8))
            RenderTraffic_CarFx(car + 0x70);
    }
    for (int i = nf - 1; i >= 0; i--) {
        char *car = flowCars[i];
        if (TF(char, car, 0x13B8))
            RenderTraffic_CarFx(car + 0x1360);
    }

    CGlowModelRef *glow = (CGlowModelRef *)tw;
    for (int i = 0; i < TF(int, *(char **)tw, 0x38); i++) {
        char *light = tw + 0x117CC + i * 0x18;
        CVec4 vel, origin;
        switch (TF(unsigned char, light, 0x14)) {
        case 0:
            vel = g_glowVecs[2];
            origin = g_glowVecs[4];
            break;
        case 2:
            vel = g_glowVecs[0];
            origin = g_glowVecs[3];
            break;
        default:
            vel = g_glowVecs[1];
            origin.v = _mm_setzero_ps();
            break;
        }
        for (int k = 0; k < TF(unsigned char, *(char **)light, 0x14); k++) {
            int idx = TF(unsigned char, *(char **)light, 0x10 + k);
            if (!TF(char, tw, 0x363BA)) {
                CVec4 pu = glow->model->points[idx].up * -1.0f;
                CVec4 cr = Vec4Cross(up, pu);
                switch (TF(unsigned char, light, 0x14)) {
                case 0:
                    origin = cr * 0.5f;
                    break;
                case 2:
                    origin = cr * -0.5f;
                    break;
                }
            }
            glow->Streak(idx, &origin, &vel, (const CTrafficRacer *)cam);
        }
    }
    unsigned *maskp = (unsigned *)(tw + 0x36320);
    unsigned word = *maskp;
    CVec4 vel2, origin2;
    vel2 = g_glowVecs[2];
    origin2 = g_glowVecs[4];
    unsigned bit = 1;
    for (int i = 0; i < TF(int, *(char **)tw, 0xB0); i++) {
        if (bit & ~word) {
            if (!TF(char, tw, 0x363BA)) {
                CVec4 pu = glow->model->points[i].up * -1.0f;
                origin2 = Vec4Cross(up, pu) * 0.5f;
            }
            glow->Streak(i, &origin2, &vel2, (const CTrafficRacer *)cam);
        }
        if (bit < 0x7f000000) {
            bit <<= 1;
        } else {
            maskp++;
            word = *maskp;
            bit = 1;
        }
    }
}
#undef TF

extern float g_frameTime;                               // 0x0060EA1C

// esc60: Advance holds an aligned frame (the CVec4 lane offset), so a direct call from its body re-homes the
// register parameters of the callee (R11/esc44): UpdateLaneLink 0x1A0B00 lost offset=EDX/car=ESI to the stack and
// CTrafficRoute::Attach 0x1A09F0 its this=EBX. Called through these wrappers (no aligned object) both keep the
// game's convention, and then Advance's own `this` arrives in EAX and is copied to ESI as in the game (R3f: it
// is forwarded to UpdateLaneLink's ESI parameter); before, it came directly in ESI.
static __forceinline void CallUpdateLaneLink(CPathLanes *path, CTrafficCar *car)
{
    UpdateLaneLink(path, 3, car);
}
static __forceinline void CallAttach(CTrafficRoute *route, CTrafficPath *path, bool scripted, int flags)
{
    route->Attach(path, scripted, flags);
}

// FUNCTION: 0x0019f1c0 ?Advance@CTrafficCar@@QAE_NH@Z
// Moves a lane car along its path by speed * frame time. Bit 0 of m_flags is set when it crosses a path point; the
// car's frame (g_trafficFrames[m_49]) is rebuilt with GetFrame and shifted sideways by the clamped lane offset
// m_lateral. On a crossing it re-links the lane (unless the driver is scripted) and re-attaches the route.
// Returns false when the car is inactive or ran off the end of the path.
bool CTrafficCar::Advance(int flags)
{
    m_flags &= 0xFE;
    if (!mode)
        return false;
    CTrafficFrame *frame = &g_trafficFrames[m_49];
    CTrafficPath *p = (path == 0xFF) ? 0 : &g_trafficPaths[path];
    int numPoints = p->curve.m_table->count;
    float step = m_2C * g_frameTime;
    float newParam = step / m_20 + pathParam;
    int segment = (int)pathParam;
    pathParam = newParam;
    if (newParam > (float)numPoints) {
        mode = 0;
        return false;
    }
    float frac = newParam - (float)segment;
    while (segment < numPoints && frac >= 1.0f) {
        float prevLen = m_20;
        m_flags |= 1;
        segment++;
        CDistanceEntry *e = &p->curve.m_table->entries[segment];
        float len = e->distance - e[-1].distance;
        m_20 = len;
        if (len > 0.0f) {
            // Two statements: `(frac - 1.0f) * prevLen / len` in one expression compiles as divide-then-multiply.
            frac = (frac - 1.0f) * prevLen;
            frac /= len;
        }
        pathParam = (float)segment + frac;
    }
    GetFrame(pathParam, frame);
    frame->m_40 = frame->m.row[3];
    if (m_lateral != 0.0f) {
        float maxOffset = p->curve.m_table->entries[segment].m_04 * g_k3A5A58;
        float offset = ClampF(0.0f - m_lateral, 0.0f - maxOffset, maxOffset);
        frame->m_40 += frame->m.row[0] * offset;
    }
    CB3TrafficVehicle *driver = &g_trafficDrivers[m_4A];
    if ((m_flags & 1) && !(m_flags & 4)) {
        if (!(driver->m_174 & 4))
            CallUpdateLaneLink((CPathLanes *)p, this);
        CallAttach((CTrafficRoute *)this, p, (driver->m_174 >> 2) & 1, flags);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// mvp_loop25: the traffic per-frame update. Harness-visible since esc43 (p485_mix had kept it as an MVP draft).
#include "world/trafficjunction.h"
#define TW_AT(T, off) (*(T *)((char *)tw + (off)))
extern float g_worldTime;                               // 0x0060EA20
extern float g_frameTime;                               // 0x0060EA1C
extern int   g_hudCarCount;                             // 0x00731F9C
extern unsigned char g_trafficFrozenFlag;               // 0x00752D80
extern CQuatPos g_trafficFrozenView;                    // 0x004CFD90 (CQuatPos; +0x10 position used as the velocity row)
// The driver update 0x1A6B40 (this=EAX, racers and count pushed, ret 8) is real source in traffic_003.cpp (p495_mix);
// the harness here uses a stand-in (harness/world/trafficmodels.update.cpp).

typedef unsigned short (__fastcall *PFN_RacerProgress)(void *racer, int);          // vtable +0x18 (thiscall)
typedef CVec4 *(__fastcall *PFN_RacerVelocity)(void *car, int, CVec4 *out);         // vtable +0x14 (thiscall, ret 4)
// The racer's virtual calls Update makes (the same slots as the two typedefs above).
struct CRacerCalls
{
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual CVec4 Velocity();                       // +0x14
    virtual unsigned short Progress();              // +0x18
};

// esc43: Update holds 16-aligned objects (the CTrafficRacer view[], the CVec4 velocity temporary) and an `and esp`
// frame, as in the game. A direct call from such a body puts the callee's subtree in alignment mode and re-homes
// the EBX parameters below it (ReleaseCar's car, AdvanceLink's link, StepLinks/UpdateLinks' loop counters: four
// MATCHes lost, p485_mix). The re-home is decided by the pre-inlining direct caller (ltcg-matching.md esc43/esc44
// rule 4), so the TU callees are called through these forceinline wrappers, which hold no aligned object.
static __forceinline void TrafficStepSectionLoad(void *tw, float now)
{
    StepSectionLoad((CLoadWorld *)tw, now);
}
static __forceinline void TrafficUpdateRacerSection(int key, void *tw, float now, int idx)
{
    UpdateRacerSection(key, (CTrafficWorldView *)tw, now, idx);
}
static __forceinline void TrafficUpdateNodeLinks(CRoadNode *node, bool frozen, int racer, float now, bool loading)
{
    node->UpdateLinks(frozen, racer, 0, now, loading);
}

// Removed drivers whose ring counter runs out go back to the pending queue (inlined in Update).
static __forceinline void TrafficDrainRemoved(CB3TrafficSystem *ts)
{
    char *tw = (char *)ts;
    CB3TrafficVehicle *d = ts->m_removedHead;
    if (!d)
        return;
    int k = TW_AT(unsigned char, 0x36398);
    for (;;) {
        bool moved = false;
        if (--ts->m_removedRing[k] == 0) {
            CB3TrafficVehicle *next = (CB3TrafficVehicle *)ts->m_removedHead->m_108;
            if (next) {
                ts->m_removedHead = next;
            } else {
                ts->m_removedHead = 0;
                ts->m_removedTail = 0;
            }
            d->m_108 = 0;
            if (++TW_AT(unsigned char, 0x36398) >= 0x20)
                TW_AT(unsigned char, 0x36398) = 0;
            if (ts->m_pendingHead == 0) {
                ts->m_pendingHead = d;
                ts->m_pendingTail = d;
                d->m_108 = 0;
            } else {
                ts->m_pendingTail->m_108 = (int)d;
                d->m_108 = 0;
                ts->m_pendingTail = d;
            }
            ts->m_numPending--;
            moved = true;
        }
        CB3TrafficVehicle *h = ts->m_removedHead;
        if (!h || d == ts->m_removedTail)
            return;
        if (moved) {
            d = h;
            k = TW_AT(unsigned char, 0x36398);
        } else {
            d = (CB3TrafficVehicle *)d->m_108;
            if (++k >= 0x20)
                k = 0;
        }
    }
}

// esc568: Update aligns (and esp); its direct call to CTrafficJunction::Update took EBX away from UpdateLane 0x19C3B0
// below it in ltcgfull (esc57/esc65). A call written in a forceinline helper carries no aligned context (esc500).
static __forceinline void TrafficUpdate_Junction(CTrafficJunction *j, bool flag, float now) { j->Update(flag, now); }

// 0x1A20F0 CB3TrafficSystem::Update (traffic=EBX): drains the removed-driver ring into the pending queue, reads the
// racers' progress, decides when the section load starts (+0x363BD), builds the racers' view of themselves
// (CTrafficRacer x count), then updates the lane cars (speed, advance, settle), the drivers, junctions, lights and
// the racers' sections or the road nodes' links.
// FUNCTION: 0x001a20f0 (NONMATCHING w51l 257 -> 192, insns 467 -> 465: the car's physics pointer is one local per arm of the racer view loop (`char *phys = *(char **)(car + 0x50)`, then +0xE80 / +0xE88 read through it: the game reads [car+0x50] once, ours reloaded it between the two field copies because the stores to r may alias car); declared AFTER the byte store in arm 1 it is 268 (463 insns), so it stays first in both arms; left: the pair [esp+0x14]/[esp+0x18] is swapped everywhere (game: leadProgress/i at +0x14, the slot pointer at +0x18; ours the other way round; swapping the n/w declarations, a function-scope `i`, the slot/r declaration order: no change), the game schedules the pos store after the two field loads and takes phys in EAX (ours EDI, hoisted above the byte store), the lead stores before progress[0] in the one-racer branch; w49h 366 -> 257: traffic=EBX now matches; the racer count and cars are read through g_raceState (numRacers / racers[i]: the game indexes the global array `[i*4+0x73A1A8]`, no induction pointer: 366 -> 331) and g_hudCarCount is read into a local before the UpdateSpeed loop (the game hoists it and spills it: 331 -> 257). Left: the racer-view loop keeps i and the slot pointer in memory in the game ([esp+0x14]/[esp+0x18]; ESI=r, EDI=slot temp) where ours keeps i in ESI; the lane-car bitmap loop keeps n in EDI and `bits` in memory `test [esp+0x30],eax` (ours the other way: bits in EDI, n in memory; hoisting `bits` to function scope 288 worse); n/w slots swapped ([esp+0x14]/[esp+0x18]); ours has 0x10 bytes less frame between the small slots and the view array; earlier: harness-visible since esc43 with its TU callees called through the forceinline wrappers above)
// Callee stand-ins: harness/world/trafficmodels.update.cpp (Advance/driver Update this=EAX, UpdateTrailerPosition
// and Junction::Update EDI, Light::Update ESI, CQuatPos::ToMatrix).
void TrafficUpdate_1A20F0(void *traffic)
{
    char *tw = (char *)traffic;
    unsigned short progress[2];
    int racers;
    CTrafficRacer view[TRAFFIC_MAX_RACERS];
    char *list[TRAFFIC_MAX_CARS];
    if (!TW_AT(char, 0x363BB))
        return;
    TrafficDrainRemoved((CB3TrafficSystem *)tw);
    // Racer progress: the leader's when two racers drive (+0x363B9), else racer 0's.
    char *em = (char *)&g_world;
    unsigned short leadProgress;    // esc635: unset when no racer's +0x1358 is > 0; the game has no initialiser either
    unsigned char leadLap;
    if (TW_AT(char, 0x363B9)) {
        char *rcs[2];
        float best = 0.0f;
        racers = 2;
        for (int r = 0; r < 2; r++) {
            char *rc = em + 0x12B7D0 + r * 0x27E0;
            rcs[r] = rc;
            unsigned short p = ((CRacerCalls *)rc)->Progress();
            progress[r] = p;
            float v = *(float *)(rc + 0x1358);
            if (v > best) {
                leadProgress = p;
                leadLap = (unsigned char)(*(unsigned char *)(rc + 0x10E4) + 1);
                best = v;
            }
        }
    } else {
        char *rc = em + 0x12B7D0;
        racers = 1;
        leadProgress = ((CRacerCalls *)rc)->Progress();
        leadLap = (unsigned char)(*(unsigned char *)(rc + 0x10E4) + 1);
        progress[0] = leadProgress;
    }
    float now = g_worldTime;
    if (TW_AT(char, 0x363BD)) {
        TrafficStepSectionLoad(tw, now);
    } else if (TW_AT(char, 0x363B7)) {
        float at = TW_AT(float, 0x363A0);
        if (at > 0.0f && now > at)
            TW_AT(char, 0x363BD) = 1;
    } else {
        unsigned short from = TW_AT(unsigned short, 0x363A4);
        unsigned char lap = TW_AT(unsigned char, 0x363A6);
        if ((int)lap + (int)from > 0 && leadProgress >= from
            && (int)leadProgress <= (int)(TW_AT(int, 0x36340) + from) && leadLap == lap)
            TW_AT(char, 0x363BD) = 1;
    }
    // The racers as the traffic sees them.
    int count = g_raceState.numRacers;
    for (int i = 0; i < count; i++) {
        char *car = (char *)g_raceState.racers[i];
        char *slot = *(char **)((char *)g_entitySlots + 0xC + i * 0x30);
        char *r = (char *)&view[i];
        __m128 pos = ((CVec4 *)(slot + 0xB0))->v;
        if (*(int *)(car + 0x1920) == 0) {
            char *phys = *(char **)(car + 0x50);
            r[0x69] = car[0x18FD];
            ((CVec4 *)(r + 0x40))->v = pos;
            *(int *)(r + 0x60) = *(int *)(phys + 0xE80);
            *(int *)(r + 0x64) = *(int *)(phys + 0xE88);
            r[0x68] = 1;
            if (g_trafficFrozenFlag) {
                *(CMatrix *)r = g_trafficFrozenView.ToMatrix();
                *(CVec4 *)(r + 0x50) = *(CVec4 *)((char *)&g_trafficFrozenView + 0x10);
            } else {
                *(CMatrix *)r = *(CMatrix *)(car + 0x10);
                *(CVec4 *)(r + 0x50) = ((CRacerCalls *)car)->Velocity();
            }
        } else {
            char *phys = *(char **)(car + 0x50);
            r[0x68] = 0;
            ((CVec4 *)(r + 0x40))->v = pos;
            *(int *)(r + 0x60) = *(int *)(phys + 0xE80);
            *(int *)(r + 0x64) = *(int *)(phys + 0xE88);
            r[0x69] = 0;
            *(CMatrix *)r = *(CMatrix *)(car + 0x10);
            *(CVec4 *)(r + 0x50) = ((CRacerCalls *)car)->Velocity();
        }
    }
    for (int i = 0; i < count; i++) {
        TW_AT(char, 0x36350 + i) = 0;
        TW_AT(char, 0x36356 + i) = 0;
        TW_AT(char, 0x3635C + i) = 0;
    }
    // Lane cars in use (bitmap +0x36300 over the 254 records at +0x2A4D0).
    int n = 0;
    char *rec = tw + 0x2A4D0;
    int w = 0;
    for (int base = 0; base < 0xFE; base += 0x20) {
        unsigned bits = TW_AT(unsigned, 0x36300 + (unsigned short)w * 4);
        unsigned b = 1;
        unsigned char nb = 0x20;
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = rec;
            b <<= 1;
            rec += 0x50;
        } while (--j);
        w++;
    }
    int hudCars = g_hudCarCount;
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->UpdateSpeed(hudCars, TW_AT(bool, 0x363B7), TW_AT(bool, 0x363B8));
    for (int i = 0; i < n; i++)
        ((CTrafficCar *)list[i])->Advance(TW_AT(bool, 0x363B8));
    for (int i = 0; i < n; i++)
        if (list[i][0x4B] & 1)
            ((CTrafficCar *)list[i])->SettleOnLane();
    // Active drivers (bitmap +0x362E0 over the records at +0x127D0, +0x363AB of them).
    n = 0;
    rec = tw + 0x127D0;
    w = 0;
    unsigned bits = TW_AT(unsigned, 0x362E0);
    for (int base = 0; base < TW_AT(unsigned char, 0x363AB); base += 0x20) {
        unsigned b = 1;
        unsigned char nb = 0x20;
        if (base >= 0xDE)
            nb = 0x1F;
        int j = nb;
        do {
            if (bits & b)
                list[n++] = rec;
            b <<= 1;
            rec += 0x180;
        } while (--j);
        w++;
        bits = TW_AT(unsigned, 0x362E0 + (unsigned short)w * 4);
    }
    for (int i = 0; i < n; i++)
        ((CB3TrafficVehicle *)list[i])->Update(view, count);
    for (int i = 0; i < n; i++)
        if (*(int *)(list[i] + 0x10C))
            ((CB3TrafficVehicle *)list[i])->UpdateTrailerPosition();
    for (int i = 0; i < TW_AT(unsigned char, 0x363B0); i++)
        TrafficUpdate_Junction((CTrafficJunction *)(tw + 0x116EC + i * 0x20), TW_AT(bool, 0x363BA), now);
    for (int i = 0; i < TW_AT(unsigned char, 0x363AF); i++)
        ((CTrafficLight *)(tw + 0x117CC + i * 0x18))->Update(now);
    if (TW_AT(char, 0x363BD))
        return;
    if (!TW_AT(char, 0x363B8) && !TW_AT(char, 0x363B7)) {
        for (int i = 0; i < racers; i++)
            TrafficUpdateRacerSection(progress[i], tw, now, i);
        return;
    }
    for (int k = 0; k < TW_AT(unsigned char, 0x363AD); k++)
        for (int i = 0; i < racers; i++)
            TrafficUpdateNodeLinks((CRoadNode *)(tw + 4 + k * 0x118), TW_AT(bool, 0x363B8), i, now,
                                   TW_AT(bool, 0x363B7));
}
#undef TW_AT
